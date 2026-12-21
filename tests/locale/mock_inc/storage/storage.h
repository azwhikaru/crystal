#pragma once
#include <furi.h>
#include <core/pubsub.h>

#define RECORD_STORAGE "storage"
#define EXT_PATH(x) "/ext/" x
#define INT_PATH(x) "/int/" x
#define FSAM_READ 1
#define FSOM_OPEN_EXISTING 1
#define FSE_OK 0
#define FSE_NOT_READY 1

typedef int FS_Error;
typedef struct Storage Storage;
typedef struct File File;
typedef struct {
    uint8_t flags;
    uint64_t size;
} FileInfo;
#define FSF_DIRECTORY 1
static inline bool file_info_is_dir(const FileInfo* info) { return (info->flags & FSF_DIRECTORY) != 0; }

typedef enum {
    StorageEventTypeCardMount = 1,
    StorageEventTypeCardUnmount = 2,
    StorageEventTypeCardMountError = 3,
} StorageEventType;
typedef struct {
    StorageEventType type;
} StorageEvent;

FuriPubSub* storage_get_pubsub(Storage* storage);
FS_Error storage_sd_status(Storage* storage);
File* storage_file_alloc(Storage* storage);
void storage_file_free(File* file);
bool storage_file_open(File* file, const char* path, int access_mode, int open_mode);
bool storage_file_close(File* file);
size_t storage_file_read(File* file, void* buff, size_t bytes_to_read);
bool storage_file_seek(File* file, uint32_t offset, bool from_start);
uint64_t storage_file_size(File* file);
bool storage_dir_open(File* file, const char* path);
bool storage_dir_close(File* file);
bool storage_dir_read(File* file, FileInfo* fileinfo, char* name, uint16_t name_length);
