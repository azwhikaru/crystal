#include "instrument_editor.h"
#include "pattern_editor.h"

#include "../macros.h"
#include "opcode_description.h"

#include <flizzer_tracker_icons.h>
#include <locale/locale_strings.h>

void draw_inst_flag(
    FlizzerTrackerApp* tracker,
    Canvas* canvas,
    uint8_t focus,
    uint8_t param,
    const char* text,
    uint8_t x,
    uint8_t y,
    uint16_t flags,
    uint16_t mask) {
    if(y < 6 || y >= 50) return;
    canvas_draw_icon(canvas, x, y - 5, ((flags & mask) ? &I_checkbox_checked : &I_checkbox_empty));
    canvas_draw_str(canvas, x + 6, y, text);

    if(tracker->focus == focus && tracker->selected_param == param && tracker->editing) {
        if(text[0] && text[strlen(text) - 1] == ':') {
            canvas_draw_box(canvas, x + 5, y - 6, strlen(text) * 4 - 1, 7);
        }

        else {
            canvas_draw_box(canvas, x + 5, y - 6, strlen(text) * 4 + 1, 7);
        }
    }

    if(tracker->focus == focus && tracker->selected_param == param && !(tracker->editing)) {
        if(text[0] && text[strlen(text) - 1] == ':') {
            canvas_draw_frame(canvas, x + 5, y - 6, strlen(text) * 4 - 1, 7);
        }

        else {
            canvas_draw_frame(canvas, x + 5, y - 6, strlen(text) * 4 + 1, 7);
        }
    }
}

void draw_inst_text_one_digit(
    FlizzerTrackerApp* tracker,
    Canvas* canvas,
    uint8_t focus,
    uint8_t param,
    const char* text,
    uint8_t x,
    uint8_t y,
    uint8_t value) // text MUST end with semicolon
{
    if(y < 6 || y >= 50) return;
    canvas_draw_str(canvas, x, y, text);
    char buffer[4];
    snprintf(buffer, sizeof(buffer), "%01X", (value & 0xF));
    canvas_draw_str(canvas, x + strlen(text) * 4 - 2, y, buffer);

    if(tracker->focus == focus && tracker->selected_param == param && tracker->editing) {
        canvas_draw_box(canvas, x + strlen(text) * 4 - 3, y - 6, 5, 7);
    }

    if(tracker->focus == focus && tracker->selected_param == param && !(tracker->editing)) {
        canvas_draw_frame(canvas, x + strlen(text) * 4 - 3, y - 6, 5, 7);
    }
}

void draw_inst_text_two_digits(
    FlizzerTrackerApp* tracker,
    Canvas* canvas,
    uint8_t focus,
    uint8_t param,
    const char* text,
    uint8_t x,
    uint8_t y,
    uint8_t value) // text MUST end with semicolon
{
    if(y < 6 || y >= 50) return;
    canvas_draw_str(canvas, x, y, text);
    char buffer[4];
    snprintf(buffer, sizeof(buffer), "%02X", value);
    canvas_draw_str(canvas, x + strlen(text) * 4 - 2, y, buffer);

    if(tracker->focus == focus && tracker->selected_param == param && tracker->editing) {
        canvas_draw_box(
            canvas, x + strlen(text) * 4 + 4 * tracker->current_digit - 3, y - 6, 5, 7);
    }

    if(tracker->focus == focus && tracker->selected_param == param && !(tracker->editing)) {
        canvas_draw_frame(
            canvas, x + strlen(text) * 4 + 4 * tracker->current_digit - 3, y - 6, 5, 7);
    }
}

static const LocaleResource filter_types[] = {
    L10N_REF(GridFilterOff),
    L10N_REF(GridFilterLow),
    L10N_REF(GridFilterHigh),
    L10N_REF(GridFilterBand),
    L10N_REF(GridFilterLowHigh),
    L10N_REF(GridFilterHighBand),
    L10N_REF(GridFilterLowBand),
    L10N_REF(GridFilterAll),
};

