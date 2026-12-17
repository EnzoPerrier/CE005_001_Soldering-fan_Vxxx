/**
 ******************************************************************************
 * @file    ui_task.h
 * @brief   Tâche d'interface : l'encodeur règle la vitesse du ventilateur.
 ******************************************************************************
 */
#ifndef UI_TASK_H
#define UI_TASK_H

#include <stdint.h>

/**
 * @brief   Codes de retour de la tâche d'interface.
 */
typedef enum
{
    UITASK_OK = 0,      /*!< Tâche créée (ou déjà créée) */
    UITASK_ERROR        /*!< Création impossible */
} UiTask_Status_t;

/**
 * @brief   Crée la tâche d'interface (allocation statique).
 * @pre     osKernelInitialize() et MX_TIM2_Init() ont été appelées,
 *          et FanTask_Create() a réussi.
 * @retval  UITASK_OK     Tâche créée (ou déjà créée).
 * @retval  UITASK_ERROR  Création impossible.
 */
UiTask_Status_t UiTask_Create(void);

#endif /* UI_TASK_H */
