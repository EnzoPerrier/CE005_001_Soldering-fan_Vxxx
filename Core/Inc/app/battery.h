/**
 * @file    battery.h
 * @brief   Estimation de la charge d'une cellule Li-ion 18650 à partir de sa tension.
 * @details C pur, testable sur PC. L'estimation est APPROXIMATIVE : la tension
 *          dépend du courant débité, de la température et de la cellule.
 *          Elle n'est pas donnée quand une alimentation externe est présente.
 */
#ifndef BATTERY_H
#define BATTERY_H

#include <stdbool.h>
#include <stdint.h>

/** Chute de tension de la cellule avec le ventilateur à 100 %, en mV (à calibrer, voir guide). */
#define BATTERY_SAG_MV_AT_FULL_LOAD   (0U)

/** Seuils de détection d'alimentation externe sur la sortie du BQ24074 (4,4 V), en mV. */
#define BATTERY_EXTERNAL_ON_MV        (4300U)
#define BATTERY_EXTERNAL_OFF_MV       (4250U)

#define BATTERY_FULL_MV               (4150U)  /**< Seuil « probablement chargée ». */
#define BATTERY_FULL_SAMPLES          (7200U)  /**< Mesures consécutives (1 h à 2 par seconde). */
#define BATTERY_LOW_PERCENT           (15U)   /**< Seuil d'alerte. */

/** @brief État de l'alimentation. Initialiser à zéro. */
typedef struct
{
    uint32_t battery_mv;   /*!< Tension batterie filtrée, mV */
    uint32_t supply_mv;    /*!< Tension +Alim, mV */
    uint8_t  percent;      /*!< Charge estimée, par pas de 5 % */
    bool     external;     /*!< Alimentation externe présente */
    bool     valid;        /*!< Les mesures sont exploitables */
    bool     full;         /*!< Charge probablement terminée (estimation) */
    uint16_t full_count;   /*!< Mesures consécutives au-dessus du seuil */
} Battery_State_t;

/**
 * @brief   Intègre une nouvelle mesure.
 * @param[in,out] p_state  État à mettre à jour.
 * @param[in] battery_mv   Tension batterie mesurée.
 * @param[in] supply_mv    Tension +Alim mesurée.
 * @param[in] load_percent Consigne du ventilateur (compensation de la chute).
 */
void Battery_Update(Battery_State_t *p_state, uint32_t battery_mv,
                    uint32_t supply_mv, uint32_t load_percent);

#endif /* BATTERY_H */