static const LocaleResource instrument_editor_params_description[] = {
    L10N_REF(CurrentInstrument),
    L10N_REF(InstrumentName),
    L10N_REF(BaseNote),
    L10N_REF(FineTuning),
    L10N_REF(SlideSpeed),
    L10N_REF(KeydownPulse),
    L10N_REF(PulseWidth),
    L10N_REF(KeydownFilter),
    L10N_REF(NoiseWave),
    L10N_REF(PulseWave),
    L10N_REF(TriangleWave),
    L10N_REF(SawWave),
    L10N_REF(MetalNoise),
    L10N_REF(SineWave),
    L10N_REF(EnvelopeAttack),
    L10N_REF(EnvelopeDecay),
    L10N_REF(EnvelopeSustain),
    L10N_REF(EnvelopeRelease),
    L10N_REF(EnvelopeVolume),
    L10N_REF(EnableFilter),
    L10N_REF(FilterCutoff),
    L10N_REF(FilterResonance),
    L10N_REF(FilterType),
    L10N_REF(EnableRing),
    L10N_REF(RingSource),
    L10N_REF(EnableSync),
    L10N_REF(SyncSource),
    L10N_REF(SlideRetrigger),
    L10N_REF(KeydownSync),
    L10N_REF(EnableVibrato),
    L10N_REF(VibratoSpeed),
    L10N_REF(VibratoDepth),
    L10N_REF(VibratoDelay),
    L10N_REF(EnablePwm),
    L10N_REF(PwmSpeed),
    L10N_REF(PwmDepth),
    L10N_REF(PwmDelay),
    L10N_REF(KeepProgram),
    L10N_REF(ProgramPeriod),
};

