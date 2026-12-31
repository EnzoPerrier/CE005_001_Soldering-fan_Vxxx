/**
 * @file    ui_model.h
 * @brief   Logique de l'interface : écrans, consigne et timer.
 *
 * C pur, sans HAL ni RTOS : testable sur PC (voir tests/). Le temps est
 * fourni par l'appelant, en millisecondes.
 *
 * Comportement :
 * - ACCUEIL : la rotation règle la vitesse, l'appui ouvre le menu.
 * - MENU    : la rotation choisit TIMER ou RETOUR, l'appui valide.
 * - TIMER   : la rotation règle la durée (0 = désactivé), l'appui valide.
 * - À l'échéance du timer, la consigne passe à 0 %.
 */
#ifndef UI_MODEL_H
#define UI_MODEL_H

#include <stdbool.h>
#include <stdint.h>
#include "app/battery.h"

#define UI_SPEED_MAX            (100)     /**< Consigne maximale, en %. */
#define UI_SPEED_START          (100)     /**< Consigne au démarrage, en %. */
#define UI_SPEED_STEP           (1)       /**< Pas par cran, en %. */
#define UI_TIMER_MAX_MIN        (99)      /**< Durée maximale du timer, en minutes. */
#define UI_MENU_TIMEOUT_MS      (10000U)  /**< Retour à l'accueil sans action. */
#define UI_LONG_PRESS_MS        (2000U)   /**< Durée d'un appui long (marche / arrêt). */

/** @brief Écran affiché. */
typedef enum { UI_SCREEN_HOME, UI_SCREEN_MENU, UI_SCREEN_TIMER } UiScreen_t;

/** @brief État du timer. */
typedef enum { UI_TIMER_OFF, UI_TIMER_RUNNING, UI_TIMER_EXPIRED } UiTimerState_t;

/** @brief Entrées du menu. */
typedef enum { UI_MENU_TIMER, UI_MENU_BACK, UI_MENU_COUNT } UiMenuItem_t;

/** @brief État complet de l'interface. Modifier uniquement via les fonctions UiModel_*. */
typedef struct
{
    UiScreen_t     screen;          /*!< Écran courant */
    int32_t        speed;           /*!< Consigne, 0 à 100 % */
    UiMenuItem_t   menu_item;       /*!< Entrée sélectionnée */
    int32_t        edit_minutes;    /*!< Durée en cours de réglage */
    bool           edit_touched;    /*!< La durée a été modifiée */
    UiTimerState_t timer_state;     /*!< État du timer */
    uint32_t       timer_start_ms;  /*!< Instant de lancement */
    uint32_t       timer_length_ms; /*!< Durée programmée */
    uint32_t       remaining_s;     /*!< Temps restant, arrondi au-dessus */
    uint32_t       last_input_ms;   /*!< Dernière action utilisateur */
    Battery_State_t power;          /*!< Tensions et charge */
    uint32_t       rpm;             /*!< Vitesse mesurée, tr/min */
    bool           rpm_valid;       /*!< Le tachymètre fournit une mesure */
    uint8_t        anim_step;       /*!< Animation de charge */
    bool           button_down;     /*!< Bouton enfoncé au dernier appel */
    bool           long_done;       /*!< Appui long déjà traité */
    uint32_t       press_ms;        /*!< Début de l'appui */
} UiModel_t;

/** @brief État de démarrage : accueil, 100 %, pas de timer. */
void UiModel_Init(UiModel_t *p_model);

/** @brief Traite une rotation de @p detents crans (signés). */
void UiModel_OnRotate(UiModel_t *p_model, int32_t detents, uint32_t now_ms);

/** @brief Traite un appui sur le bouton. */
void UiModel_OnClick(UiModel_t *p_model, uint32_t now_ms);

/**
 * @brief   Analyse l'état du bouton. À appeler périodiquement.
 * @details Appui court (au relâchement) : voir UiModel_OnClick().
 *          Appui long : arrête le ventilateur (et le timer), ou le relance à 100 %.
 */
void UiModel_OnButton(UiModel_t *p_model, bool pressed, uint32_t now_ms);

/** @brief Fait avancer le timer et le retour automatique. À appeler périodiquement. */
void UiModel_Tick(UiModel_t *p_model, uint32_t now_ms);

#endif /* UI_MODEL_H */
