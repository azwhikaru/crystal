#include <locale/locale_strings.h>
#include "mf_desfire_render.h"

#include "../iso14443_4a/iso14443_4a_render.h"

#define MF_DESFIRE_RENDER_MAX_RECORD_SIZE (256U)

void nfc_render_mf_desfire_info(
    const MfDesfireData* data,
    NfcProtocolFormatType format_type,
    FuriString* str) {
    nfc_render_iso14443_4a_brief(mf_desfire_get_base_data(data), str);

    const uint32_t bytes_total = 1UL << (data->version.sw_storage >> 1);
    const uint32_t bytes_free = data->free_memory.is_present ? data->free_memory.bytes_free : 0;

    if(data->master_key_settings.is_free_directory_list) {
        const uint32_t app_count = simple_array_get_count(data->applications);
        uint32_t file_count = 0;

        for(uint32_t i = 0; i < app_count; ++i) {
            const MfDesfireApplication* app = simple_array_cget(data->applications, i);
            if(app->key_settings.is_free_directory_list) {
                file_count += simple_array_get_count(app->file_ids);
            }
        }

        furi_string_cat_printf(
            str, L10N(NfcLuApplicationS), app_count, app_count != 1 ? L10N(NfcS) : "");
        furi_string_cat_printf(
            str, L10N(NfcLuFileS), file_count, file_count != 1 ? L10N(NfcS) : "");
    } else {
        furi_string_cat_printf(str, "%s", L10N(NfcAuthRequiredToReadApps));
    }

    furi_string_cat_printf(str, "\n%lu", bytes_total);

    if(data->version.sw_storage & 1) {
        furi_string_push_back(str, '+');
    }
    furi_string_cat_printf(str, L10N(NfcBytesLuBytesFree), bytes_free);

    if(format_type != NfcProtocolFormatTypeFull) return;

    furi_string_cat(str, L10N(NfcISO144434Data));
    nfc_render_iso14443_4a_extra(mf_desfire_get_base_data(data), str);
}

void nfc_render_mf_desfire_data(const MfDesfireData* data, FuriString* str) {
    nfc_render_mf_desfire_version(&data->version, str);
    nfc_render_mf_desfire_free_memory(&data->free_memory, str);
    nfc_render_mf_desfire_key_settings(&data->master_key_settings, str);

    for(uint32_t i = 0; i < simple_array_get_count(data->master_key_versions); ++i) {
        nfc_render_mf_desfire_key_version(simple_array_cget(data->master_key_versions, i), i, str);
    }
}

void nfc_render_mf_desfire_version(const MfDesfireVersion* data, FuriString* str) {
    furi_string_cat_printf(
        str,
        "%02x:%02x:%02x:%02x:%02x:%02x:%02x\n",
        data->uid[0],
        data->uid[1],
        data->uid[2],
        data->uid[3],
        data->uid[4],
        data->uid[5],
        data->uid[6]);
    furi_string_cat_printf(
        str,
        L10N(NfcHw02xType02xSub02xMaj),
        data->hw_vendor,
        data->hw_type,
        data->hw_subtype,
        data->hw_major,
        data->hw_minor,
        data->hw_storage,
        data->hw_proto);
    furi_string_cat_printf(
        str,
        L10N(NfcSw02xType02xSub02xMaj),
        data->sw_vendor,
        data->sw_type,
        data->sw_subtype,
        data->sw_major,
        data->sw_minor,
        data->sw_storage,
        data->sw_proto);
    furi_string_cat_printf(
        str,
        L10N(NfcBatch02x02x02x02x02xWeek),
        data->batch[0],
        data->batch[1],
        data->batch[2],
        data->batch[3],
        data->batch[4],
        data->prod_week,
        data->prod_year);
}

void nfc_render_mf_desfire_free_memory(const MfDesfireFreeMemory* data, FuriString* str) {
    if(data->is_present) {
        furi_string_cat_printf(str, L10N(NfcFreeMemLu), data->bytes_free);
    }
}

