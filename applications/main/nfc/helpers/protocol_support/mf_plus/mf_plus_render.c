#include <locale/locale_strings.h>
#include "mf_plus_render.h"

#include "../iso14443_4a/iso14443_4a_render.h"

void nfc_render_mf_plus_info(
    const MfPlusData* data,
    NfcProtocolFormatType format_type,
    FuriString* str) {
    nfc_render_iso14443_4a_brief(mf_plus_get_base_data(data), str);

    if(format_type != NfcProtocolFormatTypeFull) return;

    furi_string_cat(str, L10N(NfcISO144434Data));
    nfc_render_iso14443_4a_extra(mf_plus_get_base_data(data), str);
}

void nfc_render_mf_plus_data(const MfPlusData* data, FuriString* str) {
    MfPlusVersion empty_version = {0};
    if(memcmp(&data->version, &empty_version, sizeof(MfPlusVersion)) == 0) {
        const char* device_name = mf_plus_get_device_name(data, NfcDeviceNameTypeFull);
        if(data->type == MfPlusTypeUnknown || data->size == MfPlusSizeUnknown ||
           data->security_level == MfPlusSecurityLevelUnknown) {
            furi_string_cat_printf(str, L10N(NfcThisS), device_name);
            furi_string_replace(str, " Unknown", "");
        } else {
            furi_string_cat(str, device_name);
        }
        furi_string_replace(str, "Mifare", "MIFARE");
        furi_string_cat(str, L10N(NfcDoesNotSupportTheGetVersionCommand));
    } else {
        nfc_render_mf_plus_version(&data->version, str);
    }
}

void nfc_render_mf_plus_version(const MfPlusVersion* data, FuriString* str) {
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
        L10N(NfcBatch02x02x02x02x02xWeek_625083),
        data->batch[0],
        data->batch[1],
        data->batch[2],
        data->batch[3],
        data->batch[4],
        data->prod_week,
        data->prod_year);
}
