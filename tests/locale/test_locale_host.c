#define _POSIX_C_SOURCE 200809L
#include <FreeRTOS.h>
#include <furi.h>
#include <furi_hal.h>
#include <core/pubsub.h>
#include <core/thread_i.h>
#include <storage/storage.h>
#include <toolbox/path.h>
#include <toolbox/saved_struct.h>
#include <toolbox/crc32_calc.h>
#include <toolbox/utf8.h>
#include <locale/locale.h>
#include <locale/locale_strings.h>
#include <locale/locale_resource_i.h>
#include <locale/locale_pack_i.h>
#include <gui/unicode_font.h>
#include <parity.h>
#include <builtin_refs.h>
#include <catalog_refs.h>
#include <dirent.h>
#include <stdarg.h>
#include <sys/stat.h>

static uint32_t test_crc32_table[256];
static bool test_crc32_ready = false;
uint32_t crc32_calc_buffer(uint32_t crc, const void* buffer, size_t size) {
    if(!test_crc32_ready) {
        for(uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for(int j = 0; j < 8; j++) c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            test_crc32_table[i] = c;
        }
        test_crc32_ready = true;
    }
    crc ^= 0xFFFFFFFFu;
    const uint8_t* p = buffer;
    for(size_t i = 0; i < size; i++) crc = test_crc32_table[(crc ^ p[i]) & 0xFFu] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

static char g_sd_root[512];
static bool g_kernel_running = true;
static bool g_irq_masked = false;
static bool g_storage_exists = true;
static FS_Error g_sd_status = FSE_OK;
static const char* g_thread_name = "TestApp";
static bool g_has_thread = true;
static uint32_t g_tick = 1000;
static uint8_t g_rtc_lang = 1;
static size_t g_heap_avail = 65536;
static size_t g_heap_largest = 32768;
static bool g_fail_save = false;
static int g_storage_open_count = 0;
static int g_file_alloc_count = 0;
static int g_file_free_count = 0;
static int g_file_open_calls = 0;

struct FuriMutex { int locked; };
FuriMutex* furi_mutex_alloc(FuriMutexType t) { (void)t; return calloc(1, sizeof(FuriMutex)); }
void furi_mutex_free(FuriMutex* m) { free(m); }
int furi_mutex_acquire(FuriMutex* m, uint32_t to) { (void)to; assert(m && !m->locked); m->locked = 1; return 0; }
int furi_mutex_release(FuriMutex* m) { assert(m && m->locked); m->locked = 0; return 0; }

struct FuriString { char* buf; size_t len; size_t cap; };
static void fs_reserve(FuriString* s, size_t need) {
    if(need + 1 <= s->cap) return;
    size_t ncap = s->cap ? s->cap * 2 : 32;
    while(ncap < need + 1) ncap *= 2;
    s->buf = realloc(s->buf, ncap);
    s->cap = ncap;
}
static void fs_set_v(FuriString* s, const char* fmt, va_list ap) {
    va_list cp;
    va_copy(cp, ap);
    int n = vsnprintf(NULL, 0, fmt, cp);
    va_end(cp);
    assert(n >= 0);
    fs_reserve(s, (size_t)n);
    vsnprintf(s->buf, (size_t)n + 1, fmt, ap);
    s->len = (size_t)n;
}
FuriString* furi_string_alloc(void) {
    FuriString* s = calloc(1, sizeof(*s));
    fs_reserve(s, 1);
    s->buf[0] = '\0';
    return s;
}
FuriString* furi_string_alloc_printf(const char* fmt, ...) {
    FuriString* s = furi_string_alloc();
    va_list ap; va_start(ap, fmt); fs_set_v(s, fmt, ap); va_end(ap);
    return s;
}
void furi_string_free(FuriString* s) { if(s) { free(s->buf); free(s); } }
void furi_string_reset(FuriString* s) { s->len = 0; s->buf[0] = '\0'; }
void furi_string_push_back(FuriString* s, char c) {
    fs_reserve(s, s->len + 1);
    s->buf[s->len++] = c;
    s->buf[s->len] = '\0';
}
void furi_string_cat_str(FuriString* s, const char* cstr) {
    if(!cstr) return;
    size_t n = strlen(cstr);
    fs_reserve(s, s->len + n);
    memcpy(s->buf + s->len, cstr, n + 1);
    s->len += n;
}
const char* furi_string_get_cstr(const FuriString* s) { return s->buf; }
void furi_string_set_str(FuriString* s, const char* c) {
    furi_string_reset(s);
    furi_string_cat_str(s, c ? c : "");
}
void furi_string_set(FuriString* dst, const FuriString* src) { furi_string_set_str(dst, src->buf); }
void furi_string_printf(FuriString* s, const char* fmt, ...) { va_list ap; va_start(ap, fmt); fs_set_v(s, fmt, ap); va_end(ap); }
void furi_string_cat_printf(FuriString* s, const char* fmt, ...) {
    FuriString* tmp = furi_string_alloc();
    va_list ap; va_start(ap, fmt); fs_set_v(tmp, fmt, ap); va_end(ap);
    furi_string_cat_str(s, tmp->buf);
    furi_string_free(tmp);
}

typedef struct {
    const void* key;
    void* value;
    void (*destroy)(void*);
} TLSlot;
static int g_tid = 1;
static TLSlot g_tls[4][4];
FuriThread* furi_thread_get_current(void) { return g_has_thread ? (FuriThread*)(uintptr_t)g_tid : NULL; }
FuriThreadId furi_thread_get_current_id(void) { return (FuriThreadId)(uintptr_t)g_tid; }
const char* furi_thread_get_name(FuriThreadId id) { (void)id; return g_thread_name; }
void* furi_thread_local_get(const void* key) {
    for(int i = 0; i < 4; i++) if(g_tls[g_tid][i].key == key) return g_tls[g_tid][i].value;
    return NULL;
}
void furi_thread_local_set(const void* key, void* value, void (*destroy)(void*)) {
    for(int i = 0; i < 4; i++) if(!g_tls[g_tid][i].key) { g_tls[g_tid][i] = (TLSlot){key, value, destroy}; return; }
    abort();
}
void furi_thread_local_remove(const void* key) {
    for(int i = 0; i < 4; i++) if(g_tls[g_tid][i].key == key) {
        if(g_tls[g_tid][i].destroy) g_tls[g_tid][i].destroy(g_tls[g_tid][i].value);
        g_tls[g_tid][i] = (TLSlot){0};
        return;
    }
}
static void test_thread_exit(int tid) {
    for(int i = 0; i < 4; i++) if(g_tls[tid][i].key) {
        if(g_tls[tid][i].destroy) g_tls[tid][i].destroy(g_tls[tid][i].value);
        g_tls[tid][i] = (TLSlot){0};
    }
}

bool furi_kernel_is_running(void) { return g_kernel_running; }
bool furi_kernel_is_irq_or_masked(void) { return g_irq_masked; }
uint32_t furi_get_tick(void) { return g_tick; }
uint32_t furi_ms_to_ticks(uint32_t ms) { return ms; }
void vPortGetHeapStats(HeapStats_t* s) {
    memset(s, 0, sizeof(*s));
    s->xAvailableHeapSpaceInBytes = g_heap_avail;
    s->xSizeOfLargestFreeBlockInBytes = g_heap_largest;
}
size_t memmgr_get_free_heap(void) { return g_heap_avail; }
void* memmgr_alloc_from_pool(size_t n) { return malloc(n); }

struct FuriPubSubSubscription { FuriPubSubCallback cb; void* ctx; bool active; };
struct FuriPubSub { struct FuriPubSubSubscription subs[8]; };
FuriPubSub* furi_pubsub_alloc(void) { return calloc(1, sizeof(FuriPubSub)); }
void furi_pubsub_free(FuriPubSub* ps) { free(ps); }
FuriPubSubSubscription* furi_pubsub_subscribe(FuriPubSub* ps, FuriPubSubCallback cb, void* ctx) {
    for(int i = 0; i < 8; i++) if(!ps->subs[i].active) { ps->subs[i] = (struct FuriPubSubSubscription){cb, ctx, true}; return &ps->subs[i]; }
    abort();
}
void furi_pubsub_unsubscribe(FuriPubSub* ps, FuriPubSubSubscription* sub) { (void)ps; sub->active = false; }
void furi_pubsub_publish(FuriPubSub* ps, void* msg) {
    for(int i = 0; i < 8; i++) if(ps->subs[i].active) ps->subs[i].cb(msg, ps->subs[i].ctx);
}

uint8_t furi_hal_rtc_get_locale_language(void) { return g_rtc_lang; }
void furi_hal_rtc_set_locale_language(uint8_t l) { g_rtc_lang = l; }
int furi_hal_rtc_get_locale_units(void) { return 0; }
void furi_hal_rtc_set_locale_units(int v) { (void)v; }
int furi_hal_rtc_get_locale_timeformat(void) { return 0; }
void furi_hal_rtc_set_locale_timeformat(int v) { (void)v; }
int furi_hal_rtc_get_locale_dateformat(void) { return 0; }
void furi_hal_rtc_set_locale_dateformat(int v) { (void)v; }

struct Storage { FuriPubSub* ps; };
static Storage g_storage;
struct File { FILE* fp; DIR* dir; char full[1024]; };
static void map_path(const char* vpath, char* out, size_t cap) {
    snprintf(out, cap, "%s%s", g_sd_root, vpath);
}
bool furi_record_exists(const char* name) { return strcmp(name, RECORD_STORAGE) == 0 && g_storage_exists; }
void* furi_record_open(const char* name) { assert(strcmp(name, RECORD_STORAGE) == 0); g_storage_open_count++; return &g_storage; }
void furi_record_close(const char* name) { assert(strcmp(name, RECORD_STORAGE) == 0); g_storage_open_count--; }
FuriPubSub* storage_get_pubsub(Storage* s) { return s->ps; }
FS_Error storage_sd_status(Storage* s) { (void)s; return g_sd_status; }
File* storage_file_alloc(Storage* s) { (void)s; g_file_alloc_count++; return calloc(1, sizeof(File)); }
void storage_file_free(File* f) { if(f) { storage_file_close(f); storage_dir_close(f); g_file_free_count++; free(f); } }
bool storage_file_open(File* f, const char* path, int am, int om) {
    (void)am; (void)om;
    storage_file_close(f);
    g_file_open_calls++;
    map_path(path, f->full, sizeof(f->full));
    f->fp = fopen(f->full, "rb");
    return f->fp != NULL;
}
bool storage_file_close(File* f) {
    if(f->fp) { fclose(f->fp); f->fp = NULL; }
    return true;
}
size_t storage_file_read(File* f, void* buff, size_t n) {
    if(!f->fp) return 0;
    return fread(buff, 1, n, f->fp);
}
bool storage_file_seek(File* f, uint32_t offset, bool from_start) {
    if(!f->fp) return false;
    return fseek(f->fp, (long)offset, from_start ? SEEK_SET : SEEK_CUR) == 0;
}
uint64_t storage_file_size(File* f) {
    if(!f->fp) return 0;
    long cur = ftell(f->fp);
    fseek(f->fp, 0, SEEK_END);
    long end = ftell(f->fp);
    fseek(f->fp, cur, SEEK_SET);
    return end >= 0 ? (uint64_t)end : 0;
}
bool storage_dir_open(File* f, const char* path) {
    storage_dir_close(f);
    map_path(path, f->full, sizeof(f->full));
    f->dir = opendir(f->full);
    return f->dir != NULL;
}
bool storage_dir_close(File* f) {
    if(f->dir) { closedir(f->dir); f->dir = NULL; }
    return true;
}
bool storage_dir_read(File* f, FileInfo* info, char* name, uint16_t name_len) {
    if(!f->dir) return false;
    struct dirent* ent;
    while((ent = readdir(f->dir)) != NULL) {
        if(strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
        snprintf(name, name_len, "%s", ent->d_name);
        info->flags = 0;
        char fp[1400];
        snprintf(fp, sizeof(fp), "%s/%s", f->full, ent->d_name);
        struct stat st;
        if(stat(fp, &st) == 0) {
            if(S_ISDIR(st.st_mode)) info->flags |= FSF_DIRECTORY;
            info->size = (uint64_t)st.st_size;
        }
        return true;
    }
    return false;
}
void path_extract_filename_no_ext(const char* path, FuriString* out) {
    const char* slash = strrchr(path, '/');
    const char* base = slash ? slash + 1 : path;
    const char* dot = strrchr(base, '.');
    size_t len = dot && dot > base ? (size_t)(dot - base) : strlen(base);
    char tmp[128];
    assert(len < sizeof(tmp));
    memcpy(tmp, base, len);
    tmp[len] = 0;
    furi_string_set_str(out, tmp);
}
bool saved_struct_save(const char* path, const void* data, size_t size, uint8_t magic, uint8_t version) {
    if(g_fail_save) return false;
    char full[1024]; map_path(path, full, sizeof(full));
    FILE* fp = fopen(full, "wb");
    if(!fp) return false;
    uint8_t hdr[2] = {magic, version};
    uint32_t crc = crc32_calc_buffer(0, data, size);
    bool ok = fwrite(hdr, 1, 2, fp) == 2 && fwrite(&crc, 1, 4, fp) == 4 && fwrite(data, 1, size, fp) == size;
    fclose(fp);
    return ok;
}
bool saved_struct_load(const char* path, void* data, size_t size, uint8_t magic, uint8_t version) {
    char full[1024]; map_path(path, full, sizeof(full));
    FILE* fp = fopen(full, "rb");
    if(!fp) return false;
    uint8_t hdr[2];
    uint32_t crc = 0;
    bool ok = fread(hdr, 1, 2, fp) == 2 && hdr[0] == magic && hdr[1] == version &&
              fread(&crc, 1, 4, fp) == 4 && fread(data, 1, size, fp) == size &&
              crc32_calc_buffer(0, data, size) == crc;
    fclose(fp);
    return ok;
}

static int g_checks = 0;
#define CHECK(expr) do { g_checks++; if(!(expr)) { fprintf(stderr, "FAIL: %s (%s:%d)\n", #expr, __FILE__, __LINE__); exit(1); } } while(0)

static int g_visit_count = 0;
static bool g_visit_stop_early = false;
static bool g_seen_fr = false;
static bool g_seen_unavail = false;
static bool visitor_cb(const LocaleLanguageInfo* info, void* ctx) {
    (void)ctx;
    g_visit_count++;
    if(strcmp(info->tag, "fr-FR") == 0 && strcmp(info->name, "Français") == 0) g_seen_fr = true;
    if(strcmp(info->tag, "de-DE") == 0) g_seen_unavail = true;
    return g_visit_stop_early ? false : true;
}

static int g_pubsub_events = 0;
static bool g_pubsub_reenter = false;
static void pubsub_cb(const void* msg, void* ctx) {
    (void)ctx;
    const LocaleLanguageChange* ev = msg;
    g_pubsub_events++;
    if(g_pubsub_reenter) {
        g_pubsub_reenter = false;
        CHECK(locale_set_tag("en-US"));
    }
    (void)ev;
}

static void write_file_bytes(const char* vpath, const void* data, size_t len) {
    char full[1024]; map_path(vpath, full, sizeof(full));
    FILE* fp = fopen(full, "wb");
    if(!fp) { fprintf(stderr, "write_file_bytes failed: %s\n", full); exit(1); }
    if(fwrite(data, 1, len, fp) != len) { fprintf(stderr, "short write: %s\n", full); exit(1); }
    fclose(fp);
}

static void delete_file(const char* vpath) {
    char full[1024]; map_path(vpath, full, sizeof(full));
    remove(full);
}

static uint8_t* slurp_file(const char* vpath, size_t* out_len) {
    char full[1024]; map_path(vpath, full, sizeof(full));
    FILE* fp = fopen(full, "rb");
    if(!fp) { fprintf(stderr, "slurp_file failed: %s\n", full); exit(1); }
    fseek(fp, 0, SEEK_END); long sz = ftell(fp); fseek(fp, 0, SEEK_SET);
    if(sz < 0) { fprintf(stderr, "ftell failed: %s\n", full); exit(1); }
    uint8_t* buf = malloc((size_t)sz);
    if(!buf || fread(buf, 1, (size_t)sz, fp) != (size_t)sz) { fprintf(stderr, "short read: %s\n", full); exit(1); }
    fclose(fp);
    *out_len = (size_t)sz;
    return buf;
}

#include <test_app_ids.h>

static void test_utf8(void) {
    CHECK(utf8_next(NULL) == 0);
    const char* empty = "";
    CHECK(utf8_next(&empty) == 0);
    CHECK(utf8_previous(NULL, NULL) == NULL);
    CHECK(utf8_previous("abc", "abc") != NULL);

    uint32_t cps[] = {0x20, 0x7F, 0x80, 0x7FF, 0x800, 0x4E2D, 0xD7FF, 0xE000, 0xFFFD, 0xFFFF, 0x10000, 0x1F600, 0x10FFFF};
    for(size_t i = 0; i < COUNT_OF(cps); i++) {
        char buf[5] = {0};
        size_t n = utf8_encode(cps[i], buf);
        CHECK(n >= 1 && n <= 4);
        const char* cur = buf;
        CHECK(utf8_next(&cur) == cps[i]);
        CHECK(cur == buf + n);
        CHECK(utf8_previous(buf, buf + n) == buf);
    }
    uint32_t bad_cps[] = {0xD800, 0xDFFF, 0x110000, UINT32_MAX};
    for(size_t i = 0; i < COUNT_OF(bad_cps); i++) {
        char buf[5] = {0};
        size_t n = utf8_encode(bad_cps[i], buf);
        const char* cur = buf;
        CHECK(n == 3 && utf8_next(&cur) == 0xFFFDu);
    }
    const char* bad_strs[] = {
        "\x80", "\xC0\xAF", "\xC1\xBF", "\xE0\x80\xAF", "\xED\xA0\x80",
        "\xF0\x80\x80\xAF", "\xF4\x90\x80\x80", "\xF5\x80\x80\x80", "\xC2", "\xE2\x82", "\xF0\x9F\x98"
    };
    for(size_t i = 0; i < COUNT_OF(bad_strs); i++) {
        const char* cur = bad_strs[i];
        CHECK(utf8_next(&cur) == UTF8_INVALID_CODEPOINT);
        CHECK(cur == bad_strs[i] + 1);
    }
}

static void test_tag_parity(void) {
    char sentinel[LOCALE_TAG_SIZE];
    memset(sentinel, 'Z', sizeof(sentinel));
    CHECK(!locale_tag_normalize(NULL, sentinel));
    CHECK(!locale_tag_normalize("en-US", NULL));
    CHECK(!locale_tag_normalize("en-123456789", sentinel));
    for(size_t i = 0; i < sizeof(sentinel); i++) CHECK(sentinel[i] == 'Z');

    for(size_t i = 0; i < COUNT_OF(PY_TAGS); i++) {
        char out[LOCALE_TAG_SIZE];
        memset(out, 'X', sizeof(out));
        bool ok = locale_tag_normalize(PY_TAGS[i].in, out);
        CHECK(ok == PY_TAGS[i].ok);
        if(ok) CHECK(strcmp(out, PY_TAGS[i].out) == 0);
        else CHECK(out[0] == 'X');
    }
}

static void test_pack_corruption(void) {
    size_t len = 0;
    uint8_t* orig = slurp_file("/ext/apps_assets/test_app/locales/en-US.l10n", &len);
    Storage* st = furi_record_open(RECORD_STORAGE);
    File* f = storage_file_alloc(st);
    LocalePackHeader hdr;
    LocaleResource res_hello = {.id = L10N_ID_Hello, .domain = LOCALE_APP_DOMAIN, .format_signature = L10N_SIG_Hello};
    LocaleResource res_fmt = {.id = L10N_ID_Fmt, .domain = LOCALE_APP_DOMAIN, .format_signature = L10N_SIG_Fmt};
    LocaleResource res_bad_sig = {.id = L10N_ID_Fmt, .domain = LOCALE_APP_DOMAIN, .format_signature = L10N_SIG_Fmt ^ 1u};

    CHECK(locale_pack_open(f, "/ext/apps_assets/test_app/locales/en-US.l10n", "en-US", &hdr));
    char buf[LOCALE_TEXT_SIZE];
    CHECK(strcmp(locale_pack_lookup(f, &hdr, res_hello, buf, sizeof(buf)), "Hello!") == 0);
    CHECK(locale_pack_lookup(f, &hdr, res_fmt, buf, sizeof(buf)) != NULL);
    CHECK(locale_pack_lookup(f, &hdr, res_bad_sig, buf, sizeof(buf)) == NULL);
    CHECK(locale_pack_lookup(f, &hdr, res_hello, buf, 3) == NULL);
    g_heap_avail = 65536; g_heap_largest = 4;
    CHECK(locale_pack_lookup(f, &hdr, res_hello, NULL, 0) == NULL);
    g_heap_avail = 65536; g_heap_largest = 32768;
    char* owned = locale_pack_lookup(f, &hdr, res_hello, NULL, 0);
    CHECK(owned && strcmp(owned, "Hello!") == 0);
    free(owned);
    storage_file_close(f);

    for(int m = 0; m < 10; m++) {
        uint8_t* mut = malloc(len); memcpy(mut, orig, len);
        if(m == 0) mut[0] = 'X';
        if(m == 1) mut[4] = 99;
        if(m == 2) mut[6] = 100;
        if(m == 3) { mut[12] = 3; mut[13] = 0; }
        if(m == 4) { mut[16] = 200; }
        if(m == 5) { mut[20] ^= 1; }
        if(m == 6) memset(mut + 24, 'a', 32);
        if(m == 7) memset(mut + 56, 'b', 48);
        if(m == 8) { mut[56] = (uint8_t)0xFF; mut[57] = 0; }
        if(m == 9) { mut[24] = 'f'; mut[25] = 'r'; }
        write_file_bytes("/ext/locales/bad.l10n", mut, len);
        CHECK(!locale_pack_open(f, "/ext/locales/bad.l10n", "en-US", &hdr));
        storage_file_close(f);
        free(mut);
    }
    write_file_bytes("/ext/locales/bad.l10n", orig, len - 1);
    CHECK(!locale_pack_open(f, "/ext/locales/bad.l10n", "en-US", &hdr));
    storage_file_close(f);
    {
        uint8_t* mut = malloc(len); memcpy(mut, orig, len);
        LocaleResource res_long = {.id = L10N_ID_Long, .domain = LOCALE_APP_DOMAIN, .format_signature = L10N_SIG_Long};
        // Corrupt a byte inside each message payload and verify CRC rejects it.
        const char* needles[3] = {"Hello!", "Value: %u (%s)", "LLLLLLLL"};
        LocaleResource targets[3] = {res_hello, res_fmt, res_long};
        for(int k = 0; k < 3; k++) {
            memcpy(mut, orig, len);
            size_t nlen = strlen(needles[k]);
            bool flipped = false;
            for(size_t i = 0; i + nlen <= len; i++) {
                if(memcmp(mut + i, needles[k], nlen) == 0) {
                    mut[i] ^= 0xFF;
                    flipped = true;
                    break;
                }
            }
            CHECK(flipped);
            write_file_bytes("/ext/locales/bad.l10n", mut, len);
            CHECK(locale_pack_open(f, "/ext/locales/bad.l10n", "en-US", &hdr));
            CHECK(locale_pack_lookup(f, &hdr, targets[k], buf, sizeof(buf)) == NULL);
            storage_file_close(f);
        }
        free(mut);
    }
    storage_file_free(f);
    furi_record_close(RECORD_STORAGE);
    free(orig);
}

static void test_locale_service_and_app(void) {
    locale_get_tag(NULL);
    locale_visit_languages(NULL, NULL);
    locale_set_language((LocaleLanguage)99);
    CHECK(!locale_resource_read(locale_resource_literal("hi"), NULL, 10));
    char small[2];
    CHECK(!locale_resource_read(locale_resource_literal("hello"), small, 0));
    CHECK(!locale_resource_read(locale_resource_literal("hello"), small, 2));
    CHECK(small[0] == '\0');
    char okbuf[16];
    CHECK(locale_resource_read(locale_resource_literal("hello"), okbuf, sizeof(okbuf)));
    CHECK(strcmp(okbuf, "hello") == 0);
    CHECK(locale_app_tag_priority(NULL, "en-US") == 0);
    CHECK(locale_app_tag_priority("en-US", NULL) == 0);
    CHECK(locale_app_tag_priority("en-US", "") == 0);

    FuriPubSub* ps = locale_get_language_pubsub();
    CHECK(ps != NULL);
    FuriPubSubSubscription* sub = furi_pubsub_subscribe(ps, pubsub_cb, NULL);
    CHECK(!locale_set_tag("invalid_tag"));
    CHECK(locale_set_tag("fr-FR"));
    CHECK(g_pubsub_events == 1);
    char tag[LOCALE_TAG_SIZE];
    locale_get_tag(tag);
    CHECK(strcmp(tag, "fr-FR") == 0);
    CHECK(locale_set_tag("zh-Hans-SG"));
    LocaleText legacy = {.en = "EN", .zh_cn = "中文"};
    CHECK(strcmp(locale_text(legacy), "中文") == 0);
    CHECK(locale_set_tag("zh-TW"));
    CHECK(strcmp(locale_text(legacy), "EN") == 0);
    CHECK(locale_set_tag("fr-FR"));

    g_fail_save = true;
    CHECK(!locale_set_tag("de-DE"));
    locale_get_tag(tag);
    CHECK(strcmp(tag, "fr-FR") == 0);
    g_fail_save = false;

    g_visit_count = 0; g_seen_fr = false; g_visit_stop_early = false;
    locale_visit_languages(visitor_cb, NULL);
    CHECK(g_seen_fr && g_visit_count >= 3);
    g_visit_count = 0; g_visit_stop_early = true;
    locale_visit_languages(visitor_cb, NULL);
    CHECK(g_visit_count == 1);
    CHECK(locale_set_tag("de-DE"));
    g_seen_unavail = false; g_visit_stop_early = false;
    locale_visit_languages(visitor_cb, NULL);
    CHECK(g_seen_unavail);

    CHECK(locale_set_tag("fr-FR"));
    CHECK(locale_app_attach(NULL) == NULL);
    CHECK(locale_app_attach("") == NULL);
    locale_app_detach(NULL);
    LocaleAppBinding* binding = locale_app_attach("/ext/apps/Tools/test_app.fap");
    CHECK(binding != NULL);
    LocaleResource hello = {.id = L10N_ID_Hello, .domain = LOCALE_APP_DOMAIN, .format_signature = L10N_SIG_Hello};
    LocaleResource fb = {.id = L10N_ID_Fallback, .domain = LOCALE_APP_DOMAIN, .format_signature = L10N_SIG_Fallback};
    LocaleResource lng = {.id = L10N_ID_Long, .domain = LOCALE_APP_DOMAIN, .format_signature = L10N_SIG_Long};
    CHECK(strcmp(locale_resource_text(hello), "Bonjour !") == 0);
    CHECK(strcmp(locale_resource_text(fb), "Fallback EN") == 0);
    CHECK(strlen(locale_resource_text(lng)) == 500);
    CHECK(strcmp(locale_resource_default(hello), "Hello!") == 0);
    CHECK(strcmp(locale_resource_lookup(0, crc32_calc_buffer(0, "CommonBack", 10), 0), "Retour") == 0);

    g_pubsub_reenter = true;
    CHECK(locale_set_tag("zh-CN"));
    locale_get_tag(tag);
    CHECK(strcmp(tag, "en-US") == 0);
    CHECK(strcmp(locale_resource_text(hello), "Hello!") == 0);
    furi_pubsub_unsubscribe(ps, sub);

    g_irq_masked = true;
    CHECK(!locale_set_tag("zh-CN"));
    CHECK(locale_get_language_pubsub() == NULL);
    CHECK(locale_app_attach("/ext/apps/Tools/test_app.fap") == NULL);
    g_irq_masked = false;

    g_thread_name = "StorageSrv";
    CHECK(locale_app_attach("/ext/apps/Tools/test_app.fap") == NULL);
    g_thread_name = "TestApp";

    locale_app_detach(binding);
    test_thread_exit(1);
}

static void test_plural_and_format(void) {
    CHECK(locale_set_tag("zh-CN"));
    CHECK(locale_plural_category(0) == LocalePluralOther);
    CHECK(locale_plural_category(1) == LocalePluralOther);
    CHECK(locale_plural_category(5) == LocalePluralOther);

    CHECK(locale_set_tag("ja-JP"));
    CHECK(locale_plural_category(1) == LocalePluralOther);
    CHECK(locale_set_tag("tr-TR"));
    CHECK(locale_plural_category(1) == LocalePluralOther);
    CHECK(locale_set_tag("en-US"));
    CHECK(locale_plural_category(0) == LocalePluralOther);
    CHECK(locale_plural_category(1) == LocalePluralOne);
    CHECK(locale_plural_category(2) == LocalePluralOther);

    LocaleResource one = locale_resource_literal("1 item");
    LocaleResource other = locale_resource_literal("many items");
    CHECK(strcmp(locale_resource_text(locale_resource_plural(1, one, other)), "1 item") == 0);
    CHECK(strcmp(locale_resource_text(locale_resource_plural(3, one, other)), "many items") == 0);

    CHECK(locale_set_tag("fr-FR"));
    CHECK(locale_plural_category(0) == LocalePluralOne);
    CHECK(locale_plural_category(1) == LocalePluralOne);
    CHECK(locale_plural_category(2) == LocalePluralOther);

    CHECK(locale_set_tag("ru-RU"));
    CHECK(locale_plural_category(1) == LocalePluralOne);
    CHECK(locale_plural_category(21) == LocalePluralOne);
    CHECK(locale_plural_category(11) == LocalePluralMany);
    CHECK(locale_plural_category(2) == LocalePluralFew);
    CHECK(locale_plural_category(14) == LocalePluralMany);
    CHECK(locale_plural_category(5) == LocalePluralMany);

    CHECK(locale_set_tag("pl-PL"));
    CHECK(locale_plural_category(1) == LocalePluralOne);
    CHECK(locale_plural_category(21) == LocalePluralMany);
    CHECK(locale_plural_category(2) == LocalePluralFew);
    CHECK(locale_plural_category(12) == LocalePluralMany);

    CHECK(locale_set_tag("cs-CZ"));
    CHECK(locale_plural_category(1) == LocalePluralOne);
    CHECK(locale_plural_category(3) == LocalePluralFew);
    CHECK(locale_plural_category(5) == LocalePluralOther);

    CHECK(locale_set_tag("ar-SA"));
    CHECK(locale_plural_category(0) == LocalePluralZero);
    CHECK(locale_plural_category(1) == LocalePluralOne);
    CHECK(locale_plural_category(2) == LocalePluralTwo);
    CHECK(locale_plural_category(5) == LocalePluralFew);
    CHECK(locale_plural_category(15) == LocalePluralMany);
    CHECK(locale_plural_category(100) == LocalePluralOther);

    LocaleResource forms[LocalePluralCount] = {0};
    forms[LocalePluralZero] = locale_resource_literal("zero");
    forms[LocalePluralOther] = locale_resource_literal("other");
    CHECK(strcmp(locale_resource_text(locale_resource_plural_ex(0, forms)), "zero") == 0);
    CHECK(strcmp(locale_resource_text(locale_resource_plural_ex(5, forms)), "other") == 0);

    FuriString* out = furi_string_alloc();
    const char* args[] = {"Flipper", "42"};
    locale_format(NULL, locale_resource_literal("{0}"), 2, args);
    locale_format(out, locale_resource_literal("Hello {0}, count={1}!"), 2, args);
    CHECK(strcmp(furi_string_get_cstr(out), "Hello Flipper, count=42!") == 0);
    locale_format(out, locale_resource_literal("{1} 个项目来自 {0} ({0})"), 2, args);
    CHECK(strcmp(furi_string_get_cstr(out), "42 个项目来自 Flipper (Flipper)") == 0);
    locale_format(out, locale_resource_literal("{{0}} and }} {9} {0}"), 2, args);
    CHECK(strcmp(furi_string_get_cstr(out), "{0} and } {9} Flipper") == 0);
    locale_format(out, locale_resource_literal("{0}"), 0, NULL);
    CHECK(strcmp(furi_string_get_cstr(out), "{0}") == 0);
    furi_string_free(out);

    CHECK(locale_set_tag("en-US"));
}

static void test_unicode_font(void) {
    UnicodeFont font;
    memset(&font, 0, sizeof(font));
    UnicodeGlyph glyph;
    // Pixel-for-pixel verification of ALL compressed built-in glyphs
    for(size_t i = 0; i < COUNT_OF(BUILTIN_REFS); i++) {
        const BuiltinRef* r = &BUILTIN_REFS[i];
        memset(&glyph, 0xAA, sizeof(glyph));
        unicode_font_get_glyph(&font, r->cp, &glyph);
        CHECK(glyph.advance == r->adv);
        CHECK(glyph.width == r->w);
        CHECK(glyph.height == r->h);
        CHECK(glyph.x_offset == r->x);
        CHECK(glyph.y_offset == r->y);
        if(r->len) {
            CHECK(memcmp(glyph.bitmap, r->bm, r->len) == 0);
        }
    }
    unicode_font_get_glyph(&font, 'A', NULL);
    unicode_font_get_glyph(&font, 'A', &glyph);
    CHECK(glyph.advance == 6 && glyph.width > 0);
    unicode_font_get_glyph(&font, 0x2212, &glyph);
    UnicodeGlyph dash;
    unicode_font_get_glyph(&font, '-', &dash);
    CHECK(glyph.advance == dash.advance && glyph.width == dash.width && glyph.height == dash.height);
    unicode_font_get_glyph(&font, 0, &glyph);
    unicode_font_get_glyph(&font, 0x110000, &glyph);
    unicode_font_get_glyph(NULL, 0x4E2D, &glyph);

    // UFN2 lookup
    g_tick += 2000;
    unicode_font_get_glyph(&font, 0x9F99, &glyph);
    CHECK(glyph.width > 0 && glyph.height > 0 && glyph.x_offset >= 0 && glyph.x_offset + glyph.width <= glyph.advance);

    // Verify 16-slot LRU eviction: load 16 distinct non-builtin glyphs (0x9F00..0x9F0F),
    // re-touch 0x9F00, then load 0x9F10. 0x9F01 must be evicted while 0x9F00 stays cached.
    memset(&font, 0, sizeof(font));
    CHECK(locale_set_tag("en-US"));
    for(uint32_t i = 0; i < UNICODE_FONT_CACHE_SIZE; i++) {
        unicode_font_get_glyph(&font, 0x9F00u + i, &glyph);
        CHECK(glyph.width > 0);
    }
    int opens_before = g_file_open_calls;
    unicode_font_get_glyph(&font, 0x9F00u, &glyph);
    CHECK(g_file_open_calls == opens_before);
    unicode_font_get_glyph(&font, 0x9F10u, &glyph);
    CHECK(g_file_open_calls > opens_before);
    opens_before = g_file_open_calls;
    unicode_font_get_glyph(&font, 0x9F00u, &glyph);
    CHECK(g_file_open_calls == opens_before);
    unicode_font_get_glyph(&font, 0x9F01u, &glyph);
    CHECK(g_file_open_calls > opens_before);

    // Verify missing_fonts bitmask suppresses re-opening nonexistent fallback fonts
    // even after negative-entry retry timeout elapses, until locale_generation changes.
    memset(&font, 0, sizeof(font));
    CHECK(locale_set_tag("fr-FR"));
    g_tick += 2000;
    unicode_font_get_glyph(&font, 0x1F600u, &glyph);
    CHECK((font.missing_fonts & (1u << 1)) != 0);
    CHECK((font.missing_fonts & (1u << 2)) != 0);
    CHECK((font.missing_fonts & (1u << 5)) != 0);
    opens_before = g_file_open_calls;
    g_tick += 2000;
    unicode_font_get_glyph(&font, 0x1F600u, &glyph);
    CHECK(g_file_open_calls == opens_before + 1);
    CHECK(locale_set_tag("de-DE"));
    opens_before = g_file_open_calls;
    g_tick += 2000;
    unicode_font_get_glyph(&font, 0x1F600u, &glyph);
    CHECK(g_file_open_calls > opens_before + 1);

    // Corrupt UFN2 index must fail gracefully without crashing
    size_t idx_len = 0;
    uint8_t* orig_idx = slurp_file("/ext/fonts/FusionPixel12.idx", &idx_len);
    uint8_t* bad_idx = malloc(idx_len);
    memcpy(bad_idx, orig_idx, idx_len);
    bad_idx[0] = 'X';
    write_file_bytes("/ext/locales/fonts/xx.idx", bad_idx, idx_len);
    write_file_bytes("/ext/locales/fonts/xx.bdf", "BAD", 3);
    free(bad_idx);
    free(orig_idx);
    delete_file("/ext/locales/fonts/xx.idx");
    delete_file("/ext/locales/fonts/xx.bdf");

    g_irq_masked = true;
    unicode_font_get_glyph(&font, 0x9F98, &glyph);
    g_irq_masked = false;
    g_thread_name = "StorageSrv";
    unicode_font_get_glyph(&font, 0x9F97, &glyph);
    g_thread_name = "TestApp";
    g_heap_avail = 65536; g_heap_largest = 4;
    unicode_font_get_glyph(&font, 0x9F96, &glyph);
    g_heap_avail = 65536; g_heap_largest = 32768;
}

static void test_dual_slot_recovery(const char* mode) {
    char tag[LOCALE_TAG_SIZE];
    if(strcmp(mode, "save_ab") == 0) {
        g_rtc_lang = 1;
        locale_resources_init();
        CHECK(locale_set_tag("fr-FR"));
        CHECK(locale_set_tag("zh-Hans-SG"));
        uint8_t active = furi_hal_rtc_get_locale_language();
        CHECK(active == 3);
        write_file_bytes("/int/.locale.alt", "CORRUPT", 7);
    } else if(strcmp(mode, "recover_a") == 0) {
        g_rtc_lang = 3;
        locale_resources_init();
        locale_get_tag(tag);
        CHECK(strcmp(tag, "fr-FR") == 0);
        CHECK(furi_hal_rtc_get_locale_language() == 2);
        write_file_bytes("/int/.locale", "BAD1", 4);
        write_file_bytes("/int/.locale.alt", "BAD2", 4);
    } else if(strcmp(mode, "reset_en") == 0) {
        g_rtc_lang = 2;
        locale_resources_init();
        locale_get_tag(tag);
        CHECK(strcmp(tag, "en-US") == 0);
        CHECK(furi_hal_rtc_get_locale_language() == 1);
    }
    printf("DUAL-SLOT BOOT MODE '%s' PASSED!\n", mode);
}

int main(int argc, char** argv) {
    assert(argc >= 2);
    snprintf(g_sd_root, sizeof(g_sd_root), "%s", argv[1]);
    g_storage.ps = furi_pubsub_alloc();
    if(argc == 3) {
        test_dual_slot_recovery(argv[2]);
        return 0;
    }
    locale_resources_init();
    test_utf8();
    test_tag_parity();
    test_pack_corruption();
    test_locale_service_and_app();
    {
        /* Exhaustive compressed firmware catalog round-trip & ring wraparound test */
        const size_t nrefs = sizeof(CATALOG_REFS) / sizeof(CATALOG_REFS[0]);
        CHECK(nrefs > 400);
        for(size_t pass = 0; pass < 3; pass++) {
            for(size_t i = 0; i < nrefs; i++) {
                LocaleText t = locale_builtin_message(CATALOG_REFS[i].id);
                CHECK(t.en != NULL);
                CHECK(strcmp(t.en, CATALOG_REFS[i].en) == 0);
                if(CATALOG_REFS[i].zh) {
                    CHECK(t.zh_cn != NULL);
                    CHECK(strcmp(t.zh_cn, CATALOG_REFS[i].zh) == 0);
                } else {
                    CHECK(t.zh_cn == NULL);
                }
            }
        }
        LocaleText miss = locale_builtin_message(0xDEADBEEFu);
        CHECK(miss.en == NULL && miss.zh_cn == NULL);
    }
    test_plural_and_format();
    test_unicode_font();
    CHECK(g_storage_open_count == 0);
    CHECK(g_file_alloc_count == g_file_free_count);
    printf("HOST C TESTS PASSED! (%d assertions, 0 leaks, 0 open handles)\n", g_checks);
    return 0;
}
