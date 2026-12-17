/**
 * @file    fan_task.h
 * @brief   Tâche RTOS de gestion du ventilateur.
 * @details Seule cette tâche appelle le driver ventilateur. Les autres tâches
 *          passent par les fonctions ci-dessous.
 */
#ifndef FAN_TASK_H
#define FAN_TASK_H

#include <stdint.h>
#include "./drivers/fan_driver.h"

/**
 * @brief   Crée la tâche ventilateur (allocation statique).
 * @pre     osKernelInitialize(), MX_TIM1_Init() et MX_TIM3_Init() ont été appelées.
 * @retval  FAN_OK     Tâche créée (ou déjà créée).
 * @retval  FAN_ERROR  Création impossible.
 */
Fan_Status_t FanTask_Create(void);

/**
 * @brief   Change la consigne de vitesse. Appel depuis une tâche ou une ISR.
 * @param[in] percent  Consigne de 0 à FAN_SPEED_PERCENT_MAX.
 * @retval  FAN_OK               Consigne transmise à la tâche.
 * @retval  FAN_INVALID_PARAM    Consigne hors plage, ignorée.
 * @retval  FAN_NOT_INITIALIZED  FanTask_Create() n'a pas réussi.
 */
Fan_Status_t FanTask_SetSpeed(uint8_t percent);

/**
 * @brief   Retourne la dernière mesure de vitesse faite par la tâche.
 * @warning Depuis une tâche uniquement, jamais depuis une ISR.
 * @param[out] p_rpm  Vitesse en tr/min (0 si pas de mesure). Ne doit pas être NULL.
 * @retval  FAN_OK               Mesure valide.
 * @retval  FAN_NO_TACH          Pas de signal tachymètre.
 * @retval  FAN_NOT_INITIALIZED  Pas encore de mesure.
 * @retval  FAN_INVALID_PARAM    p_rpm est NULL.
 */
Fan_Status_t FanTask_GetRpm(uint32_t *p_rpm);

#endif /* FAN_TASK_H */
