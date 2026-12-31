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
 * @brief   Dessine un texte à la position donnée, fond compris (pas de clignotement).
 */
static void DrawText(uint16_t x, uint16_t y, const char *text, uint16_t scale, uint16_t color)
{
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

/** @brief Texte centré horizontalement. */
static void DrawCentered(uint16_t y, const char *text, uint16_t scale, uint16_t color)
{
    const uint16_t width = (uint16_t)(strlen(text) * CELL_W * scale);
    DrawText((uint16_t)((ST7789_WIDTH - width) / 2U), y, text, scale, color);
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

    if (speed == 0)
    {
        DrawCentered(30U, " OFF", 8U, ST7789_GREY);
        return;
    }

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

    DrawCentered(122U, text, 2U, ST7789_ORANGE);
}

/** @brief Écrit une tension "x.xx" (4 caractères). */
static void PutVolts(char *p_out, uint32_t mv)
{
    p_out[0] = (char)('0' + (mv / 1000U) % 10U);
    p_out[2] = (char)('0' + (mv / 100U) % 10U);
    p_out[3] = (char)('0' + (mv / 10U) % 10U);
}

/** @brief Vitesse mesurée par le tachymètre. */
static void DrawRpm(const UiModel_t *p_model)
{
    char text[] = "---- RPM";

    if (p_model->rpm_valid || (p_model->speed == 0))
    {
        uint32_t value = p_model->rpm_valid ? p_model->rpm : 0U;
        if (value > 9999U) { value = 9999U; }

        for (int32_t i = 3; i >= 0; i--)
        {
            text[i] = ((value > 0U) || (i == 3)) ? (char)('0' + value % 10U) : ' ';
            value /= 10U;
        }
    }
    DrawCentered(92U, text, 3U, ST7789_WHITE);
}

/** @brief Les deux tensions. */
static void DrawVolts(const Battery_State_t *p_power)
{
    char volts[] = "BAT -.--V  ALIM -.--V";

    if (p_power->valid)
    {
        PutVolts(&volts[4], p_power->battery_mv);
        PutVolts(&volts[16], p_power->supply_mv);
    }
    DrawCentered(148U, volts, 2U, ST7789_GREY);
}

/** @brief Éclair indiquant l'alimentation externe. */
static void DrawBolt(uint16_t x, uint16_t y)
{
    static const uint8_t rows[][2] = {   /* décalage, longueur */
        {6U, 4U}, {5U, 4U}, {4U, 4U}, {3U, 4U}, {2U, 8U}, {5U, 4U}, {4U, 3U}, {3U, 3U}, {2U, 2U}
    };

    for (uint16_t i = 0U; i < (sizeof(rows) / sizeof(rows[0])); i++)
    {
        (void)ST7789_FillRect((uint16_t)(x + rows[i][0]), (uint16_t)(y + 2U * i),
                              rows[i][1], 2U, ST7789_ORANGE);
    }
}

/**
 * @brief   Icône de batterie en haut à droite.
 * @details Sur batterie : niveau et pourcentage. En charge : éclair et animation.
 */
static void DrawBattery(const UiModel_t *p_model)
{
    const Battery_State_t *p = &p_model->power;
    uint32_t level = 0U;
    char text[] = "    ";

    (void)ST7789_FillRect(212U, 5U, 50U, 20U, ST7789_BLACK);

    /* Contour et borne */
    (void)ST7789_FillRect(266U, 5U, 42U, 2U, ST7789_WHITE);
    (void)ST7789_FillRect(266U, 21U, 42U, 2U, ST7789_WHITE);
    (void)ST7789_FillRect(266U, 7U, 2U, 14U, ST7789_WHITE);
    (void)ST7789_FillRect(306U, 7U, 2U, 14U, ST7789_WHITE);
    (void)ST7789_FillRect(308U, 10U, 4U, 8U, ST7789_WHITE);

    if (!p->valid)
    {
        DrawText(214U, 7U, "  --", 2U, ST7789_GREY);
    }
    else if (p->external)
    {
        level = p->full ? 100U : (25U * (1U + (p_model->anim_step % 4U)));
        DrawBolt(246U, 5U);
    }
    else
    {
        level = p->percent;
        text[0] = (level >= 100U) ? '1' : ' ';
        text[1] = (level >= 10U) ? (char)('0' + (level / 10U) % 10U) : ' ';
        text[2] = (char)('0' + level % 10U);
        text[3] = '%';
        DrawText(214U, 7U, text, 2U, ST7789_WHITE);
    }

    const uint16_t fill = (uint16_t)((34U * level) / 100U);
    const uint16_t color = (!p->external && (level <= BATTERY_LOW_PERCENT)) ? ST7789_RED
                                                                           : ST7789_GREEN;
    if (fill > 0U)  { (void)ST7789_FillRect(270U, 9U, fill, 10U, color); }
    if (fill < 34U) { (void)ST7789_FillRect((uint16_t)(270U + fill), 9U,
                                            (uint16_t)(34U - fill), 10U, ST7789_BLACK); }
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
        {
            const Battery_State_t *now = &p_model->power;
            const Battery_State_t *old = &shown.power;
            const bool animating = now->valid && now->external && !now->full;

            if (full || (shown.speed != p_model->speed)) { DrawSpeed(p_model->speed); }
            if (full || (shown.speed != p_model->speed) || (shown.rpm != p_model->rpm) ||
                (shown.rpm_valid != p_model->rpm_valid)) { DrawRpm(p_model); }
            if (full || (shown.timer_state != p_model->timer_state) ||
                (shown.remaining_s != p_model->remaining_s)) { DrawTimerStatus(p_model); }
            if (full || (old->valid != now->valid) ||
                ((old->battery_mv / 10U) != (now->battery_mv / 10U)) ||
                ((old->supply_mv / 10U) != (now->supply_mv / 10U))) { DrawVolts(now); }
            if (full || (old->valid != now->valid) || (old->external != now->external) ||
                (old->full != now->full) || (old->percent != now->percent) ||
                (animating && (shown.anim_step != p_model->anim_step))) { DrawBattery(p_model); }
            break;
        }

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
