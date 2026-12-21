#include "Description.hpp"

void FTasks::Description::enter(void* context) noexcept
{
    auto* popup = GET_WIDGET_P(context, UFZ::Widget, Scenes::DESCRIPTION);
    const auto* ctx = CTX(popup->application->getUserPointer());
    popup->reset();

    ::Widget* widget = *popup;
    widget_add_string_element_ref(widget, 64, 3, AlignCenter, AlignTop, FontPrimary, L10N_REF(Description));
    widget_add_text_scroll_element(
        widget, 4, 17, 120, 46, (*ctx->currentContainer)[ctx->currentNoteIndex].second.c_str());
    RENDER_VIEW(popup->application, Scenes::DESCRIPTION);
}

bool FTasks::Description::event(void* context, const SceneManagerEvent event) noexcept
{
    UNUSED(context); UNUSED(event);
    return false;
}

void FTasks::Description::exit(void* context) noexcept
{
    GET_WIDGET_P(context, UFZ::Widget, Scenes::DESCRIPTION)->reset();
}