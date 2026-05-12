#include <furi.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/text_box.h>
#include <gui/modules/text_input.h>
#include <stdlib.h>
#include <string.h>

#include "vin_decode.h"

typedef struct {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    TextInput* text_input;
    TextBox* text_box;
    char vin[18];
    FuriString* report;
    bool on_report;
} VinApp;

typedef enum {
    VinViewInput = 0,
    VinViewReport = 1,
} VinView;

static bool vin_text_validator(const char* text, FuriString* error, void* context) {
    UNUSED(context);
    const size_t n = strlen(text);
    if(n != 17) {
        if(error) {
            furi_string_printf(error, "Need 17 characters");
        }
        return false;
    }
    for(size_t i = 0; i < n; i++) {
        char c = text[i];
        if(c >= 'a' && c <= 'z') {
            c = (char)(c - 32);
        }
        if(c == 'I' || c == 'O' || c == 'Q') {
            if(error) {
                furi_string_printf(error, "Letters I, O, Q are not used");
            }
            return false;
        }
        if(!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z'))) {
            if(error) {
                furi_string_printf(error, "Use A-Z and 0-9 only");
            }
            return false;
        }
    }
    return true;
}

static void vin_on_input_done(void* context) {
    VinApp* app = context;
    vin_build_report(app->vin, app->report);
    text_box_reset(app->text_box);
    text_box_set_font(app->text_box, TextBoxFontText);
    text_box_set_focus(app->text_box, TextBoxFocusStart);
    text_box_set_text(app->text_box, furi_string_get_cstr(app->report));
    app->on_report = true;
    view_dispatcher_switch_to_view(app->view_dispatcher, VinViewReport);
}

static bool vin_navigation(void* context) {
    VinApp* app = context;
    if(app->on_report) {
        app->on_report = false;
        view_dispatcher_switch_to_view(app->view_dispatcher, VinViewInput);
        return true;
    }
    view_dispatcher_stop(app->view_dispatcher);
    return true;
}

int32_t vin_checker_app(void* p) {
    UNUSED(p);

    VinApp* app = malloc(sizeof(VinApp));
    furi_check(app);
    memset(app, 0, sizeof(VinApp));
    app->report = furi_string_alloc();

    app->gui = furi_record_open(RECORD_GUI);
    app->view_dispatcher = view_dispatcher_alloc();
    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);
    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);
    view_dispatcher_set_navigation_event_callback(app->view_dispatcher, vin_navigation);

    app->text_input = text_input_alloc();
    text_input_set_header_text(app->text_input, "Enter 17-char VIN");
    text_input_set_minimum_length(app->text_input, 17);
    text_input_set_validator(app->text_input, vin_text_validator, app);
    text_input_set_result_callback(
        app->text_input, vin_on_input_done, app, app->vin, sizeof(app->vin), false);
    app->vin[0] = '\0';

    app->text_box = text_box_alloc();

    view_dispatcher_add_view(app->view_dispatcher, VinViewInput, text_input_get_view(app->text_input));
    view_dispatcher_add_view(
        app->view_dispatcher, VinViewReport, text_box_get_view(app->text_box));

    view_dispatcher_switch_to_view(app->view_dispatcher, VinViewInput);
    view_dispatcher_run(app->view_dispatcher);

    view_dispatcher_remove_view(app->view_dispatcher, VinViewReport);
    view_dispatcher_remove_view(app->view_dispatcher, VinViewInput);
    view_dispatcher_free(app->view_dispatcher);

    text_box_free(app->text_box);
    text_input_free(app->text_input);
    furi_record_close(RECORD_GUI);

    furi_string_free(app->report);
    free(app);

    return 0;
}
