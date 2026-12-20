#include <locale/locale_strings.h>
#include "felica_render.h"

void nfc_render_felica_blocks_count(
    const FelicaData* data,
    FuriString* str,
    bool render_auth_notification) {
    if(data->workflow_type == FelicaLite) {
        furi_string_cat_printf(str, L10N(NfcBlocksU), data->blocks_total);
        furi_string_cat_printf(str, L10N(NfcBlocksReadUU), data->blocks_read, data->blocks_total);
        if(render_auth_notification && data->blocks_read != data->blocks_total) {
            furi_string_cat_printf(str, "%s", L10N(NfcAuthProtectedBlocks));
        }
    }
}

void nfc_render_felica_idm(
    const FelicaData* data,
    NfcProtocolFormatType format_type,
    FuriString* str) {
    furi_string_cat(
        str,
        format_type == NfcProtocolFormatTypeFull ? L10N(NfcIdmMultiline) : L10N(NfcIdmInline));

    for(size_t i = 0; i < FELICA_IDM_SIZE; i++) {
        furi_string_cat_printf(
            str,
            (format_type == NfcProtocolFormatTypeFull) ? "%02X " : " %02X",
            data->idm.data[i]);
    }
}

void nfc_render_felica_info(
    const FelicaData* data,
    NfcProtocolFormatType format_type,
    FuriString* str) {
    if(format_type == NfcProtocolFormatTypeFull) {
        furi_string_cat_printf(str, "%s", L10N(NfcTechJISX63194ISO18092));
    }

    FuriString* ic_type_str = furi_string_alloc();
    felica_get_ic_name(data, ic_type_str);
    furi_string_cat_printf(str, L10N(NfcICTypeS), furi_string_get_cstr(ic_type_str));
    furi_string_free(ic_type_str);

    nfc_render_felica_idm(data, format_type, str);

    if(format_type == NfcProtocolFormatTypeFull) {
        furi_string_cat_printf(str, "%s", L10N(NfcPMm));
        for(size_t i = 0; i < FELICA_PMM_SIZE; ++i) {
            furi_string_cat_printf(str, "%02X ", data->pmm.data[i]);
        }
    }

    furi_string_cat_printf(str, "\n");
    furi_string_cat_printf(str, L10N(NfcSystemsFoundLu), simple_array_get_count(data->systems));

    nfc_render_felica_blocks_count(data, str, true);
}

static void nfc_render_felica_block_name(
    const char* name,
    FuriString* str,
    uint8_t prefix_separator_cnt,
    uint8_t suffix_separator_cnt) {
    for(uint8_t i = 0; i < prefix_separator_cnt; i++) {
        furi_string_cat_printf(str, ":");
    }
    furi_string_cat_printf(str, "[ %s ]", name);
    for(uint8_t i = 0; i < suffix_separator_cnt; i++) {
        furi_string_cat_printf(str, ":");
    }
}

static void nfc_render_felica_block_data(const FelicaBlock* block, FuriString* str) {
    furi_string_cat_printf(str, L10N(NfcSF102XSF202X), block->SF1, block->SF2);
    for(size_t i = 0; i < FELICA_DATA_BLOCK_SIZE; i += 2) {
        furi_string_cat_printf(str, "%02X%02X ", block->data[i], block->data[i + 1]);
    }
    furi_string_cat_printf(str, "\n");
}

static void nfc_render_felica_block_data_simple(const FelicaBlock* block, FuriString* str) {
    for(size_t i = 0; i < FELICA_DATA_BLOCK_SIZE; i += 2) {
        furi_string_cat_printf(str, "%02X%02X ", block->data[i], block->data[i + 1]);
    }
}

static void nfc_render_felica_block(
    const FelicaBlock* block,
    FuriString* str,
    const char* name,
    uint8_t prefix_separator_cnt,
    uint8_t suffix_separator_cnt) {
    nfc_render_felica_block_name(name, str, prefix_separator_cnt, suffix_separator_cnt);
    nfc_render_felica_block_data(block, str);
}

