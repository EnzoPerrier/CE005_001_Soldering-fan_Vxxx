/**
 * @file    ui_task.c
 * @brief   Relie les drivers, la logique (ui_model) et l'affichage (ui_view).
 * @author  Enzo Perrier
 */
#include "main.h"
#include <stdbool.h>
#include "cmsis_os.h"
#include "tasks/ui_task.h"
#include "tasks/fan_task.h"
#include "drivers/encoder_driver.h"
#include "drivers/st7789.h"
#include "drivers/adc_monitor.h"
#include "ui/ui_model.h"
#include "ui/ui_view.h"

#define UI_TASK_STACK_WORDS           (512U)     /**< Pile, en mots de 32 bits. */
#define UI_TASK_PERIOD_MS             (20U)      /**< Période de rafraîchissement. */
#define UI_MEASURE_PERIOD_MS          (500U)     /**< Période des mesures de tension. */
#define UI_TASK_FLAG_CLICK            (0x0001U)  /**< Appui bouton. */
#define UI_ENCODER_PULSES_PER_DETENT  (2)        /**< À mesurer sur votre encodeur. */
#define UI_ENCODER_DIRECTION          (1)        /**< +1 normal, -1 inversé. */

static StaticTask_t s_tcb;
static StackType_t  s_stack[UI_TASK_STACK_WORDS];
static osThreadId_t s_handle = NULL;

/** @brief Callback bouton (contexte ISR) : réveille seulement la tâche. */
static void UiTask_OnButton(void)
{
    (void)osThreadFlagsSet(s_handle, UI_TASK_FLAG_CLICK);
}

/** @brief Retourne le nombre de crans tournés depuis le dernier appel. */
static int32_t UiTask_ReadDetents(void)
{
    static int32_t last_pos = 0;
    static int32_t residual = 0;
    int32_t position = 0;

    if (Encoder_GetPosition(&position) != ENCODER_OK)
    {
        Error_Handler();
    }

    residual += (position - last_pos) * UI_ENCODER_DIRECTION;
    last_pos  = position;

    const int32_t detents = residual / UI_ENCODER_PULSES_PER_DETENT;
    residual -= detents * UI_ENCODER_PULSES_PER_DETENT;
    return detents;
}

/** @brief Mesure les tensions et met à jour l'état d'alimentation. */
static void UiTask_MeasurePower(UiModel_t *p_model)
{
    AdcMon_Measurement_t meas;

    if (AdcMon_Read(&meas) == ADCMON_OK)
    {
        Battery_Update(&p_model->power, meas.battery_mv, meas.supply_mv, (uint32_t)p_model->speed);
    }
    else
    {
        p_model->power.valid = false;   /* Une panne ADC n'arrête pas le ventilateur. */
    }
}

/** @brief Corps de la tâche. */
static void UiTask_Run(void *argument)
{
    (void)argument;
    static UiModel_t model;
    int32_t sent_speed = -1;    /* Force le premier envoi */

    if (Encoder_Init() != ENCODER_OK)
    {
        Error_Handler();
    }

    UiModel_Init(&model);

    /* En cas d'échec, AdcMon_Read() échouera et l'écran le signalera. */
    (void)AdcMon_Init();
    uint32_t last_measure_ms = HAL_GetTick() - UI_MEASURE_PERIOD_MS;

    /* Sans écran, le réglage à l'encodeur et le ventilateur restent utilisables. */
    const bool has_display = (ST7789_Init() == ST7789_OK);

    Encoder_RegisterButtonCallback(UiTask_OnButton);

    for (;;)
    {
        /* Attente d'un appui, au plus une période. Bit de poids fort = timeout. */
        const uint32_t flags = osThreadFlagsWait(UI_TASK_FLAG_CLICK, osFlagsWaitAny,
                                                 pdMS_TO_TICKS(UI_TASK_PERIOD_MS));
        const uint32_t now_ms = HAL_GetTick();

        UiModel_Tick(&model, now_ms);
        UiModel_OnRotate(&model, UiTask_ReadDetents(), now_ms);

        if (((flags & osFlagsError) == 0U) && ((flags & UI_TASK_FLAG_CLICK) != 0U))
        {
            UiModel_OnClick(&model, now_ms);
        }

        if (model.speed != sent_speed)
        {
            if (FanTask_SetSpeed((uint8_t)model.speed) != FAN_OK)
            {
                Error_Handler();
            }
            sent_speed = model.speed;
        }

        if ((now_ms - last_measure_ms) >= UI_MEASURE_PERIOD_MS)
        {
            last_measure_ms = now_ms;
            UiTask_MeasurePower(&model);
        }

        if (has_display)
        {
            UiView_Render(&model);
        }
    }
}

UiTask_Status_t UiTask_Create(void)
{
    static const osThreadAttr_t attr = {
        .name       = "uiTask",
        .cb_mem     = &s_tcb,
        .cb_size    = sizeof(s_tcb),
        .stack_mem  = s_stack,
        .stack_size = sizeof(s_stack),
        .priority   = osPriorityNormal
    };

    if (s_handle == NULL)
    {
        s_handle = osThreadNew(UiTask_Run, NULL, &attr);
    }

    return (s_handle != NULL) ? UITASK_OK : UITASK_ERROR;
}
