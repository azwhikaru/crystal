#include <locale/locale_strings.h>
#include "view_about.h"

/**
 * @brief      Callback for returning to submenu.
 * @details    This function is called when user press back button.
 * @param      context  The context - unused
 * @return     next view id
*/
uint32_t uhf_reader_navigation_about_submenu_callback(void* context) {
    UNUSED(context);
    return UHFReaderViewSubmenu;
}

/**
 * @brief      Allocates the about screen
 * @details    Allocates the contents of the about screen.
 * @param      app  The UHFReaderApp used to allocate variables 
*/
void view_about_alloc(UHFReaderApp* App) {
    
    //Creating the about widget 
    App->WidgetAbout = widget_alloc();
    FuriString* TmpString = furi_string_alloc();
    widget_add_text_box_element(
        App->WidgetAbout, 0, 0, 128, 14, AlignCenter, AlignBottom, UHF_RFID_BLANK_INV, false);
    widget_add_text_box_element(
        App->WidgetAbout, 0, 0, 128, 14, AlignCenter, AlignBottom, UHF_RFID_NAME, false);
    
    //Adding version and developer information
    furi_string_printf(TmpString, "\e#%s\n", L10N(UiInformation));
    furi_string_cat_printf(TmpString, L10N(UiVersion), UHF_RFID_VERSION_APP);
    furi_string_cat_printf(TmpString, L10N(UiDevelopedBy), UHF_RFID_MEM_DEVELOPER);
    furi_string_cat_printf(TmpString, L10N(UiGithub), UHF_RFID_GITHUB);
    furi_string_cat_printf(TmpString, "\e#%s\n", L10N(UiDescription));
    
    //Section with high level overview of app functions 
    furi_string_cat_printf(
        TmpString,
        "%s", L10N(UiUHFRFIDReaderMadeForUseWith));
   
    //Hardware requirements
    furi_string_cat_printf(TmpString, "\e#%s\n", L10N(UiHardwareRequirements));
    furi_string_cat_printf(
        TmpString,
        "%s", L10N(UiAnyOfTheseOptionsWorkHoweverChanges));

    //The configuration screen
    furi_string_cat_printf(TmpString, "\e#%s\n", L10N(UiConfiguration));
    furi_string_cat_str(TmpString, L10N(UiToOperateSelectTheReaderModuleFirst));
    furi_string_cat_str(TmpString, L10N(UiDefaultAccessPasswordForReadingWritingSet));
        
    
    //Read screen information
    furi_string_cat_printf(TmpString, "\e#%s\n", L10N(UiRead_0681ba81));
    furi_string_cat_printf(
        TmpString,
        "%s", L10N(UiTheReadMenuHasTheFollowingOptions));
    
    //Write screen information
    furi_string_cat_printf(TmpString, "\e#%s\n", L10N(UiWrite));
    furi_string_cat_printf(
        TmpString,
        "%s", L10N(UiTheWriteMenuHasTheFollowingOptions));
    
    furi_string_cat_printf(TmpString, "\e#%s\n", L10N(UiLock));
    furi_string_cat_printf(
        TmpString,
        "%s", L10N(UiTheLockMenuHasTheFollowingOptions));
    furi_string_cat_printf(TmpString, "\e#%s\n", L10N(UiKill));
    furi_string_cat_printf(
        TmpString,
        "%s", L10N(UiTheKillMenuHasTheFollowingOptions));
    
    //Adding the widget to the view dispatcher 
    widget_add_text_scroll_element(
        App->WidgetAbout, 0, 16, 128, 50, furi_string_get_cstr(TmpString));
    furi_string_free(TmpString);
    view_set_previous_callback(
        widget_get_view(App->WidgetAbout), uhf_reader_navigation_about_submenu_callback);
    view_dispatcher_add_view(
        App->ViewDispatcher, UHFReaderViewAbout, widget_get_view(App->WidgetAbout));
}

/**
 * @brief      Frees the about view
 * @details    Frees all variables associated with the about widget.
 * @param      app  The UHFReaderApp - used to free the widget.
*/
void view_about_free(UHFReaderApp* App) {
    view_dispatcher_remove_view(App->ViewDispatcher, UHFReaderViewAbout);
    widget_free(App->WidgetAbout);
}
