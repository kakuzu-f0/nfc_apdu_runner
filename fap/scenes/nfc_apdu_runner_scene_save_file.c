// ────────────[ KAKUZU ]────────────────────────────
// | Discord  : kakuzu_f0
// | Telegram : kakuzu_f0
// | Github   : kakuzu-f0
// | File     : nfc_apdu_runner_scene_save_file.c
// | License  : MIT License © 2026 Kakuzu
// | Brief    : Save file scene with automatic .txt extension
// | Original : https://github.com/SpenserCai/nfc_apdu_runner
// | Modified : Added automatic .txt extension for files without extension
// ────────────────★─────────────────────────────────

#include "../nfc_apdu_runner.h"
#include "nfc_apdu_runner_scene.h"
#include <toolbox/path.h>

// Text input callback function
static void nfc_apdu_runner_scene_save_file_text_input_callback(void* context) {
    NfcApduRunner* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, NfcApduRunnerCustomEventViewExit);
}

// Save file scene enter callback
void nfc_apdu_runner_scene_save_file_on_enter(void* context) {
    NfcApduRunner* app = context;

    // Allocate text input view
    TextInput* text_input = app->text_input;

    // Extract original filename as default value
    FuriString* filename_str = furi_string_alloc();
    FuriString* file_path_str = furi_string_alloc_set(app->file_path);
    path_extract_filename(file_path_str, filename_str, true);

    // Check if filename already has an extension
    bool has_extension = false;
    size_t dot_pos = furi_string_search_rchar(filename_str, '.');
    if(dot_pos != FURI_STRING_FAILURE) {
        has_extension = true;
    }

    // If no extension, add .txt
    if(!has_extension) {
        furi_string_cat_str(filename_str, ".txt");
    }

    // Set up text input
    text_input_reset(text_input);
    text_input_set_header_text(text_input, "Input save file name");
    text_input_set_result_callback(
        text_input,
        nfc_apdu_runner_scene_save_file_text_input_callback,
        app,
        app->file_name_buf,
        MAX_FILENAME_LEN,
        true);

    // Set default filename
    strncpy(app->file_name_buf, furi_string_get_cstr(filename_str), MAX_FILENAME_LEN);

    // Free temporary strings
    furi_string_free(filename_str);
    furi_string_free(file_path_str);

    // Switch to text input view
    view_dispatcher_switch_to_view(app->view_dispatcher, NfcApduRunnerViewTextInput);
}

// Save file scene event callback
bool nfc_apdu_runner_scene_save_file_on_event(void* context, SceneManagerEvent event) {
    NfcApduRunner* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == NfcApduRunnerCustomEventViewExit) {
            // Check if filename already has an extension
            FuriString* user_filename = furi_string_alloc_set(app->file_name_buf);
            bool has_extension = false;
            size_t dot_pos = furi_string_search_rchar(user_filename, '.');
            if(dot_pos != FURI_STRING_FAILURE) {
                has_extension = true;
            }

            // If no extension, add .txt
            if(!has_extension) {
                furi_string_cat_str(user_filename, ".txt");
            }

            // Build complete save path
            FuriString* save_path = furi_string_alloc();
            furi_string_printf(save_path, "%s/%s", APP_DIRECTORY_PATH, furi_string_get_cstr(user_filename));

            // Save response results
            bool success = nfc_apdu_save_responses(
                app->storage,
                furi_string_get_cstr(app->file_path),
                app->responses,
                app->response_count,
                furi_string_get_cstr(save_path));

            furi_string_free(save_path);
            furi_string_free(user_filename);

            if(!success) {
                // Show error message
                dialog_message_show_storage_error(app->dialogs, "Save failed");
            } else {
                // Show success message
                DialogMessage* message = dialog_message_alloc();
                dialog_message_set_header(message, "Save success", 64, 0, AlignCenter, AlignTop);
                dialog_message_set_text(
                    message, "Responses saved", 64, 32, AlignCenter, AlignCenter);
                dialog_message_set_buttons(message, "OK", NULL, NULL);
                dialog_message_show(app->dialogs, message);
                dialog_message_free(message);
            }

            // Return to start scene
            scene_manager_search_and_switch_to_previous_scene(
                app->scene_manager, NfcApduRunnerSceneStart);
            consumed = true;
        }
    } else if(event.type == SceneManagerEventTypeBack) {
        // Return to results scene
        scene_manager_previous_scene(app->scene_manager);
        consumed = true;
    }

    return consumed;
}

// Save file scene exit callback
void nfc_apdu_runner_scene_save_file_on_exit(void* context) {
    NfcApduRunner* app = context;
    text_input_reset(app->text_input);

    // Free response resources
    if(app->responses != NULL) {
        nfc_apdu_responses_free(app->responses, app->response_count);
        app->responses = NULL;
        app->response_count = 0;
    }
}
