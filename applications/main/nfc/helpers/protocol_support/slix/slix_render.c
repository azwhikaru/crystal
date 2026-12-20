#include <locale/locale_strings.h>
#include "slix_render.h"

void nfc_render_slix_info(const SlixData* data, NfcProtocolFormatType format_type, FuriString* str) {
    nfc_render_iso15693_3_brief(slix_get_base_data(data), str);

    if(format_type != NfcProtocolFormatTypeFull) return;
    const SlixType slix_type = slix_get_type(data);

    furi_string_cat(str, L10N(NfcPasswords));

    static const LocaleResource slix_password_names[] = {
        L10N_REF(CommonRead),
        L10N_REF(CommonWrite),
        L10N_REF(NfcPrivacy_cf0148),
        L10N_REF(NfcDestroy),
        L10N_REF(NfcEASAFI),
    };

    for(uint32_t i = 0; i < SlixPasswordTypeCount; ++i) {
        if(slix_type_supports_password(slix_type, i)) {
            furi_string_cat_printf(
                str,
                "%s :  %08lX\n",
                locale_resource_text(slix_password_names[i]),
                data->passwords[i]);
        }
    }

    furi_string_cat(str, L10N(NfcLockBits));

    if(slix_type_has_features(slix_type, SLIX_TYPE_FEATURE_EAS)) {
        furi_string_cat_printf(
            str, L10N(NfcEASSLocked), data->system_info.lock_bits.eas ? "" : L10N(NfcNot_557f25));
    }

    if(slix_type_has_features(slix_type, SLIX_TYPE_FEATURE_PROTECTION)) {
        furi_string_cat_printf(
            str, L10N(NfcPPLSLocked), data->system_info.lock_bits.ppl ? "" : L10N(NfcNot_557f25));

        const SlixProtection protection = data->system_info.protection;

        furi_string_cat(str, L10N(NfcPageProtection));
        furi_string_cat_printf(str, L10N(NfcPointerH02X), protection.pointer);

        const char* rh = (protection.condition & SLIX_PP_CONDITION_RH) ? "" : L10N(NfcUn);
        const char* rl = (protection.condition & SLIX_PP_CONDITION_RL) ? "" : L10N(NfcUn);

        const char* wh = (protection.condition & SLIX_PP_CONDITION_WH) ? "" : L10N(NfcUn);
        const char* wl = (protection.condition & SLIX_PP_CONDITION_WL) ? "" : L10N(NfcUn);

        furi_string_cat_printf(str, L10N(NfcRHSprotecLSprotec), rh, rl);
        furi_string_cat_printf(str, L10N(NfcWHSprotecLSprotec), wh, wl);
    }

    if(slix_type_has_features(slix_type, SLIX_TYPE_FEATURE_PRIVACY)) {
        furi_string_cat(str, L10N(NfcPrivacy));
        furi_string_cat(
            str,
            data->privacy ? L10N(NfcPrivacyModeEnabled) : L10N(NfcPrivacyModeDisabled_de3ff0));
    }

    if(slix_type_has_features(slix_type, SLIX_TYPE_FEATURE_SIGNATURE)) {
        furi_string_cat(str, L10N(NfcSignature));
        for(uint32_t i = 0; i < 4; ++i) {
            furi_string_cat_printf(str, "%02X ", data->signature[i]);
        }

        furi_string_cat(str, "[ ... ]");

        for(uint32_t i = 0; i < 3; ++i) {
            furi_string_cat_printf(str, " %02X", data->signature[sizeof(SlixSignature) - i - 1]);
        }
    }

    furi_string_cat(str, L10N(NfcISO156933Data));
    nfc_render_iso15693_3_extra(slix_get_base_data(data), str);
}
