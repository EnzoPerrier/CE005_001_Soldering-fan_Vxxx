/**
 ******************************************************************************
 * @file    ui_task.c
 * @brief   Tâche d'interface : encodeur -> consigne du ventilateur (0..100 %).
 * @author  Enzo Perrier
 ******************************************************************************
 */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"
#include "tasks/ui_task.h"
#include "tasks/fan_task.h"
#include "drivers/encoder_driver.h"

/* Private constants ---------------------------------------------------------*/
#define UI_TASK_STACK_WORDS         (256U)  /**< Pile, en mots de 32 bits. */
#define UI_TASK_PERIOD_MS           (20U)   /**< Période de lecture de l'encodeur. */

/**
 * Impulsions comptées par cran de l'encodeur.
 * @note  A mesurer : tourner d'UN cran et lire la variation de la position.
 *        Avec TIM2 en mode TI1, un cran standard donne souvent 2.
 */
#define UI_ENCODER_PULSES_PER_DETENT  (2)

/** Sens de rotation : +1 normal, -1 pour inverser (ou permuter les voies A et B). */
#define UI_ENCODER_DIRECTION          (1)

#define UI_SPEED_STEP_PERCENT       (1)     /**< Variation de vitesse par cran, en %. */
#define UI_SPEED_START_PERCENT      (0)     /**< Vitesse imposée au démarrage. */

/* Private variables ---------------------------------------------------------*/
static StaticTask_t s_tcb;                          /* Bloc de contrôle de la tâche */
static StackType_t  s_stack[UI_TASK_STACK_WORDS];   /* Pile statique */
static osThreadId_t s_handle = NULL;

/* Private functions ---------------------------------------------------------*/

/**
 * @brief  Borne une valeur entre 0 et FAN_SPEED_PERCENT_MAX.
 * @param  value  Valeur à borner.
 * @return Valeur bornée.
 */
static int32_t UiTask_ClampSpeed(int32_t value)
{
    if (value < 0)
    {
        return 0;
    }
    if (value > (int32_t)FAN_SPEED_PERCENT_MAX)
    {
        return (int32_t)FAN_SPEED_PERCENT_MAX;
    }
    return value;
}

/**
 * @brief Corps de la tâche : lit l'encodeur et transmet la consigne.
 * @param argument  Non utilisé.
 */
static void UiTask_Run(void *argument)
{
    (void)argument;

    int32_t speed    = UI_SPEED_START_PERCENT;
    int32_t lastPos  = 0;   /* Position à l'init : 0 */
    int32_t residual = 0;   /* Impulsions pas encore converties en crans */

    if (Encoder_Init() != ENCODER_OK)
    {
        Error_Handler();
    }

    if (FanTask_SetSpeed((uint8_t)speed) != FAN_OK)
    {
        Error_Handler();
    }

    for (;;)
    {
        int32_t position = 0;

        if (Encoder_GetPosition(&position) != ENCODER_OK)
        {
            Error_Handler();
        }

        residual += (position - lastPos) * UI_ENCODER_DIRECTION;
        lastPos   = position;

        /* Division entière : le reste (négatif ou positif) est conservé. */
        int32_t detents = residual / UI_ENCODER_PULSES_PER_DETENT;
        residual       -= detents * UI_ENCODER_PULSES_PER_DETENT;

        if (detents != 0)
        {
            int32_t newSpeed = UiTask_ClampSpeed(speed + (detents * UI_SPEED_STEP_PERCENT));

            if (newSpeed != speed)
            {
                speed = newSpeed;
                if (FanTask_SetSpeed((uint8_t)speed) != FAN_OK)
                {
                    Error_Handler();
                }
            }
        }

        osDelay(UI_TASK_PERIOD_MS);
    }
}

/* Exported functions --------------------------------------------------------*/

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