void draw_instrument_view(Canvas* canvas, FlizzerTrackerApp* tracker) {
    SoundEngineChannel* se_channel = &tracker->sound_engine.channel[0];
    if(!(se_channel->flags & SE_ENABLE_GATE) && tracker->tracker_engine.song == NULL) {
        stop();
        tracker->tracker_engine.playing = false;
        tracker_engine_set_song(&tracker->tracker_engine, &tracker->song);
    }

    char buffer[30];
    Instrument* inst = tracker->song.instrument[tracker->current_instrument];
    uint8_t shift = tracker->inst_editor_shift;

    if(shift == 0) {
        snprintf(buffer, sizeof(buffer), locale_resource_default(L10N_REF(GridInstrument)), to_char(tracker->current_instrument));
        draw_generic_n_digit_field(
            tracker, canvas, EDIT_INSTRUMENT, INST_CURRENTINSTRUMENT, buffer, 0, 5 - shift, 1);
        snprintf(
            buffer,
            sizeof(buffer),
            "%s",
            tracker->song.instrument[tracker->current_instrument]->name);
        draw_generic_n_digit_field(
            tracker, canvas, EDIT_INSTRUMENT, INST_INSTRUMENTNAME, buffer, 4 * 7 - 1, 5 - shift, 1);
    }

    if(shift <= 5) {
        snprintf(buffer, sizeof(buffer), locale_resource_default(L10N_REF(GridNote)), notename(inst->base_note));
        canvas_draw_str(canvas, 0, 11 - shift, buffer);

        if(tracker->editing && tracker->focus == EDIT_INSTRUMENT &&
           tracker->selected_param == INST_CURRENT_NOTE) {
            if(tracker->current_digit) {
                canvas_draw_box(canvas, 19 + 2 * 4, 5 - shift, 5, 7);
            }

            else {
                canvas_draw_box(canvas, 19, 5 - shift, 5 + 4, 7);
            }
        }

        if(!(tracker->editing) && tracker->focus == EDIT_INSTRUMENT &&
           tracker->selected_param == INST_CURRENT_NOTE) {
            if(tracker->current_digit) {
                canvas_draw_frame(canvas, 19 + 2 * 4, 5 - shift, 5, 7);
            }

            else {
                canvas_draw_frame(canvas, 19, 5 - shift, 5 + 4, 7);
            }
        }

        snprintf(buffer, sizeof(buffer), locale_resource_default(L10N_REF(GridFine)), inst->finetune);
        canvas_draw_str(canvas, 37, 11 - shift, buffer);

        if(tracker->editing && tracker->focus == EDIT_INSTRUMENT &&
           tracker->selected_param == INST_FINETUNE) {
            if(tracker->current_digit) {
                canvas_draw_box(canvas, 60 + 4, 5 - shift, 5, 7);
            }

            else {
                canvas_draw_box(canvas, 60, 5 - shift, 5, 7);
            }
        }

        if(!(tracker->editing) && tracker->focus == EDIT_INSTRUMENT &&
           tracker->selected_param == INST_FINETUNE) {
            if(tracker->current_digit) {
                canvas_draw_frame(canvas, 60 + 4, 5 - shift, 5, 7);
            }

            else {
                canvas_draw_frame(canvas, 60, 5 - shift, 5, 7);
            }
        }
    }

    draw_inst_text_two_digits(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_SLIDESPEED,
        locale_resource_default(L10N_REF(GridSlide)),
        0,
        17 - shift,
        inst->slide_speed);

    draw_inst_flag(
        tracker, canvas, EDIT_INSTRUMENT, INST_SETPW, locale_resource_default(L10N_REF(GridPulseWidth)), 36, 17 - shift, inst->flags, TE_SET_PW);
    draw_inst_text_two_digits(
        tracker, canvas, EDIT_INSTRUMENT, INST_PW, "", 54, 17 - shift, inst->pw);
    draw_inst_flag(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_SETCUTOFF,
        locale_resource_default(L10N_REF(GridCutoffFlag)),
        61,
        17 - shift,
        inst->flags,
        TE_SET_CUTOFF);

    draw_inst_flag(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_WAVE_NOISE,
        locale_resource_default(L10N_REF(GridNoise)),
        0,
        23 - shift,
        inst->waveform,
        SE_WAVEFORM_NOISE);
    draw_inst_flag(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_WAVE_PULSE,
        locale_resource_default(L10N_REF(GridPulse)),
        10,
        23 - shift,
        inst->waveform,
        SE_WAVEFORM_PULSE);
    draw_inst_flag(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_WAVE_TRIANGLE,
        locale_resource_default(L10N_REF(GridTriangle)),
        20,
        23 - shift,
        inst->waveform,
        SE_WAVEFORM_TRIANGLE);
    draw_inst_flag(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_WAVE_SAWTOOTH,
        locale_resource_default(L10N_REF(GridSaw)),
        30,
        23 - shift,
        inst->waveform,
        SE_WAVEFORM_SAW);
    draw_inst_flag(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_WAVE_NOISE_METAL,
        locale_resource_default(L10N_REF(GridMetal)),
        40,
        23 - shift,
        inst->waveform,
        SE_WAVEFORM_NOISE_METAL);
    draw_inst_flag(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_WAVE_SINE,
        locale_resource_default(L10N_REF(GridSine)),
        50,
        23 - shift,
        inst->waveform,
        SE_WAVEFORM_SINE);

    draw_inst_text_two_digits(
        tracker, canvas, EDIT_INSTRUMENT, INST_ATTACK, locale_resource_default(L10N_REF(GridAttack)), 0, 29 - shift, inst->adsr.a);
    draw_inst_text_two_digits(
        tracker, canvas, EDIT_INSTRUMENT, INST_DECAY, locale_resource_default(L10N_REF(GridDecay)), 16, 29 - shift, inst->adsr.d);
    draw_inst_text_two_digits(
        tracker, canvas, EDIT_INSTRUMENT, INST_SUSTAIN, locale_resource_default(L10N_REF(GridSustain)), 32, 29 - shift, inst->adsr.s);
    draw_inst_text_two_digits(
        tracker, canvas, EDIT_INSTRUMENT, INST_RELEASE, locale_resource_default(L10N_REF(GridRelease)), 48, 29 - shift, inst->adsr.r);
    draw_inst_text_two_digits(
        tracker, canvas, EDIT_INSTRUMENT, INST_VOLUME, locale_resource_default(L10N_REF(GridAmplitude)), 64, 29 - shift, inst->adsr.volume);

    draw_inst_flag(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_ENABLEFILTER,
        locale_resource_default(L10N_REF(GridFilterFlag)),
        0,
        35 - shift,
        inst->sound_engine_flags,
        SE_ENABLE_FILTER);
    draw_inst_text_two_digits(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_FILTERCUTOFF,
        locale_resource_default(L10N_REF(GridCutoff)),
        20,
        35 - shift,
        inst->filter_cutoff);
    draw_inst_text_two_digits(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_FILTERRESONANCE,
        locale_resource_default(L10N_REF(GridResonance)),
        44,
        35 - shift,
        inst->filter_resonance);

    const char* filter = locale_resource_default(filter_types[inst->filter_type & 7u]);
    snprintf(buffer, sizeof(buffer), locale_resource_default(L10N_REF(GridFilterType)), filter);
    canvas_draw_str(canvas, 0, 41 - shift, buffer);

    if(tracker->editing && tracker->focus == EDIT_INSTRUMENT &&
       tracker->selected_param == INST_FILTERTYPE) {
        canvas_draw_box(
            canvas, 19, 35 - shift, strlen(filter) * 4 + 1, 7);
    }

    if(!(tracker->editing) && tracker->focus == EDIT_INSTRUMENT &&
       tracker->selected_param == INST_FILTERTYPE) {
        canvas_draw_frame(
            canvas, 19, 35 - shift, strlen(filter) * 4 + 1, 7);
    }

    draw_inst_flag(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_ENABLERINGMOD,
        locale_resource_default(L10N_REF(GridRelease)),
        38,
        41 - shift,
        inst->sound_engine_flags,
        SE_ENABLE_RING_MOD);
    draw_inst_text_one_digit(
        tracker, canvas, EDIT_INSTRUMENT, INST_RINGMODSRC, "", 52, 41 - shift, inst->ring_mod);
    draw_inst_flag(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_ENABLEHARDSYNC,
        locale_resource_default(L10N_REF(GridSync)),
        56,
        41 - shift,
        inst->sound_engine_flags,
        SE_ENABLE_HARD_SYNC);
    draw_inst_text_one_digit(
        tracker, canvas, EDIT_INSTRUMENT, INST_HARDSYNCSRC, "", 70, 41 - shift, inst->hard_sync);

    draw_inst_flag(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_RETRIGGERONSLIDE,
        locale_resource_default(L10N_REF(GridRetrigger)),
        0,
        47 - shift,
        inst->flags,
        TE_RETRIGGER_ON_SLIDE);
    draw_inst_flag(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_ENABLEKEYSYNC,
        locale_resource_default(L10N_REF(GridKeySync)),
        44,
        47 - shift,
        inst->sound_engine_flags,
        SE_ENABLE_KEYDOWN_SYNC);

    draw_inst_flag(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_ENABLEVIBRATO,
        locale_resource_default(L10N_REF(GridVibrato)),
        0,
        53 - shift,
        inst->flags,
        TE_ENABLE_VIBRATO);
    draw_inst_text_two_digits(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_VIBRATOSPEED,
        locale_resource_default(L10N_REF(GridSustain)),
        20,
        53 - shift,
        inst->vibrato_speed);
    draw_inst_text_two_digits(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_VIBRATODEPTH,
        locale_resource_default(L10N_REF(GridDepth)),
        36,
        53 - shift,
        inst->vibrato_depth);
    draw_inst_text_two_digits(
        tracker,
        canvas,
        EDIT_INSTRUMENT,
        INST_VIBRATODELAY,
        locale_resource_default(L10N_REF(GridDelay)),
        52,
        53 - shift,
        inst->vibrato_delay);

    if(shift >= 6) {
        draw_inst_flag(
            tracker,
            canvas,
            EDIT_INSTRUMENT,
            INST_ENABLEPWM,
            locale_resource_default(L10N_REF(GridPwm)),
            0,
            59 - shift,
            inst->flags,
            TE_ENABLE_PWM);
        draw_inst_text_two_digits(
            tracker, canvas, EDIT_INSTRUMENT, INST_PWMSPEED, locale_resource_default(L10N_REF(GridSustain)), 20, 59 - shift, inst->pwm_speed);
        draw_inst_text_two_digits(
            tracker, canvas, EDIT_INSTRUMENT, INST_PWMDEPTH, locale_resource_default(L10N_REF(GridDepth)), 36, 59 - shift, inst->pwm_depth);
        draw_inst_text_two_digits(
            tracker,
            canvas,
            EDIT_INSTRUMENT,
            INST_PWMDELAY,
            locale_resource_default(L10N_REF(GridDelay)),
            52,
            59 - shift,
            inst->pwm_delay);
    }

    if(shift >= 12) {
        draw_inst_flag(
            tracker,
            canvas,
            EDIT_INSTRUMENT,
            INST_PROGRESTART,
            locale_resource_default(L10N_REF(GridKeepProgram)),
            0,
            65 - shift,
            inst->flags,
            TE_PROG_NO_RESTART);
    }


    canvas_draw_line(canvas, 79, 0, 79, 49);
    canvas_draw_line(canvas, 80, 49, 127, 49);
}