void nfc_render_mf_desfire_key_settings(const MfDesfireKeySettings* data, FuriString* str) {
    if(data->is_free_directory_list) {
        furi_string_cat_printf(str, L10N(NfcChangeKeyIDD), data->change_key_id);
        furi_string_cat_printf(str, L10N(NfcConfigChangeableD), data->is_config_changeable);
        furi_string_cat_printf(str, L10N(NfcFreeCreateDeleteD), data->is_free_create_delete);
        furi_string_cat_printf(str, L10N(NfcFreeDirectoryListD), data->is_free_directory_list);
        furi_string_cat_printf(str, L10N(NfcMasterChangeableD), data->is_master_key_changeable);
    } else {
        furi_string_cat_printf(str, "%s", L10N(NfcChangeKeyID));
        furi_string_cat_printf(str, "%s", L10N(NfcConfigChangeable));
        furi_string_cat_printf(str, "%s", L10N(NfcFreeCreateDelete));
        furi_string_cat_printf(str, "%s", L10N(NfcFreeDirectoryList0));
        furi_string_cat_printf(str, "%s", L10N(NfcMasterChangeable));
    }

    if(data->flags) {
        furi_string_cat_printf(str, L10N(NfcFlagsD), data->flags);
    }

    if(data->is_free_directory_list) {
        furi_string_cat_printf(str, L10N(NfcMaxKeysD), data->max_keys);
    } else {
        furi_string_cat_printf(str, "%s", L10N(NfcMaxKeys));
    }
}

void nfc_render_mf_desfire_key_version(
    const MfDesfireKeyVersion* data,
    uint32_t index,
    FuriString* str) {
    furi_string_cat_printf(str, L10N(NfcKeyLuVersionU), index, *data);
}

void nfc_render_mf_desfire_application_id(const MfDesfireApplicationId* data, FuriString* str) {
    const uint8_t* app_id = data->data;
    furi_string_cat_printf(str, L10N(NfcApplication02x02x02x), app_id[2], app_id[1], app_id[0]);
}

void nfc_render_mf_desfire_application(const MfDesfireApplication* data, FuriString* str) {
    nfc_render_mf_desfire_key_settings(&data->key_settings, str);

    if(data->key_settings.is_free_directory_list) {
        for(uint32_t i = 0; i < simple_array_get_count(data->key_versions); ++i) {
            nfc_render_mf_desfire_key_version(simple_array_cget(data->key_versions, i), i, str);
        }
    }
}

void nfc_render_mf_desfire_file_id(const MfDesfireFileId* data, FuriString* str) {
    furi_string_cat_printf(str, L10N(NfcFileD), *data);
}

