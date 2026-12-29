/**
 * @file    ui_view.h
 * @brief   Dessin des écrans à partir de l'état ::UiModel_t.
 */
#ifndef UI_VIEW_H
#define UI_VIEW_H

#include "ui/ui_model.h"

/**
 * @brief   Met l'écran à jour, en ne redessinant que ce qui a changé.
 * @pre     ST7789_Init() a réussi.
 * @param[in] p_model  État à afficher.
 */
void UiView_Render(const UiModel_t *p_model);

#endif /* UI_VIEW_H */
