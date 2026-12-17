/**
 * @file    fan_task.c
 * @brief   Tâche RTOS de gestion du ventilateur.
 */
#include <stddef.h>
#include "tasks/fan_task.h"
#include "main.h"
#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "task.h"

#define FAN_TASK_STACK_WORDS    256U                    /**< Pile, en mots de 32 bits.   */
#define FAN_TASK_PERIOD_MS      200U                    /**< Période de surveillance.    */
#define FAN_TASK_FLAG_SETPOINT  0x0001U                 /**< Réveil : nouvelle consigne. */
#define FAN_TASK_DEFAULT_SPEED  FAN_SPEED_PERCENT_MAX   /**< Consigne de démarrage.      */

static StaticTask_t s_tcb;                          /**< Bloc de contrôle. */
static StackType_t  s_stack[FAN_TASK_STACK_WORDS];  /**< Pile statique.    */
static osThreadId_t s_handle = NULL;                /**< Identifiant.      */

/* Accès atomiques sur Cortex-M4 (8 et 32 bits alignés). */
static volatile uint8_t      s_setpoint  = FAN_TASK_DEFAULT_SPEED; /**< Consigne. */
static volatile uint32_t     s_rpm       = 0U;                     /**< Mesure.   */
static volatile Fan_Status_t s_rpmStatus = FAN_NOT_INITIALIZED;    /**< Validité. */

/**
 * @brief Corps de la tâche : applique la consigne et mesure la vitesse.
 * @param argument Non utilisé.
 */
static void FanTask_Run(void *argument)
{
    (void)argument;

    if (Fan_Init() != FAN_OK)
    {
        Error_Handler();
    }

    for (;;)
    {
        if (Fan_SetSpeedPercent(s_setpoint) != FAN_OK)
        {
            Error_Handler();
        }

        uint32_t rpm = 0U;
        const Fan_Status_t status = Fan_GetRpm(&rpm);

        /* La mesure et son statut sont publiés ensemble. */
        taskENTER_CRITICAL();
        s_rpm       = rpm;
        s_rpmStatus = status;
        taskEXIT_CRITICAL();

        /* Réveil sur nouvelle consigne, sinon après la période. */
        (void)osThreadFlagsWait(FAN_TASK_FLAG_SETPOINT, osFlagsWaitAny,
                                pdMS_TO_TICKS(FAN_TASK_PERIOD_MS));
    }
}

Fan_Status_t FanTask_Create(void)
{
    static const osThreadAttr_t attr = {
        .name       = "fanTask",
        .cb_mem     = &s_tcb,
        .cb_size    = sizeof(s_tcb),
        .stack_mem  = s_stack,
        .stack_size = sizeof(s_stack),
        .priority   = osPriorityNormal
    };

    if (s_handle == NULL)
    {
        s_handle = osThreadNew(FanTask_Run, NULL, &attr);
    }
    return (s_handle != NULL) ? FAN_OK : FAN_ERROR;
}

Fan_Status_t FanTask_SetSpeed(uint8_t percent)
{
    if (s_handle == NULL)
    {
        return FAN_NOT_INITIALIZED;
    }
    if (percent > FAN_SPEED_PERCENT_MAX)
    {
        return FAN_INVALID_PARAM;
    }

    s_setpoint = percent;
    (void)osThreadFlagsSet(s_handle, FAN_TASK_FLAG_SETPOINT);
    return FAN_OK;
}

Fan_Status_t FanTask_GetRpm(uint32_t *p_rpm)
{
    if (p_rpm == NULL)
    {
        return FAN_INVALID_PARAM;
    }

    taskENTER_CRITICAL();
    *p_rpm = s_rpm;
    const Fan_Status_t status = s_rpmStatus;
    taskEXIT_CRITICAL();

    return status;
}
