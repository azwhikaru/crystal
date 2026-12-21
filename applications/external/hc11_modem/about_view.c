/***
 * HC-11 wireless modem emulator for the Flipper Zero
 * Version: 1.2
 *
 * About view
***/

/*** Includes ***/
#include <gui/elements.h>
#include <locale/locale_strings.h>
#include "common.h"
#include "hc11_modem_icons.h"	/* Generated from images in assets */



/*** Routines ***/

/** About view enter callback **/
void about_view_enter_callback(void *ctx) {

  App *app = (App *)ctx;

  with_view_model(app->about_view, AboutModel *about_model,
	{
	  /* Start at the first screen */
	  about_model->screen = 0;
	},
	false);
}



/** Draw callback for the about view **/
void about_view_draw_callback(Canvas *canvas, void *model) {

  AboutModel *about_model = (AboutModel *)model;

  /* Which screen should we draw? */
  switch(about_model->screen) {

    /* Draw the splash screen with the version number */
    case 0:

      /* Draw the screen's background */
      canvas_draw_icon(canvas, 0, 0, &I_about_splash);

      /* Draw "modem" and the app's version number */
      canvas_set_font(canvas, FontPrimary);
      elements_draw_fitted_text(canvas, 90, 15, AlignLeft, AlignBottom, 38, L10N(UiModem));
      elements_draw_fitted_text(canvas, 90, 28, AlignLeft, AlignBottom, 6, L10N(UiV));
      canvas_draw_str(canvas, 96, 28, VERSION);

      /* Draw a right arrow at the top right */
      canvas_draw_icon(canvas, 124, 0, &I_arrow_right);

      break;


    /* Draw the app's purpose description screen */
    case 1:

      /* Draw the title */
      canvas_set_font(canvas, FontPrimary);
      elements_draw_fitted_text(canvas, 64, MAX(10, (int32_t)canvas_current_font_ascent(canvas)), AlignCenter, AlignBottom, 116, L10N(UiHC11Modem));

      /* Draw the URL */
      canvas_draw_str(canvas, 7, 62, L10N_VERBATIM("https://www.hc01.com/"));

      /* Draw the description */
      canvas_set_font(canvas, FontSecondary);
      elements_draw_fitted_text(canvas, 4, 29, AlignLeft, AlignBottom, 120, L10N(UiSendDataToFromAHC11));
      elements_draw_fitted_text(canvas, 11, 40, AlignLeft, AlignBottom, 117, L10N(UiWirelessRFUARTModule));

      /* Draw a left arrow at the top left */
      canvas_draw_icon(canvas, 0, 0, &I_arrow_left);

      /* Draw a right arrow at the top right */
      canvas_draw_icon(canvas, 124, 0, &I_arrow_right);

      break;

    /* Draw the warning about the app's limitation */
    case 2:

      /* Draw the title */
      canvas_set_font(canvas, FontPrimary);
      elements_draw_fitted_text(canvas, 38, MAX(8, (int32_t)canvas_current_font_ascent(canvas)), AlignLeft, AlignBottom, 90, L10N(UiWARNING));

      /* Draw the description */
      canvas_set_font(canvas, FontSecondary);
      elements_draw_fitted_text(canvas, 4, 29, AlignLeft, AlignBottom, 120, L10N(UiCurrentlyOnlyTransmissions));
      elements_draw_fitted_text(canvas, 4, 40, AlignLeft, AlignBottom, 120, L10N(UiMode3FU3WorksReliably));
      elements_draw_fitted_text(canvas, 3, 51, AlignLeft, AlignBottom, 125, L10N(UiMode1FU1InReceptionOnly));

      /* Draw a left arrow at the top left */
      canvas_draw_icon(canvas, 0, 0, &I_arrow_left);

      break;
  }
}



/** Input callback for the about view**/
bool about_view_input_callback(InputEvent *evt, void *ctx) {

  App *app = (App *)ctx;
  AboutModel *about_model = view_get_model(app->about_view);
  bool evt_handled = false;

  /* Was the event a button press? */
  if(evt->type == InputTypePress)

    /* Which button was pressed? */
    switch(evt->key) {

      /* OK button: cycle screens */
      case InputKeyOk:
        FURI_LOG_D(TAG, "OK button pressed");
        about_model->screen = (about_model->screen + 1) % 3;
        evt_handled = true;
        break;

      /* Right button: go to the next screen */
      case InputKeyRight:
        FURI_LOG_D(TAG, "Right button pressed");
        about_model->screen = about_model->screen < 2? about_model->screen + 1 :
							about_model->screen;
        evt_handled = true;
        break;

      /* Left button: go to the previous screen */
      case InputKeyLeft:
        FURI_LOG_D(TAG, "Left button pressed");
        about_model->screen = about_model->screen > 0? about_model->screen - 1 :
							about_model->screen;
        evt_handled = true;
        break;

      default:
        evt_handled = false;
    }

  /* If we haven't handled this event, return now */
  if(!evt_handled)
    return false;

  /* Trigger an about view redraw */
  with_view_model(app->about_view, AboutModel *_model, {UNUSED(_model);}, true);

  /* We handled the event */
  return true;
}