char command_get_char(uint16_t command) {
    if((command >> 8) < 36) {
        return to_char_array[(command >> 8)];
    }

    if(command == TE_PROGRAM_END) {
        return ':';
    }

    if((command & 0xff00) == TE_PROGRAM_JUMP) {
        return '^';
    }

    if((command & 0xff00) == TE_PROGRAM_LOOP_END) {
        return '>';
    }

    if((command & 0xff00) == TE_PROGRAM_LOOP_BEGIN) {
        return '<';
    }

    return '?';
}

void draw_program_step(Canvas* canvas, uint8_t y, FlizzerTrackerApp* tracker, uint8_t index) {
    char buffer[15];

    Instrument* inst = tracker->song.instrument[tracker->current_instrument];
    uint16_t opcode = inst->program[index];

    if(opcode != TE_PROGRAM_NOP) {
        if((opcode & 0x7f00) == TE_EFFECT_ARPEGGIO) {
            if((opcode & 0xff) != 0xf0 && (opcode & 0xff) != 0xf1) {
                snprintf(
                    buffer,
                    sizeof(buffer),
                    "%01X %c%02X %s",
                    index,
                    command_get_char(opcode & 0x7fff),
                    (opcode & 0xff),
                    notename(my_min(
                        12 * 7 + 11,
                        (opcode & 0xff) +
                            tracker->song.instrument[tracker->current_instrument]->base_note)));
            }

            else {
                snprintf(
                    buffer,
                    sizeof(buffer),
                    "%01X %c%02X %s",
                    index,
                    command_get_char(opcode & 0x7fff),
                    (opcode & 0xff),
                    notename((opcode & 0xff)));
            }
        }

        else if((opcode & 0x7f00) == TE_EFFECT_ARPEGGIO_ABS) {
            snprintf(
                buffer,
                sizeof(buffer),
                "%01X %c%02X F.%s",
                index,
                command_get_char(opcode & 0x7fff),
                (opcode & 0xff),
                notename(opcode & 0xff));
        }

        else {
            snprintf(
                buffer,
                sizeof(buffer),
                "%01X %c%02X %s",
                index,
                command_get_char(opcode & 0x7fff),
                (opcode & 0xff),
                get_opcode_description(opcode, true) ? get_opcode_description(opcode, true) : "");
        }

        if(opcode & 0x8000) {
            if(index == 0) {
                canvas_draw_line(canvas, 84 + 4 * 4 + 2, y, 84 + 4 * 4 + 2, y - 3);
                canvas_draw_dot(canvas, 84 + 4 * 4 + 1, y - 4);
            }

            if(index > 0 && !(inst->program[index - 1] & 0x8000)) {
                canvas_draw_line(canvas, 84 + 4 * 4 + 2, y, 84 + 4 * 4 + 2, y - 3);
                canvas_draw_dot(canvas, 84 + 4 * 4 + 1, y - 4);
            }

            if(index > 0 && (inst->program[index - 1] & 0x8000)) {
                canvas_draw_line(canvas, 84 + 4 * 4 + 2, y, 84 + 4 * 4 + 2, y - 5);
            }
        }

        else {
            if(index > 0 && (inst->program[index - 1] & 0x8000)) {
                canvas_draw_line(canvas, 84 + 4 * 4 + 2, y - 3, 84 + 4 * 4 + 2, y - 5);
                canvas_draw_dot(canvas, 84 + 4 * 4 + 1, y - 2);
            }
        }
    }

    else {
        snprintf(buffer, sizeof(buffer), "%01X ---", index);
    }

    canvas_draw_str(canvas, 81, y, buffer);
}

