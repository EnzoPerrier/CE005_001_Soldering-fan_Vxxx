/**
 ******************************************************************************
 * @file    encoder_driver.c
 * @brief   Implémentation du driver encodeur. Doc publique : voir encoder_driver.h
 * @author  Enzo Perrier
 ******************************************************************************
 */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "drivers/encoder_driver.h"

#include <stdbool.h>

/* Extern variables ----------------------------------------------------------*/
extern TIM_HandleTypeDef htim2;     /* Généré par CubeMX : TIM2 en mode encodeur (32 bits) */

/* Private constants ---------------------------------------------------------*/

/** Durée minimale entre deux appuis acceptés (anti-rebond logiciel), en ms. */
#define ENCODER_BUTTON_DEBOUNCE_MS  (50U)

/* Private variables ---------------------------------------------------------*/
static bool     s_initialized = false;
static uint32_t s_lastRaw     = 0U;     /* Dernière valeur brute du compteur */
static int32_t  s_position    = 0U;     /* Position cumulée depuis l'init */

static volatile Encoder_ButtonCallback_t s_buttonCallback = NULL;
static volatile uint32_t s_lastPressMs  = 0U;
static volatile bool     s_hasLastPress = false;

/* Exported functions --------------------------------------------------------*/

Encoder_Status_t Encoder_Init(void)
{
    if (s_initialized)
    {
        return ENCODER_OK;
    }

    if (HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL) != HAL_OK)
    {
        return ENCODER_ERROR;
    }

    s_lastRaw     = __HAL_TIM_GET_COUNTER(&htim2);
    s_position    = 0;
    s_initialized = true;

    return ENCODER_OK;
}

Encoder_Status_t Encoder_GetPosition(int32_t *p_position)
{
    if (p_position == NULL)
    {
        return ENCODER_INVALID_PARAM;
    }

    if (!s_initialized)
    {
        return ENCODER_NOT_INITIALIZED;
    }

    /* Compteur 32 bits : la différence non signée, relue en signé, donne le
     * déplacement correct même si le compteur déborde (0 <-> 0xFFFFFFFF). */
    uint32_t raw   = __HAL_TIM_GET_COUNTER(&htim2);
    int32_t  delta = (int32_t)(raw - s_lastRaw);

    s_lastRaw   = raw;
    s_position += delta;

    *p_position = s_position;

    return ENCODER_OK;
}

bool Encoder_IsButtonPressed(void)
{
    return (HAL_GPIO_ReadPin(ENCOD_SW_GPIO_Port, ENCOD_SW_Pin) == GPIO_PIN_RESET);
}

void Encoder_RegisterButtonCallback(Encoder_ButtonCallback_t callback)
{
    s_buttonCallback = callback;
}

void Encoder_OnButtonIrq(void)
{
    uint32_t now_ms = HAL_GetTick();

    if (s_hasLastPress && ((now_ms - s_lastPressMs) < ENCODER_BUTTON_DEBOUNCE_MS))
    {
        return;     /* Rebond : ignoré */
    }

    s_lastPressMs  = now_ms;
    s_hasLastPress = true;

    Encoder_ButtonCallback_t callback = s_buttonCallback;
    if (callback != NULL)
    {
        callback();
    }
}