void nfc_more_info_render_felica_lite_dump(const FelicaData* data, FuriString* str) {
    FuriString* name = furi_string_alloc();

    furi_string_cat_printf(str, "%s", L10N(NfcBlocksRead));

    furi_string_cat_printf(str, L10N(NfcBlocksU), data->blocks_total);

    for(size_t i = 0; i < 14; i++) {
        furi_string_printf(name, L10N(NfcSPADD), i);
        uint8_t suf_cnt = 18;
        if(i == 1) {
            suf_cnt = 19;
        } else if((i == 10) || (i == 12) || (i == 13)) {
            suf_cnt = 16;
        }
        nfc_render_felica_block(
            &data->data.fs.spad[i], str, furi_string_get_cstr(name), 20, suf_cnt);
    }
    furi_string_free(name);
    nfc_render_felica_block(&data->data.fs.reg, str, L10N(NfcREG), 23, 23);
    nfc_render_felica_block(&data->data.fs.rc, str, L10N(NfcRC), 25, 25);
    nfc_render_felica_block(&data->data.fs.mac, str, L10N(NfcMAC), 23, 23);
    nfc_render_felica_block(&data->data.fs.id, str, L10N(NfcID), 25, 25);
    nfc_render_felica_block(&data->data.fs.d_id, str, L10N(NfcDID), 22, 24);
    nfc_render_felica_block(&data->data.fs.ser_c, str, L10N(NfcSERC), 20, 21);
    nfc_render_felica_block(&data->data.fs.sys_c, str, L10N(NfcSYSC), 20, 21);
    nfc_render_felica_block(&data->data.fs.ckv, str, L10N(NfcCKV), 23, 23);
    nfc_render_felica_block(&data->data.fs.ck, str, L10N(NfcCK), 25, 25);
    nfc_render_felica_block(&data->data.fs.mc, str, L10N(NfcMC), 25, 24);
    nfc_render_felica_block(&data->data.fs.wcnt, str, L10N(NfcWCNT), 22, 20);
    nfc_render_felica_block(&data->data.fs.mac_a, str, L10N(NfcMACA), 20, 20);
    nfc_render_felica_block(&data->data.fs.state, str, L10N(NfcSTATE), 20, 21);
    nfc_render_felica_block(&data->data.fs.crc_check, str, L10N(NfcCRCCHCK), 15, 17);
}

void nfc_more_info_render_felica_dir(const FelicaSystem* system, FuriString* str) {
    const size_t area_count = simple_array_get_count(system->areas);
    const size_t service_count = simple_array_get_count(system->services);

    furi_string_cat_printf(str, "%s", L10N(NfcDirectoryTree));

    if(area_count == 0 || service_count == 0) {
        furi_string_cat_printf(str, "%s", L10N(NfcNoServicesOrAreasFound));
    } else {
        furi_string_cat_printf(
            str, L10N(NfcZuAreasFoundZuServicesFound), area_count, service_count);
        furi_string_cat_printf(str, "%s", L10N(NfcAreReadableServicesAreLockedServices));
    }
    felica_write_directory_tree(system, str);
}

void nfc_more_info_render_felica_blocks(
    const FelicaData* data,
    const FelicaSystem* system,
    FuriString* str,
    const uint16_t service_code_key) {
    furi_string_cat_printf(str, "\n");
    if(data->workflow_type == FelicaLite) {
        furi_string_cat_printf(str, L10N(NfcBlocksU), data->blocks_total);
        FuriString* name = furi_string_alloc();

        for(size_t i = 0; i < 14; i++) {
            furi_string_printf(name, L10N(NfcSPADD), i);
            uint8_t suf_cnt = 18;
            if(i == 1) {
                suf_cnt = 19;
            } else if((i == 10) || (i == 12) || (i == 13)) {
                suf_cnt = 16;
            }
            nfc_render_felica_block(
                &data->data.fs.spad[i], str, furi_string_get_cstr(name), 20, suf_cnt);
        }
        furi_string_free(name);
        nfc_render_felica_block(&data->data.fs.reg, str, L10N(NfcREG), 23, 23);
        nfc_render_felica_block(&data->data.fs.rc, str, L10N(NfcRC), 25, 25);
        nfc_render_felica_block(&data->data.fs.mac, str, L10N(NfcMAC), 23, 23);
        nfc_render_felica_block(&data->data.fs.id, str, L10N(NfcID), 25, 25);
        nfc_render_felica_block(&data->data.fs.d_id, str, L10N(NfcDID), 22, 24);
        nfc_render_felica_block(&data->data.fs.ser_c, str, L10N(NfcSERC), 20, 21);
        nfc_render_felica_block(&data->data.fs.sys_c, str, L10N(NfcSYSC), 20, 21);
        nfc_render_felica_block(&data->data.fs.ckv, str, L10N(NfcCKV), 23, 23);
        nfc_render_felica_block(&data->data.fs.ck, str, L10N(NfcCK), 25, 25);
        nfc_render_felica_block(&data->data.fs.mc, str, L10N(NfcMC), 25, 24);
        nfc_render_felica_block(&data->data.fs.wcnt, str, L10N(NfcWCNT), 22, 20);
        nfc_render_felica_block(&data->data.fs.mac_a, str, L10N(NfcMACA), 20, 20);
        nfc_render_felica_block(&data->data.fs.state, str, L10N(NfcSTATE), 20, 21);
        nfc_render_felica_block(&data->data.fs.crc_check, str, L10N(NfcCRCCHCK), 15, 17);

    } else if(data->workflow_type == FelicaStandard) {
        uint32_t public_blocks_count = simple_array_get_count(system->public_blocks);
        for(size_t i = 0; i < public_blocks_count; i++) {
            FelicaPublicBlock* public_block = simple_array_get(system->public_blocks, i);
            if(public_block->service_code != service_code_key) {
                continue; // Skip blocks not matching the requested service code
            }
            furi_string_cat_printf(str, L10N(NfcBlock0x02X), public_block->block_idx);
            nfc_render_felica_block_data_simple(&public_block->block, str);
            furi_string_cat_printf(str, "\n");
        }
    }
}
