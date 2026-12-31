/**
 * @file    battery.c
 * @brief   Implémentation de l'estimation de charge. Doc publique : voir battery.h
 */
#include "app/battery.h"

#include <stddef.h>

#define FILTER_DIVIDER  (8)    /**< Filtre passe-bas : constante d'environ 8 mesures. */

/** @brief Point de la courbe tension à vide -> charge. */
typedef struct { uint32_t mv; uint32_t percent; } CurvePoint_t;

/* Courbe Li-ion typique (indicative) : à ajuster à votre cellule. */
static const CurvePoint_t s_curve[] = {
    {3000U, 0U},  {3450U, 5U},  {3680U, 10U}, {3740U, 20U}, {3770U, 30U}, {3790U, 40U},
    {3820U, 50U}, {3870U, 60U}, {3920U, 70U}, {3980U, 80U}, {4060U, 90U}, {4180U, 100U}
};
#define CURVE_SIZE  (sizeof(s_curve) / sizeof(s_curve[0]))

/** @brief Interpolation linéaire sur la courbe. */
static uint32_t PercentFromMillivolts(uint32_t mv)
{
    if (mv <= s_curve[0].mv)
    {
        return 0U;
    }
    for (size_t i = 1U; i < CURVE_SIZE; i++)
    {
        if (mv < s_curve[i].mv)
        {
            const CurvePoint_t lo = s_curve[i - 1U];
            const CurvePoint_t hi = s_curve[i];
            return lo.percent + ((mv - lo.mv) * (hi.percent - lo.percent)) / (hi.mv - lo.mv);
        }
    }
    return 100U;
}

void Battery_Update(Battery_State_t *p_state, uint32_t battery_mv,
                    uint32_t supply_mv, uint32_t load_percent)
{
    const uint32_t threshold = p_state->external ? BATTERY_EXTERNAL_OFF_MV : BATTERY_EXTERNAL_ON_MV;
    const bool external = (supply_mv >= threshold);

    /* Au démarrage ou au (dé)branchement, le filtre repart de la mesure brute. */
    if (!p_state->valid || (external != p_state->external))
    {
        p_state->battery_mv = battery_mv;
    }
    else
    {
        const int32_t error = (int32_t)battery_mv - (int32_t)p_state->battery_mv;
        p_state->battery_mv = (uint32_t)((int32_t)p_state->battery_mv + (error / FILTER_DIVIDER));
    }

    p_state->supply_mv = supply_mv;
    p_state->external  = external;
    p_state->valid     = true;

    if (external && (p_state->battery_mv >= BATTERY_FULL_MV))
    {
        if (p_state->full_count < BATTERY_FULL_SAMPLES) { p_state->full_count++; }
    }
    else
    {
        p_state->full_count = 0U;
    }
    p_state->full = (p_state->full_count >= BATTERY_FULL_SAMPLES);

    const uint32_t sag = (BATTERY_SAG_MV_AT_FULL_LOAD * load_percent) / 100U;
    const uint32_t raw = PercentFromMillivolts(p_state->battery_mv + sag);
    p_state->percent = (uint8_t)(((raw + 2U) / 5U) * 5U);
}
