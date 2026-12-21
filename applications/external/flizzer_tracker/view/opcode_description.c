#include "opcode_description.h"
#include <furi.h>
#include <stdint.h>
#include <locale/locale_strings.h>

static const OpcodeDescription opcode_desc[] = {
    {TE_PROGRAM_LOOP_BEGIN, 0x7f00, L10N_REF(CommandProgramLoopBegin), "L.BEG."},
    {TE_PROGRAM_LOOP_END, 0x7f00, L10N_REF(CommandProgramLoopEnd), "L.END"},

    {TE_PROGRAM_NOP, 0x7fff, L10N_REF(CommandProgramNop), ""},
    {TE_PROGRAM_END, 0x7fff, L10N_REF(CommandProgramEnd), "PR.END"},
    {TE_PROGRAM_JUMP, 0x7f00, L10N_REF(CommandProgramJump), "GOTO"},

    //====================================================

    {TE_EFFECT_ARPEGGIO, 0x7f00, L10N_REF(CommandEffectArpeggio), ""},
    {TE_EFFECT_PORTAMENTO_UP, 0x7f00, L10N_REF(CommandEffectPortamentoUp), "PORTUP"},
    {TE_EFFECT_PORTAMENTO_DOWN, 0x7f00, L10N_REF(CommandEffectPortamentoDown), "PORTDN"},
    {TE_EFFECT_SLIDE, 0x7f00, L10N_REF(CommandEffectSlide), "SLIDE"},
    {TE_EFFECT_VIBRATO, 0x7f00, L10N_REF(CommandEffectVibrato), "VIB"},
    {TE_EFFECT_PWM, 0x7f00, L10N_REF(CommandEffectPwm), "PWM"},

    {TE_EFFECT_SET_PW, 0x7f00, L10N_REF(CommandEffectSetPw), "SET PW"},
    {TE_EFFECT_PW_DOWN, 0x7f00, L10N_REF(CommandEffectPwDown), "PWDOWN"},
    {TE_EFFECT_PW_UP, 0x7f00, L10N_REF(CommandEffectPwUp), "PW UP"},
    {TE_EFFECT_SET_CUTOFF, 0x7f00, L10N_REF(CommandEffectSetCutoff), "F.CUT"},

    {TE_EFFECT_VOLUME_FADE, 0x7f00, L10N_REF(CommandEffectVolumeFade), "V.FADE"},
    {TE_EFFECT_SET_WAVEFORM, 0x7f00, L10N_REF(CommandEffectSetWaveform), "S.WAVE"},
    {TE_EFFECT_SET_VOLUME, 0x7f00, L10N_REF(CommandEffectSetVolume), "VOLUME"},
    {TE_EFFECT_SKIP_PATTERN, 0x7f00, L10N_REF(CommandEffectSkipPattern), "P.SKIP"},

    {TE_EFFECT_EXT_TOGGLE_FILTER, 0x7ff0, L10N_REF(CommandEffectExtToggleFilter), "T.FILT"},
    {TE_EFFECT_EXT_PORTA_UP, 0x7ff0, L10N_REF(CommandEffectExtPortaUp), "PUP F."},
    {TE_EFFECT_EXT_PORTA_DN, 0x7ff0, L10N_REF(CommandEffectExtPortaDn), "PDN F."},
    {TE_EFFECT_EXT_FILTER_MODE, 0x7ff0, L10N_REF(CommandEffectExtFilterMode), "F.MODE"},
    {TE_EFFECT_EXT_PATTERN_LOOP, 0x7ff0, L10N_REF(CommandEffectExtPatternLoop), "PAT.L."},
    {TE_EFFECT_EXT_RETRIGGER, 0x7ff0, L10N_REF(CommandEffectExtRetrigger), "RETRIG"},
    {TE_EFFECT_EXT_FINE_VOLUME_DOWN, 0x7ff0, L10N_REF(CommandEffectExtFineVolumeDown), "VDN F."},
    {TE_EFFECT_EXT_FINE_VOLUME_UP, 0x7ff0, L10N_REF(CommandEffectExtFineVolumeUp), "VUP F."},
    {TE_EFFECT_EXT_NOTE_CUT, 0x7ff0, L10N_REF(CommandEffectExtNoteCut), "N.CUT"},
    {TE_EFFECT_EXT_NOTE_DELAY, 0x7ff0, L10N_REF(CommandEffectExtNoteDelay), "N.DEL."},
    {TE_EFFECT_EXT_PHASE_RESET, 0x7ff0, L10N_REF(CommandEffectExtPhaseReset), "PH.RES."},

    {TE_EFFECT_SET_SPEED_PROG_PERIOD, 0x7f00, L10N_REF(CommandEffectSetSpeedProgPeriod), "P.PER."},
    {TE_EFFECT_CUTOFF_UP, 0x7f00, L10N_REF(CommandEffectCutoffUp), "CUT.UP"},
    {TE_EFFECT_CUTOFF_DOWN, 0x7f00, L10N_REF(CommandEffectCutoffDown), "CUT.DN"},
    {TE_EFFECT_SET_RESONANCE, 0x7f00, L10N_REF(CommandEffectSetResonance), "F.RES."},
    {TE_EFFECT_RESONANCE_UP, 0x7f00, L10N_REF(CommandEffectResonanceUp), "F.R.UP"},
    {TE_EFFECT_RESONANCE_DOWN, 0x7f00, L10N_REF(CommandEffectResonanceDown), "F.R.DN"},
    {TE_EFFECT_SET_ATTACK, 0x7f00, L10N_REF(CommandEffectSetAttack), "ADSR A"},
    {TE_EFFECT_SET_DECAY, 0x7f00, L10N_REF(CommandEffectSetDecay), "ADSR D"},
    {TE_EFFECT_SET_SUSTAIN, 0x7f00, L10N_REF(CommandEffectSetSustain), "ADSR S"},
    {TE_EFFECT_SET_RELEASE, 0x7f00, L10N_REF(CommandEffectSetRelease), "ADSR R"},
    {TE_EFFECT_PROGRAM_RESTART, 0x7f00, L10N_REF(CommandEffectProgramRestart), "P.RES."},
    {TE_EFFECT_SET_RATE, 0x7f00, L10N_REF(CommandEffectSetRate), "E.RATE"},
    {TE_EFFECT_SET_RING_MOD_SRC, 0x7f00, L10N_REF(CommandEffectSetRingModSrc), "R.SRC"},
    {TE_EFFECT_SET_HARD_SYNC_SRC, 0x7f00, L10N_REF(CommandEffectSetHardSyncSrc), "S.SRC"},
    {TE_EFFECT_PORTA_UP_SEMITONE, 0x7f00, L10N_REF(CommandEffectPortaUpSemitone), "PU.SEM"},
    {TE_EFFECT_PORTA_DOWN_SEMITONE, 0x7f00, L10N_REF(CommandEffectPortaDownSemitone), "PD.SEM"},
    {TE_EFFECT_PITCH, 0x7f00, L10N_REF(CommandEffectPitch), "DETUNE"},
    {TE_EFFECT_LEGATO, 0x7f00, L10N_REF(CommandEffectLegato), "LEGATO"},
    {TE_EFFECT_ARPEGGIO_ABS, 0x7f00, L10N_REF(CommandEffectArpeggioAbs), ""},
    {TE_EFFECT_TRIGGER_RELEASE, 0x7f00, L10N_REF(CommandEffectTriggerRelease), "TR.REL"},
};

const char* get_opcode_description(uint16_t opcode, bool short_description) {
    for(size_t i = 0; i < COUNT_OF(opcode_desc); i++) {
        if(opcode_desc[i].opcode == (opcode & opcode_desc[i].mask)) {
            return short_description ? opcode_desc[i].shortname : locale_resource_text(opcode_desc[i].name);
        }
    }

    return NULL;
}
