/**
 * @file    ui_model.c
 * @brief   Implémentation de la logique d'interface. Doc publique : voir ui_model.h
 */
#include "ui/ui_model.h"

#define MS_PER_MINUTE  (60000U)

/** @brief Borne @p value dans [0 ; max]. */
static int32_t Clamp(int32_t value, int32_t max)
{
    if (value < 0)   { return 0; }
    if (value > max) { return max; }
    return value;
}

/** @brief Applique la durée réglée : 0 désactive, sinon (re)lance le timer. */
static void ApplyTimer(UiModel_t *p_model, uint32_t now_ms)
{
    if (p_model->edit_minutes == 0)
    {
        p_model->timer_state = UI_TIMER_OFF;
        p_model->remaining_s = 0U;
        return;
    }

    p_model->timer_state     = UI_TIMER_RUNNING;
    p_model->timer_start_ms  = now_ms;
    p_model->timer_length_ms = (uint32_t)p_model->edit_minutes * MS_PER_MINUTE;
    p_model->remaining_s     = p_model->timer_length_ms / 1000U;
}

void UiModel_Init(UiModel_t *p_model)
{
    *p_model = (UiModel_t){ .screen = UI_SCREEN_HOME, .speed = UI_SPEED_START,
                            .menu_item = UI_MENU_TIMER, .timer_state = UI_TIMER_OFF };
}

void UiModel_OnRotate(UiModel_t *p_model, int32_t detents, uint32_t now_ms)
{
    if (detents == 0)
    {
        return;
    }
    p_model->last_input_ms = now_ms;

    switch (p_model->screen)
    {
        case UI_SCREEN_HOME:
            if (p_model->timer_state == UI_TIMER_EXPIRED)
            {
                p_model->timer_state = UI_TIMER_OFF;   /* Message acquitté */
            }
            p_model->speed = Clamp(p_model->speed + (detents * UI_SPEED_STEP), UI_SPEED_MAX);
            break;

        case UI_SCREEN_MENU:
            p_model->menu_item = (UiMenuItem_t)Clamp((int32_t)p_model->menu_item + detents,
                                                     (int32_t)UI_MENU_COUNT - 1);
            break;

        case UI_SCREEN_TIMER:
            p_model->edit_minutes = Clamp(p_model->edit_minutes + detents, UI_TIMER_MAX_MIN);
            p_model->edit_touched = true;
            break;

        default:
            p_model->screen = UI_SCREEN_HOME;
            break;
    }
}

void UiModel_OnClick(UiModel_t *p_model, uint32_t now_ms)
{
    p_model->last_input_ms = now_ms;

    switch (p_model->screen)
    {
        case UI_SCREEN_HOME:
            p_model->screen    = UI_SCREEN_MENU;
            p_model->menu_item = UI_MENU_TIMER;
            break;

        case UI_SCREEN_MENU:
            if (p_model->menu_item == UI_MENU_TIMER)
            {
                /* Part du temps restant, arrondi à la minute supérieure. */
                p_model->edit_minutes = (p_model->timer_state == UI_TIMER_RUNNING)
                                      ? (int32_t)((p_model->remaining_s + 59U) / 60U) : 0;
                p_model->edit_touched = false;
                p_model->screen       = UI_SCREEN_TIMER;
            }
            else
            {
                p_model->screen = UI_SCREEN_HOME;
            }
            break;

        case UI_SCREEN_TIMER:
            if (p_model->edit_touched)   /* Sans modification, le timer continue. */
            {
                ApplyTimer(p_model, now_ms);
            }
            p_model->screen = UI_SCREEN_HOME;
            break;

        default:
            p_model->screen = UI_SCREEN_HOME;
            break;
    }
}

/** @brief Marche / arrêt par appui long. */
static void TogglePower(UiModel_t *p_model, uint32_t now_ms)
{
    p_model->speed         = (p_model->speed > 0) ? 0 : UI_SPEED_MAX;
    p_model->timer_state   = UI_TIMER_OFF;
    p_model->remaining_s   = 0U;
    p_model->screen        = UI_SCREEN_HOME;
    p_model->last_input_ms = now_ms;
}

void UiModel_OnButton(UiModel_t *p_model, bool pressed, uint32_t now_ms)
{
    if (pressed && !p_model->button_down)
    {
        p_model->press_ms  = now_ms;
        p_model->long_done = false;
    }
    else if (pressed && !p_model->long_done &&
             ((now_ms - p_model->press_ms) >= UI_LONG_PRESS_MS))
    {
        p_model->long_done = true;
        TogglePower(p_model, now_ms);
    }
    else if (!pressed && p_model->button_down && !p_model->long_done)
    {
        UiModel_OnClick(p_model, now_ms);
    }
    p_model->button_down = pressed;
}

void UiModel_Tick(UiModel_t *p_model, uint32_t now_ms)
{
    if (p_model->timer_state == UI_TIMER_RUNNING)
    {
        /* Soustraction non signée : correcte même au rebouclage du compteur. */
        const uint32_t elapsed = now_ms - p_model->timer_start_ms;

        if (elapsed >= p_model->timer_length_ms)
        {
            p_model->timer_state = UI_TIMER_EXPIRED;
            p_model->remaining_s = 0U;
            p_model->speed       = 0;
            p_model->screen      = UI_SCREEN_HOME;
        }
        else
        {
            p_model->remaining_s = (p_model->timer_length_ms - elapsed + 999U) / 1000U;
        }
    }

    if ((p_model->screen != UI_SCREEN_HOME) &&
        ((now_ms - p_model->last_input_ms) >= UI_MENU_TIMEOUT_MS))
    {
        p_model->screen = UI_SCREEN_HOME;
    }
}
