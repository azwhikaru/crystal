#define _POSIX_C_SOURCE 200809L
#include <FreeRTOS.h>
#include <furi.h>
#include <furi_hal.h>
#include <core/pubsub.h>
#include <storage/storage.h>
#include <toolbox/crc32_calc.h>
#include <toolbox/utf8.h>
#include <locale/locale_pack_i.h>
#include <parity.h>
#include "locale_pack.c"

static uint32_t tbl[256];
static bool ready;
uint32_t crc32_calc_buffer(uint32_t crc, const void* b, size_t n) {
    if(!ready) {
        for(uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for(int j = 0; j < 8; j++) c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            tbl[i] = c;
        }
        ready = true;
    }
    crc ^= 0xFFFFFFFFu;
    const uint8_t* p = b;
    for(size_t i = 0; i < n; i++) crc = tbl[(crc ^ p[i]) & 0xFFu] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}
bool locale_heap_has_block(size_t s) { (void)s; return true; }
bool storage_file_open(File* f, const char* p, int a, int o) { (void)f; (void)p; (void)a; (void)o; return false; }
size_t storage_file_read(File* f, void* b, size_t n) { (void)f; (void)b; (void)n; return 0; }
bool storage_file_seek(File* f, uint32_t o, bool s) { (void)f; (void)o; (void)s; return false; }
uint64_t storage_file_size(File* f) { (void)f; return 0; }

int main(void) {
    for(size_t i = 0; i < COUNT_OF(PY_FMTS); i++) {
        uint32_t got = locale_format_signature(PY_FMTS[i].text);
        if(got != PY_FMTS[i].sig) {
            fprintf(
                stderr,
                "FMT SIG MISMATCH [%zu] %s: got=0x%08X expected=0x%08X\n",
                i,
                PY_FMTS[i].text,
                got,
                PY_FMTS[i].sig);
            return 1;
        }
    }
    printf("C-VS-PYTHON FORMAT SIGNATURE PARITY PASSED! (%zu vectors)\n", COUNT_OF(PY_FMTS));
    return 0;
}
