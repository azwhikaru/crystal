#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <core/string.h>
#include <core/pubsub.h>

#define UNUSED(x) ((void)(x))
#define COUNT_OF(x) (sizeof(x) / sizeof((x)[0]))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define FURI_CRITICAL_ENTER() ((void)0)
#define FURI_CRITICAL_EXIT() ((void)0)
#define furi_check(expr) do { if(!(expr)) { fprintf(stderr, "furi_check failed: %s (%s:%d)\n", #expr, __FILE__, __LINE__); exit(2); } } while(0)
#define furi_assert(expr) furi_check(expr)

typedef struct FuriMutex FuriMutex;
typedef enum { FuriMutexTypeNormal = 0 } FuriMutexType;
#define FuriWaitForever UINT32_MAX
FuriMutex* furi_mutex_alloc(FuriMutexType type);
void furi_mutex_free(FuriMutex* mutex);
int furi_mutex_acquire(FuriMutex* mutex, uint32_t timeout);
int furi_mutex_release(FuriMutex* mutex);

typedef struct FuriThread FuriThread;
typedef void* FuriThreadId;
FuriThread* furi_thread_get_current(void);
FuriThreadId furi_thread_get_current_id(void);
const char* furi_thread_get_name(FuriThreadId id);

bool furi_kernel_is_running(void);
bool furi_kernel_is_irq_or_masked(void);
bool furi_record_exists(const char* name);
void* furi_record_open(const char* name);
void furi_record_close(const char* name);
uint32_t furi_get_tick(void);
uint32_t furi_ms_to_ticks(uint32_t ms);

size_t memmgr_get_free_heap(void);
void* memmgr_alloc_from_pool(size_t size);
