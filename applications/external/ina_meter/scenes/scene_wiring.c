/* 
 * This file is part of the INA Meter application for Flipper Zero (https://github.com/cepetr/flipper-tina).
 * 
 * This program is free software: you can redistribute it and/or modify  
 * it under the terms of the GNU General Public License as published by  
 * the Free Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful, but 
 * WITHOUT ANY WARRANTY; without even the implied warranty of 
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU 
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License 
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include <locale/locale_strings.h>
#include "app.h"

void scene_wiring_on_enter(void* context) {
    App* app = (App*)context;

    popup_set_header_ref(app->popup, L10N_REF(UiWiring), 0, 0, AlignLeft, AlignTop);

    popup_set_text_ref(app->popup, L10N_REF(UiC016SCLC115SDA3V3), 4, 16, AlignLeft, AlignTop);

    view_dispatcher_switch_to_view(app->view_dispatcher, AppViewWiring);
}

bool scene_wiring_on_event(void* context, SceneManagerEvent event) {
    bool consumed = false;

    UNUSED(context);
    UNUSED(event);

    return consumed;
}

void scene_wiring_on_exit(void* context) {
    App* app = (App*)context;

    popup_reset(app->popup);
}
