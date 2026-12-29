/**
 * @file    ui_view.c
 * @brief   Dessin des écrans. Doc publique : voir ui_view.h
 */
#include "ui/ui_view.h"
#include "ui/font5x7.h"
#include "drivers/st7789.h"

#include <string.h>

#define CELL_W   (FONT5X7_WIDTH + 1U)   /**< Largeur avec l'espacement. */

/**
 * @brief   Dessine un texte centré horizontalement.
 * @details Le fond est peint aussi : un texte de même longueur remplace
 *          l'ancien sans effacement préalable (pas de clignotement).
 */
static void DrawCentered(uint16_t y, const char *text, uint16_t scale, uint16_t color)
{
    const uint16_t width = (uint16_t)(strlen(text) * CELL_W * scale);
    uint16_t x = (uint16_t)((ST7789_WIDTH - width) / 2U);

    for (; *text != '\0'; text++)
    {
        const uint8_t *rows = Font5x7_GetRows(*text);

        for (uint16_t row = 0U; row < FONT5X7_HEIGHT; row++)
        {
            for (uint16_t col = 0U; col < CELL_W; col++)
            {
                const uint8_t on = (col < FONT5X7_WIDTH) &&
                                   ((rows[row] & (0x10U >> col)) != 0U);
                /* Une erreur d'affichage ne doit pas arrêter le ventilateur. */
                (void)ST7789_FillRect((uint16_t)(x + col * scale), (uint16_t)(y + row * scale),
                                      scale, scale, on ? color : ST7789_BLACK);
            }
        }
        x = (uint16_t)(x + CELL_W * scale);
    }
}

/** @brief Écrit 2 chiffres (00 à 99). */
static void Put2Digits(char *p_out, uint32_t value)
{
    p_out[0] = (char)('0' + (value / 10U) % 10U);
    p_out[1] = (char)('0' + value % 10U);
}

/** @brief Pourcentage sur 4 caractères, cadré à droite : "  5%", "100%". */
static void DrawSpeed(int32_t speed)
{
    char text[] = "  0%";

    text[2] = (char)('0' + speed % 10);
    if (speed >= 10)  { text[1] = (char)('0' + (speed / 10) % 10); }
    if (speed >= 100) { text[0] = (char)('0' + speed / 100); }

    DrawCentered(30U, text, 8U, ST7789_CYAN);
}

/** @brief Ligne d'état du timer (13 caractères). */
static void DrawTimerStatus(const UiModel_t *p_model)
{
    char running[] = " TIMER 00:00 ";
    const char *text = " SANS TIMER  ";

    if (p_model->timer_state == UI_TIMER_RUNNING)
    {
        Put2Digits(&running[7], p_model->remaining_s / 60U);
        Put2Digits(&running[10], p_model->remaining_s % 60U);
        text = running;
    }
    else if (p_model->timer_state == UI_TIMER_EXPIRED)
    {
        text = "TIMER TERMINE";
    }

    DrawCentered(96U, text, 3U, ST7789_ORANGE);
}

/** @brief Écrit une tension "x.xx" (4 caractères). */
static void PutVolts(char *p_out, uint32_t mv)
{
    p_out[0] = (char)('0' + (mv / 1000U) % 10U);
    p_out[2] = (char)('0' + (mv / 100U) % 10U);
    p_out[3] = (char)('0' + (mv / 10U) % 10U);
}

/** @brief Tensions et charge estimée (bas de l'écran d'accueil). */
static void DrawPower(const Battery_State_t *p_power)
{
    char volts[] = "BAT -.--V  ALIM -.--V";
    char charge[] = "CHARGE ENV. ---%";
    const char *status = charge;
    uint16_t color = ST7789_WHITE;

    if (!p_power->valid)
    {
        status = "MESURE INDISPO. ";
    }
    else
    {
        PutVolts(&volts[4], p_power->battery_mv);
        PutVolts(&volts[16], p_power->supply_mv);

        if (p_power->external)
        {
            status = "SUR ALIM EXTERNE";
        }
        else
        {
            const uint32_t pct = p_power->percent;
            charge[12] = (pct >= 100U) ? '1' : ' ';
            charge[13] = (pct >= 10U) ? (char)('0' + (pct / 10U) % 10U) : ' ';
            charge[14] = (char)('0' + pct % 10U);
            if (pct <= BATTERY_LOW_PERCENT) { color = ST7789_RED; }
        }
    }

    DrawCentered(128U, volts, 2U, ST7789_GREY);
    DrawCentered(150U, status, 2U, color);
}

/** @brief Les deux entrées du menu. */
static void DrawMenuItems(UiMenuItem_t selected)
{
    const bool timer = (selected == UI_MENU_TIMER);

    DrawCentered(70U,  timer ? "> TIMER " : "  TIMER ", 4U, timer ? ST7789_WHITE : ST7789_GREY);
    DrawCentered(120U, timer ? "  RETOUR" : "> RETOUR", 4U, timer ? ST7789_GREY : ST7789_WHITE);
}

/** @brief Durée en cours de réglage. */
static void DrawEditValue(int32_t minutes)
{
    char text[] = "00 MIN";

    if (minutes == 0)
    {
        DrawCentered(60U, " OFF  ", 6U, ST7789_CYAN);
        return;
    }
    Put2Digits(text, (uint32_t)minutes);
    DrawCentered(60U, text, 6U, ST7789_CYAN);
}

void UiView_Render(const UiModel_t *p_model)
{
    static UiModel_t shown;          /* Ce qui est actuellement à l'écran */
    static bool      first = true;

    const bool full = first || (shown.screen != p_model->screen);

    if (full)
    {
        (void)ST7789_FillRect(0U, 0U, ST7789_WIDTH, ST7789_HEIGHT, ST7789_BLACK);
    }

    switch (p_model->screen)
    {
        case UI_SCREEN_HOME:
            if (full) { DrawCentered(6U, "VENTILATEUR", 2U, ST7789_WHITE); }
            if (full || (shown.speed != p_model->speed)) { DrawSpeed(p_model->speed); }
            if (full || (shown.timer_state != p_model->timer_state) ||
                (shown.remaining_s != p_model->remaining_s)) { DrawTimerStatus(p_model); }
            if (full || (shown.power.valid != p_model->power.valid) ||
                (shown.power.external != p_model->power.external) ||
                (shown.power.percent != p_model->power.percent) ||
                ((shown.power.battery_mv / 10U) != (p_model->power.battery_mv / 10U)) ||
                ((shown.power.supply_mv / 10U) != (p_model->power.supply_mv / 10U)))
            {
                DrawPower(&p_model->power);
            }
            break;

        case UI_SCREEN_MENU:
            if (full) { DrawCentered(15U, "MENU", 4U, ST7789_WHITE); }
            if (full || (shown.menu_item != p_model->menu_item)) { DrawMenuItems(p_model->menu_item); }
            break;

        case UI_SCREEN_TIMER:
            if (full)
            {
                DrawCentered(15U, "REGLER TIMER", 3U, ST7789_WHITE);
                DrawCentered(140U, "APPUI: VALIDER", 2U, ST7789_GREY);
            }
            if (full || (shown.edit_minutes != p_model->edit_minutes))
            {
                DrawEditValue(p_model->edit_minutes);
            }
            break;

        default:
            break;
    }

    shown = *p_model;
    first = false;
}
