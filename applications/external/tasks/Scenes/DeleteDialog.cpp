#include "DeleteDialog.hpp"

void FTasks::DeleteDialog::callback(const DialogExResult result, void* context) noexcept
{
    const auto* app = static_cast<UFZ::Application*>(context);
    if (result == DialogExResultRight)
    {
        const auto* ctx = CTX(app->getUserPointer());
        ctx->currentContainer->erase(ctx->currentContainer->begin() + static_cast<NoteContainer::difference_type>(ctx->currentNoteIndex));
    }
    SEND_CUSTOM_EVENT(app, Scenes::MAIN_MENU);
}

void FTasks::DeleteDialog::enter(void* context) noexcept
{
    auto* popup = GET_WIDGET_P(context, UFZ::DialogEx, Scenes::DELETE);
    auto* ctx = CTX(popup->application->getUserPointer());

    popup->reset();
    ::DialogEx* dialog = *popup;
    dialog_ex_set_context(dialog, popup->application);
    dialog_ex_set_header_ref(dialog, L10N_REF(DeleteQuestion), 64, 3, AlignCenter, AlignTop);
    dialog_ex_set_text(dialog, (*ctx->currentContainer)[ctx->currentNoteIndex].first.c_str(), 4, 17, AlignLeft, AlignTop);
    dialog_ex_set_left_button_text_ref(dialog, L10N_REF(Cancel));
    dialog_ex_set_right_button_text_ref(dialog, L10N_REF(Delete));
    dialog_ex_set_result_callback(dialog, callback);
    RENDER_VIEW(popup->application, Scenes::DELETE);
}

bool FTasks::DeleteDialog::event(void* context, const SceneManagerEvent event) noexcept
{
    if (event.type == SceneManagerEventTypeCustom)
    {
        FORCE_NEXT_SCENE(static_cast<UFZ::Application*>(context), event.event);
        return true;
    }
    return false;
}

void FTasks::DeleteDialog::exit(void* context)
{
    GET_WIDGET_P(context, UFZ::DialogEx, Scenes::DELETE)->reset();
}