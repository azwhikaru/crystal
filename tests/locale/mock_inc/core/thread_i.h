#pragma once
void* furi_thread_local_get(const void* key);
void furi_thread_local_set(const void* key, void* value, void (*destroy)(void*));
void furi_thread_local_remove(const void* key);
