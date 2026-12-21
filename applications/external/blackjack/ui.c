#include <math.h>
#include <notification/notification_messages.h>

#include "ui.h"
#include <gui/elements.h>
#include <locale/locale_strings.h>

#define LINE_HEIGHT  16

const char MoneyMul[4] = {'K', 'B', 'T', 'S'};

void draw_player_scene(Canvas* const canvas, const GameState* game_state) {
    int max_card = game_state->player_card_count;

    if(max_card > 0) draw_deck((game_state->player_cards), max_card, canvas);

    if(game_state->dealer_card_count > 0) draw_card_back_at(13, 5, canvas);

    max_card = game_state->dealer_card_count;
    if(max_card > 1) {
        draw_card_at(
            2, 2, game_state->dealer_cards[1].pip, game_state->dealer_cards[1].character, canvas);
    }
}

void draw_dealer_scene(Canvas* const canvas, const GameState* game_state) {
    uint8_t max_card = game_state->dealer_card_count;
    draw_deck((game_state->dealer_cards), max_card, canvas);
}

void draw_status(Canvas* canvas, LocaleResource label) {
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 16, 21, 96, 20);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_rframe(canvas, 16, 21, 96, 20, 2);
    canvas_set_font(canvas, FontSecondary);
    FuriString* line = furi_string_alloc_set_str(locale_resource_text(label));
    elements_scrollable_text_line_centered(
        canvas, 64, 36, 88, line, ELEMENTS_TEXT_SCROLL_AUTO, false, true);
    furi_string_free(line);
}

void draw_screen(Canvas* const canvas, const bool* points) {
    for(uint8_t x = 0; x < 128; x++) {
        for(uint8_t y = 0; y < 64; y++) {
            if(points[y * 128 + x]) canvas_draw_dot(canvas, x, y);
        }
    }
}

void draw_score(Canvas* canvas, uint8_t amount) {
    char text[32];
    snprintf(text, sizeof(text), L10N(Hand), (unsigned)amount);
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 32, 1, 61, 13);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_str_aligned(canvas, 33, 2, AlignLeft, AlignTop, text);
}

void draw_money(Canvas* const canvas, uint32_t score) {
    canvas_set_font(canvas, FontSecondary);
    char drawChar[11];
    uint32_t currAmount = score;
    if(currAmount < 1000) {
        snprintf(drawChar, sizeof(drawChar), L10N(Money), (unsigned long)currAmount);
    } else {
        char c = 'K';
        for(uint8_t i = 0; i < 4; i++) {
            currAmount = currAmount / 1000;
            if(currAmount < 1000) {
                c = MoneyMul[i];
                break;
            }
        }

        snprintf(drawChar, sizeof(drawChar), L10N(MoneyShort), (unsigned long)currAmount, c);
    }
    const size_t width = canvas_string_width(canvas, drawChar);
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, 125 - width, 1, width + 2, 13);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_str_aligned(canvas, 126, 2, AlignRight, AlignTop, drawChar);
}

void draw_menu(
    Canvas* const canvas,
    LocaleResource resource,
    const char* value,
    int8_t y,
    bool left_caret,
    bool right_caret,
    bool selected) {
    if(y < 0 || y >= 64) return;

    if(selected) {
        canvas_set_color(canvas, ColorBlack);
        canvas_draw_box(canvas, 0, y, 122, LINE_HEIGHT);
        canvas_set_color(canvas, ColorWhite);
    }

    FuriString* text = furi_string_alloc_set_str(locale_resource_text(resource));
    elements_scrollable_text_line(
        canvas, 4, y + 13, 73, text, selected ? ELEMENTS_TEXT_SCROLL_AUTO : 0, false);
    furi_string_free(text);
    if(left_caret) {
        canvas_draw_line(canvas, 84, y + 5, 81, y + 8);
        canvas_draw_line(canvas, 81, y + 8, 84, y + 11);
    }
    canvas_draw_str_aligned(canvas, 100, y + 3, AlignCenter, AlignTop, value);
    if(right_caret) {
        canvas_draw_line(canvas, 116, y + 5, 119, y + 8);
        canvas_draw_line(canvas, 119, y + 8, 116, y + 11);
    }

    canvas_set_color(canvas, ColorBlack);
}

void settings_page(Canvas* const canvas, const GameState* gameState) {
    char drawChar[10];
    int startY = 0;
    if(LINE_HEIGHT * (gameState->selectedMenu + 1) >= 64) {
        startY -= (LINE_HEIGHT * (gameState->selectedMenu + 1)) - 64;
    }

    canvas_set_font(canvas, FontSecondary);

    snprintf(drawChar, sizeof(drawChar), "%li", gameState->settings.starting_money);
    draw_menu(
        canvas,
        L10N_REF(StartMoney),
        drawChar,
        0 * LINE_HEIGHT + startY,
        gameState->settings.starting_money > gameState->settings.round_price,
        gameState->settings.starting_money < 400,
        gameState->selectedMenu == 0);
    snprintf(drawChar, sizeof(drawChar), "%li", gameState->settings.round_price);
    draw_menu(
        canvas,
        L10N_REF(RoundPrice),
        drawChar,
        1 * LINE_HEIGHT + startY,
        gameState->settings.round_price > 10,
        gameState->settings.round_price < gameState->settings.starting_money,
        gameState->selectedMenu == 1);

    snprintf(drawChar, sizeof(drawChar), "%li", gameState->settings.animation_duration);
    draw_menu(
        canvas,
        L10N_REF(Animation),
        drawChar,
        2 * LINE_HEIGHT + startY,
        gameState->settings.animation_duration > 0,
        gameState->settings.animation_duration < 2000,
        gameState->selectedMenu == 2);
    snprintf(drawChar, sizeof(drawChar), "%li", gameState->settings.message_duration);
    draw_menu(
        canvas,
        L10N_REF(MessageTime),
        drawChar,
        3 * LINE_HEIGHT + startY,
        gameState->settings.message_duration > 0,
        gameState->settings.message_duration < 2000,
        gameState->selectedMenu == 3);
}
