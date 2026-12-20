#pragma once

#include "thread.h"

void furi_thread_init(void);

void furi_thread_scrub(void);

/** Internal thread-owned storage. Keys have static lifetime and destructors
 * run on the owning thread before its callback's allocation balance is checked.
 */
void* furi_thread_local_get(const void* key);
void furi_thread_local_set(const void* key, void* value, void (*destroy)(void*));
void furi_thread_local_remove(const void* key);
