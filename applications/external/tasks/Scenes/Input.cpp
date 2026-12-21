#include "Input.hpp"

bool FTasks::Input::event(void* context, const SceneManagerEvent event) noexcept
{
    auto* app = static_cast<UFZ::Application*>(context);
    if (event.type == SceneManagerEventTypeCustom)
    {
        FORCE_NEXT_SCENE(app, event.event);
        return true;
    }
    if (event.type == SceneManagerEventTypeBack)
    {
        auto* ctx = CTX(app->getUserPointer());
        if (ctx->bMakingNewNote)
        {
            ctx->containers.todo.erase(ctx->containers.todo.begin() + static_cast<NoteContainer::difference_type>(ctx->currentNoteIndex));
            ctx->currentNoteIndex = 0;
            ctx->bMakingNewNote = false;
            FORCE_NEXT_SCENE(app, Scenes::MAIN_MENU);
            return true;
        }
    }
    return false;
}