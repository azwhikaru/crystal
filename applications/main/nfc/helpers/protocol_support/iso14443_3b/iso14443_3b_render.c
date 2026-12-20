#include <locale/locale_strings.h>
#include "iso14443_3b_render.h"

void nfc_render_iso14443_3b_info(
    const Iso14443_3bData* data,
    NfcProtocolFormatType format_type,
    FuriString* str) {
    if(format_type == NfcProtocolFormatTypeFull) {
        const char iso_type = iso14443_3b_supports_iso14443_4(data) ? '4' : '3';
        furi_string_cat_printf(str, L10N(NfcTechISO14443CNFCB), iso_type);
    }

    furi_string_cat_printf(str, "%s", L10N(NfcUID));

    size_t uid_size;
    const uint8_t* uid = iso14443_3b_get_uid(data, &uid_size);

    for(size_t i = 0; i < uid_size; i++) {
        furi_string_cat_printf(str, " %02X", uid[i]);
    }

    if(format_type != NfcProtocolFormatTypeFull) return;

    furi_string_cat_printf(str, "%s", L10N(NfcProtocolInfo));

    if(iso14443_3b_supports_bit_rate(data, Iso14443_3bBitRateBoth106Kbit)) {
        furi_string_cat(str, L10N(NfcBitRatePICCPCD106KBitS));
    } else {
        furi_string_cat(str, L10N(NfcBitRatePICCPCD));
        if(iso14443_3b_supports_bit_rate(data, Iso14443_3bBitRatePiccToPcd212Kbit)) {
            furi_string_cat(str, L10N(Nfc212KBitSSupported));
        }
        if(iso14443_3b_supports_bit_rate(data, Iso14443_3bBitRatePiccToPcd424Kbit)) {
            furi_string_cat(str, L10N(Nfc424KBitSSupported));
        }
        if(iso14443_3b_supports_bit_rate(data, Iso14443_3bBitRatePiccToPcd848Kbit)) {
            furi_string_cat(str, L10N(Nfc848KBitSSupported));
        }

        furi_string_cat(str, L10N(NfcBitRatePICCPCD_141db7));
        if(iso14443_3b_supports_bit_rate(data, Iso14443_3bBitRatePcdToPicc212Kbit)) {
            furi_string_cat(str, L10N(Nfc212KBitSSupported));
        }
        if(iso14443_3b_supports_bit_rate(data, Iso14443_3bBitRatePcdToPicc424Kbit)) {
            furi_string_cat(str, L10N(Nfc424KBitSSupported));
        }
        if(iso14443_3b_supports_bit_rate(data, Iso14443_3bBitRatePcdToPicc848Kbit)) {
            furi_string_cat(str, L10N(Nfc848KBitSSupported));
        }
    }

    furi_string_cat(str, L10N(NfcMaxFrameSize));

    const uint16_t max_frame_size = iso14443_3b_get_frame_size_max(data);
    if(max_frame_size != 0) {
        furi_string_cat_printf(str, L10N(NfcUBytes), max_frame_size);
    } else {
        furi_string_cat(str, L10N(NfcRFU));
    }

    const double fwt = iso14443_3b_get_fwt_fc_max(data) / 13.56e6;
    furi_string_cat_printf(str, L10N(NfcMaxWaitingTime42gS), fwt);

    const char* nad_support_str =
        iso14443_3b_supports_frame_option(data, Iso14443_3bFrameOptionNad) ? "" : L10N(NfcNot);
    furi_string_cat_printf(str, L10N(NfcNADSsupported), nad_support_str);

    const char* cid_support_str =
        iso14443_3b_supports_frame_option(data, Iso14443_3bFrameOptionCid) ? "" : L10N(NfcNot);
    furi_string_cat_printf(str, L10N(NfcCIDSsupported), cid_support_str);

    furi_string_cat_printf(str, "%s", L10N(NfcApplicationDataRaw));

    size_t app_data_size;
    const uint8_t* app_data = iso14443_3b_get_application_data(data, &app_data_size);
    for(size_t i = 0; i < app_data_size; ++i) {
        furi_string_cat_printf(str, " %02X", app_data[i]);
    }
}
