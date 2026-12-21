#include <locale/locale_strings.h>
#include "../seader_i.h"
#include <dolphin/dolphin.h>

void seader_scene_read_picopass_on_enter(void* context) {
    Seader* seader = context;
    dolphin_deed(DolphinDeedNfcRead);

    // Setup view
    Popup* popup = seader->popup;
    popup_set_header_ref(popup, L10N_REF(UiDetectingPicopassCard), 68, 30, AlignLeft, AlignTop);
    popup_set_icon(popup, 0, 3, &I_RFIDDolphinReceive_97x61);

    // Start worker
    view_dispatcher_switch_to_view(seader->view_dispatcher, SeaderViewPopup);

    seader->worker->stage = SeaderPollerEventTypeCardDetect;
    seader_credential_clear(seader->credential);
    seader->credential->type = SeaderCredentialTypePicopass;
    seader->picopass_poller = picopass_poller_alloc(seader->nfc);
    picopass_poller_start(seader->picopass_poller, seader_worker_poller_callback_picopass, seader);

    seader_blink_start(seader);
}

bool seader_scene_read_picopass_on_event(void* context, SceneManagerEvent event) {
    Seader* seader = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == SeaderCustomEventWorkerExit) {
            scene_manager_next_scene(seader->scene_manager, SeaderSceneReadCardSuccess);
            consumed = true;
        } else if(event.event == SeaderCustomEventPollerDetect) {
            Popup* popup = seader->popup;
            popup_set_header_ref(popup, L10N_REF(UiDONTMOVE), 68, 30, AlignLeft, AlignTop);
            consumed = true;
        } else if(event.event == SeaderCustomEventPollerSuccess) {
            scene_manager_next_scene(seader->scene_manager, SeaderSceneReadCardSuccess);
            consumed = true;
        }

    } else if(event.type == SceneManagerEventTypeBack) {
        scene_manager_search_and_switch_to_previous_scene(
            seader->scene_manager, SeaderSceneSamPresent);
        consumed = true;
    }
    return consumed;
}

void seader_scene_read_picopass_on_exit(void* context) {
    Seader* seader = context;

    if(seader->picopass_poller) {
        picopass_poller_stop(seader->picopass_poller);
        picopass_poller_free(seader->picopass_poller);
        seader->picopass_poller = NULL;
    }

    // Clear view
    popup_reset(seader->popup);

    seader_blink_stop(seader);
}
