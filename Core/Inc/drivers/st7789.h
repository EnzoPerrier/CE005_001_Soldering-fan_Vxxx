/**
 * @file    st7789.h
 * @brief   Driver minimal de l'écran TFT ST7789 en SPI (RGB565, sans framebuffer).
 *
 * La RAM du STM32G431 (32 Ko) ne permet pas de stocker une image complète
 * (240 x 240 x 2 = 115 Ko) : on écrit directement des rectangles dans l'écran.
 *
 * Labels CubeMX (GPIO en sortie) : CS_LCD (PB8), DC_LCD (PB7), RES_LCD (PB6).
 * Facultatif : LCD_BLK (sur la carte actuelle, le rétroéclairage est au 3V3).
 *
 * @warning PB8 est aussi BOOT0 : voir GUIDE.md (option bytes).
 *
 * @note    Aucune dépendance au RTOS. Transferts bloquants.
 * @warning Non réentrant : un seul thread doit utiliser ce driver.
 */
#ifndef ST7789_H
#define ST7789_H

#include <stdint.h>

#define ST7789_WIDTH     (320U)   /**< Largeur visible (1,47", paysage). */
#define ST7789_HEIGHT    (172U)   /**< Hauteur visible. */
#define ST7789_X_OFFSET  (0U)   /**< Décalage colonne propre à la dalle. */
#define ST7789_Y_OFFSET  (34U)   /**< Décalage ligne : (240 - 172) / 2. */

#define ST7789_BLACK      (0x0000U)
#define ST7789_WHITE      (0xFFFFU)
#define ST7789_RED        (0xF800U)
#define ST7789_GREEN      (0x07E0U)
#define ST7789_CYAN       (0x07FFU)
#define ST7789_ORANGE     (0xFD20U)
#define ST7789_GREY       (0x8410U)

/** @brief Codes de retour du driver écran. */
typedef enum
{
    ST7789_OK = 0,           /*!< Opération réussie */
    ST7789_ERROR,            /*!< Erreur ou timeout SPI */
    ST7789_NOT_INITIALIZED,  /*!< ST7789_Init() n'a pas réussi */
    ST7789_INVALID_PARAM     /*!< Rectangle vide ou hors écran */
} St7789_Status_t;

/**
 * @brief   Réinitialise et configure l'écran, l'efface en noir, allume le rétroéclairage.
 * @pre     MX_GPIO_Init() et MX_SPI1_Init() ont été appelées.
 * @note    Bloquant pendant environ 350 ms (délais imposés par le contrôleur).
 * @retval  ST7789_OK ou ST7789_ERROR.
 */
St7789_Status_t ST7789_Init(void);

/**
 * @brief   Remplit un rectangle d'une couleur unie.
 * @param[in] x, y   Coin haut gauche.
 * @param[in] w, h   Dimensions, non nulles, rectangle entièrement dans l'écran.
 * @param[in] color  Couleur RGB565.
 */
St7789_Status_t ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

#endif /* ST7789_H */
