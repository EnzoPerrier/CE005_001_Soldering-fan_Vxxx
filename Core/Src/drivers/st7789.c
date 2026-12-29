/**
 * @file    st7789.c
 * @brief   Implémentation du driver ST7789. Doc publique : voir st7789.h
 */
#include "main.h"
#include "drivers/st7789.h"

#include <stdbool.h>
#include <stddef.h>

extern SPI_HandleTypeDef hspi1;          /* Généré par CubeMX : SPI1 maître, 8 bits, MSB first */

#define LCD_SPI              (&hspi1)   /**< hspi3 si CubeMX a choisi SPI3. */
#define LCD_TIMEOUT_MS       (100U)
#define LCD_BUFFER_PIXELS    (64U)       /**< Taille d'un paquet SPI, en pixels. */

/* Commandes ST7789 (voir datasheet, chapitre "Command") */
#define CMD_SWRESET   0x01U  /**< Reset logiciel. */
#define CMD_SLPOUT    0x11U  /**< Sortie de veille. */
#define CMD_NORON     0x13U  /**< Mode d'affichage normal. */
#define CMD_INVON     0x21U  /**< Inversion (nécessaire sur la plupart des dalles IPS). */
#define CMD_DISPON    0x29U  /**< Affichage actif. */
#define CMD_CASET     0x2AU  /**< Fenêtre : colonnes. */
#define CMD_RASET     0x2BU  /**< Fenêtre : lignes. */
#define CMD_RAMWR     0x2CU  /**< Écriture des pixels. */
#define CMD_MADCTL    0x36U  /**< Orientation. */
#define CMD_COLMOD    0x3AU  /**< Format de pixel. */

static bool s_initialized = false;

/** @brief Pilote la broche CS de l'écran (active à l'état bas). */
static void Lcd_Select(bool selected)
{
    HAL_GPIO_WritePin(CS_LCD_GPIO_Port, CS_LCD_Pin, selected ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

/** @brief Pilote le rétroéclairage, s'il est commandé par le MCU. */
static void Lcd_Backlight(bool on)
{
#ifdef LCD_BLK_Pin
    HAL_GPIO_WritePin(LCD_BLK_GPIO_Port, LCD_BLK_Pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
#else
    (void)on;
#endif
}

/** @brief Envoie des octets ; DC bas = commande, DC haut = donnée. */
static St7789_Status_t Lcd_Send(GPIO_PinState dc, const uint8_t *p_data, uint16_t size)
{
    HAL_GPIO_WritePin(DC_LCD_GPIO_Port, DC_LCD_Pin, dc);

    /* Cast : certaines versions du HAL ne déclarent pas le tampon "const". */
    if (HAL_SPI_Transmit(LCD_SPI, (uint8_t *)p_data, size, LCD_TIMEOUT_MS) != HAL_OK)
    {
        return ST7789_ERROR;
    }
    return ST7789_OK;
}

/** @brief Envoie une commande suivie de ses paramètres (CS géré ici). */
static St7789_Status_t Lcd_Command(uint8_t cmd, const uint8_t *p_args, uint16_t count)
{
    Lcd_Select(true);
    St7789_Status_t status = Lcd_Send(GPIO_PIN_RESET, &cmd, 1U);

    if ((status == ST7789_OK) && (count > 0U))
    {
        status = Lcd_Send(GPIO_PIN_SET, p_args, count);
    }

    Lcd_Select(false);
    return status;
}

/** @brief Définit une plage (colonnes ou lignes), bornes incluses, en big-endian. */
static St7789_Status_t Lcd_SetRange(uint8_t cmd, uint16_t first, uint16_t last)
{
    const uint8_t args[4] = { (uint8_t)(first >> 8), (uint8_t)first,
                              (uint8_t)(last >> 8),  (uint8_t)last };
    return Lcd_Command(cmd, args, sizeof(args));
}

St7789_Status_t ST7789_Init(void)
{
    static const uint8_t colmod = 0x55U;   /* 16 bits par pixel */
    static const uint8_t madctl = 0x60U;   /* Paysage (MX + MV), ordre RGB */

    s_initialized = false;
    Lcd_Select(false);
    Lcd_Backlight(false);

    /* Reset matériel */
    HAL_GPIO_WritePin(RES_LCD_GPIO_Port, RES_LCD_Pin, GPIO_PIN_RESET);
    HAL_Delay(10U);
    HAL_GPIO_WritePin(RES_LCD_GPIO_Port, RES_LCD_Pin, GPIO_PIN_SET);
    HAL_Delay(120U);

    if (Lcd_Command(CMD_SWRESET, NULL, 0U) != ST7789_OK) { return ST7789_ERROR; }
    HAL_Delay(150U);
    if (Lcd_Command(CMD_SLPOUT, NULL, 0U) != ST7789_OK)  { return ST7789_ERROR; }
    HAL_Delay(120U);

    if ((Lcd_Command(CMD_COLMOD, &colmod, 1U) != ST7789_OK) ||
        (Lcd_Command(CMD_MADCTL, &madctl, 1U) != ST7789_OK) ||
        (Lcd_Command(CMD_INVON, NULL, 0U)     != ST7789_OK) ||
        (Lcd_Command(CMD_NORON, NULL, 0U)     != ST7789_OK) ||
        (Lcd_Command(CMD_DISPON, NULL, 0U)    != ST7789_OK))
    {
        return ST7789_ERROR;
    }

    s_initialized = true;

    if (ST7789_FillRect(0U, 0U, ST7789_WIDTH, ST7789_HEIGHT, ST7789_BLACK) != ST7789_OK)
    {
        s_initialized = false;
        return ST7789_ERROR;
    }

    Lcd_Backlight(true);
    return ST7789_OK;
}

St7789_Status_t ST7789_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    static uint8_t buffer[LCD_BUFFER_PIXELS * 2U];   /* Statique : épargne la pile */

    if (!s_initialized)
    {
        return ST7789_NOT_INITIALIZED;
    }

    if ((w == 0U) || (h == 0U) ||
        (((uint32_t)x + w) > ST7789_WIDTH) || (((uint32_t)y + h) > ST7789_HEIGHT))
    {
        return ST7789_INVALID_PARAM;
    }

    const uint16_t x0 = (uint16_t)(x + ST7789_X_OFFSET);
    const uint16_t y0 = (uint16_t)(y + ST7789_Y_OFFSET);

    if ((Lcd_SetRange(CMD_CASET, x0, (uint16_t)(x0 + w - 1U)) != ST7789_OK) ||
        (Lcd_SetRange(CMD_RASET, y0, (uint16_t)(y0 + h - 1U)) != ST7789_OK))
    {
        return ST7789_ERROR;
    }

    for (uint32_t i = 0U; i < LCD_BUFFER_PIXELS; i++)
    {
        buffer[2U * i]      = (uint8_t)(color >> 8);   /* Octet fort en premier */
        buffer[2U * i + 1U] = (uint8_t)color;
    }

    const uint8_t cmd = CMD_RAMWR;
    Lcd_Select(true);
    St7789_Status_t status = Lcd_Send(GPIO_PIN_RESET, &cmd, 1U);

    uint32_t remaining = (uint32_t)w * h;
    while ((status == ST7789_OK) && (remaining > 0U))
    {
        const uint32_t chunk = (remaining > LCD_BUFFER_PIXELS) ? LCD_BUFFER_PIXELS : remaining;
        status = Lcd_Send(GPIO_PIN_SET, buffer, (uint16_t)(chunk * 2U));
        remaining -= chunk;
    }

    Lcd_Select(false);
    return status;
}
