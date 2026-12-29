/**
 * @file    font5x7.h
 * @brief   Accès à la police bitmap 5x7.
 */
#ifndef FONT5X7_H
#define FONT5X7_H

#include <stdint.h>

#define FONT5X7_WIDTH   (5U)   /**< Largeur d'un caractère, en points. */
#define FONT5X7_HEIGHT  (7U)   /**< Hauteur d'un caractère, en points. */

/**
 * @brief   Retourne les 7 lignes d'un caractère.
 * @param[in] symbol  Caractère ASCII ; un caractère inconnu donne un espace.
 * @return  Pointeur en flash, jamais NULL.
 */
const uint8_t *Font5x7_GetRows(char symbol);

#endif /* FONT5X7_H */
