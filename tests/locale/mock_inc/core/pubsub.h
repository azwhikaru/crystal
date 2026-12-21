#pragma once
#include <stddef.h>
typedef struct FuriPubSub FuriPubSub;
typedef struct FuriPubSubSubscription FuriPubSubSubscription;
typedef void (*FuriPubSubCallback)(const void* message, void* context);
FuriPubSub* furi_pubsub_alloc(void);
void furi_pubsub_free(FuriPubSub* ps);
FuriPubSubSubscription* furi_pubsub_subscribe(FuriPubSub* ps, FuriPubSubCallback cb, void* ctx);
void furi_pubsub_unsubscribe(FuriPubSub* ps, FuriPubSubSubscription* sub);
void furi_pubsub_publish(FuriPubSub* ps, void* message);