void nfc_render_mf_desfire_file_settings_data(
    const MfDesfireFileSettings* settings,
    const MfDesfireFileData* data,
    FuriString* str) {
    const char* type;
    switch(settings->type) {
    case MfDesfireFileTypeStandard:
        type = L10N(NfcStandard);
        break;
    case MfDesfireFileTypeBackup:
        type = L10N(NfcBackup);
        break;
    case MfDesfireFileTypeValue:
        type = L10N(NfcValue);
        break;
    case MfDesfireFileTypeLinearRecord:
        type = L10N(NfcLinear);
        break;
    case MfDesfireFileTypeCyclicRecord:
        type = L10N(NfcCyclic);
        break;
    case MfDesfireFileTypeTransactionMac:
        type = L10N(NfcTxnMac);
        break;
    default:
        type = L10N(NfcUnknown);
    }

    const char* comm;
    switch(settings->comm) {
    case MfDesfireFileCommunicationSettingsPlaintext:
        comm = L10N(NfcPlain);
        break;
    case MfDesfireFileCommunicationSettingsAuthenticated:
        comm = L10N(NfcAuth);
        break;
    case MfDesfireFileCommunicationSettingsEnciphered:
        comm = L10N(NfcEnciphered);
        break;
    default:
        comm = L10N(NfcUnknown);
    }

    furi_string_cat_printf(str, "%s %s\n", type, comm);

    for(size_t i = 0; i < settings->access_rights_len; i++) {
        furi_string_cat_printf(
            str,
            L10N(NfcRDWDRwDC),
            settings->access_rights[i] >> 12 & 0xF,
            settings->access_rights[i] >> 8 & 0xF,
            settings->access_rights[i] >> 4 & 0xF,
            settings->access_rights[i] & 0xF);
    }

    uint32_t record_count = 1;
    uint32_t record_size = 0;

    switch(settings->type) {
    case MfDesfireFileTypeStandard:
    case MfDesfireFileTypeBackup:
        record_size = settings->data.size;
        furi_string_cat_printf(str, L10N(NfcSizeLu), record_size);
        break;
    case MfDesfireFileTypeValue:
        record_size = MF_DESFIRE_VALUE_SIZE;
        furi_string_cat_printf(
            str, L10N(NfcLoLuHiLu), settings->value.lo_limit, settings->value.hi_limit);
        furi_string_cat_printf(
            str,
            L10N(NfcLimitLuEnabledD),
            settings->value.limited_credit_value,
            settings->value.limited_credit_enabled);
        break;
    case MfDesfireFileTypeLinearRecord:
    case MfDesfireFileTypeCyclicRecord:
        record_count = settings->record.cur;
        record_size = settings->record.size;
        furi_string_cat_printf(str, L10N(NfcSizeLu), record_size);
        furi_string_cat_printf(str, L10N(NfcNumLuMaxLu), record_count, settings->record.max);
        break;
    case MfDesfireFileTypeTransactionMac:
        record_count = 0;
        furi_string_cat_printf(
            str,
            L10N(NfcKeyOpt02XVer02X),
            settings->transaction_mac.key_option,
            settings->transaction_mac.key_version);
        furi_string_cat_printf(str, L10N(NfcCntLimitLu), settings->transaction_mac.counter_limit);
        break;
    }

    bool is_auth_required = true;
    for(size_t i = 0; i < settings->access_rights_len; i++) {
        uint8_t read_rights = (settings->access_rights[i] >> 12) & 0x0f;
        uint8_t read_write_rights = (settings->access_rights[i] >> 4) & 0x0f;
        if((read_rights == 0x0e) || (read_write_rights == 0x0e)) {
            is_auth_required = false;
            break;
        }
    }
    if(is_auth_required) {
        furi_string_cat_printf(str, "%s", L10N(NfcAuthRequiredToReadFileData));
        return;
    }

    if(simple_array_get_count(data->data) == 0) {
        return;
    }

    // Limit record size
    bool trim_data = record_size > MF_DESFIRE_RENDER_MAX_RECORD_SIZE;
    if(trim_data) {
        record_size = MF_DESFIRE_RENDER_MAX_RECORD_SIZE;
    }

    for(uint32_t rec = 0; rec < record_count; rec++) {
        furi_string_cat_printf(str, L10N(NfcRecordLu), rec);

        for(uint32_t ch = 0; ch < record_size; ch += 4) {
            furi_string_cat_printf(str, "%03lx|", ch);

            for(uint32_t i = 0; i < 4; i++) {
                if(ch + i < record_size) {
                    const uint32_t data_index = rec * record_size + ch + i;
                    const uint8_t data_byte =
                        *(const uint8_t*)simple_array_cget(data->data, data_index);
                    furi_string_cat_printf(str, "%02x ", data_byte);
                } else {
                    furi_string_cat_printf(str, "   ");
                }
            }

            for(uint32_t i = 0; i < 4 && ch + i < record_size; i++) {
                const uint32_t data_index = rec * record_size + ch + i;
                const uint8_t data_byte =
                    *(const uint8_t*)simple_array_cget(data->data, data_index);
                if(isprint(data_byte)) {
                    furi_string_cat_printf(str, "%c", data_byte);
                } else {
                    furi_string_cat_printf(str, ".");
                }
            }

            furi_string_push_back(str, '\n');
        }
        if(trim_data) {
            furi_string_cat_str(str, "...");
        }

        furi_string_push_back(str, '\n');
    }
}