void draw_instrument_program_view(Canvas* canvas, FlizzerTrackerApp* tracker) {
    Instrument* inst = tracker->song.instrument[tracker->current_instrument];

    for(uint8_t i = tracker->program_position;
        i < my_min(INST_PROG_LEN, tracker->program_position + 8);
        i++) {
        draw_program_step(canvas, 6 + 6 * i - tracker->program_position * 6, tracker, i);

        if(i == tracker->current_program_step && tracker->focus == EDIT_PROGRAM) {
            if(tracker->editing) {
                canvas_draw_box(
                    canvas,
                    80 + 8 + tracker->current_digit * 4,
                    6 * i - tracker->program_position * 6,
                    5,
                    7);
            }

            else {
                canvas_draw_box(canvas, 80, 6 * i - tracker->program_position * 6, 5, 7);
            }
        }
    }

    // draw arrow pointing at current program step

    for(uint8_t i = 0; i < SONG_MAX_CHANNELS; i++) {
        if(tracker->tracker_engine.channel[i].instrument == inst &&
           (tracker->tracker_engine.channel[i].channel_flags & TEC_PROGRAM_RUNNING) &&
           (tracker->tracker_engine.sound_engine->channel[i].flags & SE_ENABLE_GATE)) {
            if(tracker->tracker_engine.channel[i].program_tick >= tracker->program_position &&
               tracker->tracker_engine.channel[i].program_tick < tracker->program_position + 8) {
                const int32_t y = 6 * (tracker->tracker_engine.channel[i].program_tick -
                                       tracker->program_position);
                canvas_draw_line(canvas, 85, y + 1, 87, y + 3);
                canvas_draw_line(canvas, 87, y + 3, 85, y + 5);
                break;
            }
        }
    }


}
const char* instrument_caption(FlizzerTrackerApp* tracker) {
    if(tracker->focus == EDIT_INSTRUMENT) {
        return locale_resource_text(instrument_editor_params_description[tracker->selected_param]);
    }
    const Instrument* instrument = tracker->song.instrument[tracker->current_instrument];
    const uint16_t opcode = instrument->program[tracker->current_program_step] & 0x7fff;
    const char* label = get_opcode_description(opcode, false);
    return label ? label : L10N(UnknownCommand);
}
