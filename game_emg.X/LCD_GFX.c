
/*
 * LCD_GFX.c
 * Lab 4 Part A - LCD Graphics Library
 * Display size: 160 x 128
 */

#include "LCD_GFX.h"
#include "ST7735.h"

/******************************************************************************
 * Local Functions
 ******************************************************************************/

/*
 * Set the LCD address window for continuous SPI writing.
 * CS remains low until gfx_endWindow() is called.
 */
static void gfx_beginWindow(uint8_t x0, uint8_t y0,
                            uint8_t x1, uint8_t y1)
{
    clear(LCD_PORT, LCD_TFT_CS);

    // Column address
    clear(LCD_PORT, LCD_DC);
    SPI_ControllerTx_stream(ST7735_CASET);
    set(LCD_PORT, LCD_DC);

    SPI_ControllerTx_stream(0);
    SPI_ControllerTx_stream(x0);
    SPI_ControllerTx_stream(0);
    SPI_ControllerTx_stream(x1);

    // Row address
    clear(LCD_PORT, LCD_DC);
    SPI_ControllerTx_stream(ST7735_RASET);
    set(LCD_PORT, LCD_DC);

    SPI_ControllerTx_stream(0);
    SPI_ControllerTx_stream(y0);
    SPI_ControllerTx_stream(0);
    SPI_ControllerTx_stream(y1);

    // Start writing pixel data
    clear(LCD_PORT, LCD_DC);
    SPI_ControllerTx_stream(ST7735_RAMWR);
    set(LCD_PORT, LCD_DC);
}

/*
 * End the current SPI write operation.
 */
static void gfx_endWindow(void)
{
    set(LCD_PORT, LCD_TFT_CS);
}

/*
 * Draw a horizontal span inside screen boundaries.
 * Used by the filled circle function.
 */
static void gfx_horizontalSpan(short x0, short x1,
                               short y, uint16_t color)
{
    if (y < 0 || y >= LCD_HEIGHT ||
        x1 < 0 || x0 >= LCD_WIDTH)
    {
        return;
    }

    if (x0 < 0)
        x0 = 0;

    if (x1 >= LCD_WIDTH)
        x1 = LCD_WIDTH - 1;

    LCD_drawBlock((uint8_t)x0, (uint8_t)y,
                  (uint8_t)x1, (uint8_t)y,
                  color);
}

/******************************************************************************
 * Global Functions
 ******************************************************************************/

/*
 * Convert RGB888 to RGB565.
 */
uint16_t rgb565(uint8_t red,
                uint8_t green,
                uint8_t blue)
{
    return (uint16_t)(
        (((uint16_t)(red >> 3)) << 11) |
        (((uint16_t)(green >> 2)) << 5) |
        ((uint16_t)(blue >> 3))
    );
}

/*
 * Draw one pixel.
 */
void LCD_drawPixel(uint8_t x,
                   uint8_t y,
                   uint16_t color)
{
    if (x >= LCD_WIDTH || y >= LCD_HEIGHT)
        return;

    gfx_beginWindow(x, y, x, y);

    SPI_ControllerTx_16bit_stream(color);

    gfx_endWindow();
}

/*
 * Draw one ASCII character.
 * Uses the provided ASCII lookup table.
 */
void LCD_drawChar(uint8_t x,
                  uint8_t y,
                  uint16_t character,
                  uint16_t fColor,
                  uint16_t bColor)
{
    if ((uint16_t)x + 6 > LCD_WIDTH ||
        (uint16_t)y + 8 > LCD_HEIGHT)
    {
        return;
    }

    // Replace unsupported characters with '?'
    if (character < 0x20 || character > 0x7E)
    {
        character = '?';
    }

    uint8_t glyph = (uint8_t)(character - 0x20);

    gfx_beginWindow(x, y,
                    (uint8_t)(x + 5),
                    (uint8_t)(y + 7));

    for (uint8_t row = 0; row < 8; row++)
    {
        for (uint8_t col = 0; col < 6; col++)
        {
            uint16_t pixelColor = bColor;

            if (col < 5 &&
                ((((uint8_t)ASCII[glyph][col]) >> row) & 1U))
            {
                pixelColor = fColor;
            }

            SPI_ControllerTx_16bit_stream(pixelColor);
        }
    }

    gfx_endWindow();
}

/******************************************************************************
 * Part A Function 1: LCD_drawCircle
 ******************************************************************************/

/*
 * Draw a filled circle using the midpoint circle algorithm.
 * x0, y0: circle center
 * radius: circle radius
 * color: RGB565 color
 */
void LCD_drawCircle(uint8_t x0,
                    uint8_t y0,
                    uint8_t radius,
                    uint16_t color)
{
    short x = 0;
    short y = radius;
    short decision = 1 - (short)radius;

    while (x <= y)
    {
        gfx_horizontalSpan(
            (short)x0 - y,
            (short)x0 + y,
            (short)y0 + x,
            color
        );

        gfx_horizontalSpan(
            (short)x0 - y,
            (short)x0 + y,
            (short)y0 - x,
            color
        );

        gfx_horizontalSpan(
            (short)x0 - x,
            (short)x0 + x,
            (short)y0 + y,
            color
        );

        gfx_horizontalSpan(
            (short)x0 - x,
            (short)x0 + x,
            (short)y0 - y,
            color
        );

        x++;

        if (decision < 0)
        {
            decision += 2 * x + 1;
        }
        else
        {
            y--;
            decision += 2 * (x - y) + 1;
        }
    }
}

/******************************************************************************
 * Part A Function 2: LCD_drawLine
 ******************************************************************************/

/*
 * Draw a line using Bresenham's line algorithm.
 * Handles horizontal, vertical, and diagonal lines.
 */
void LCD_drawLine(short x0,
                  short y0,
                  short x1,
                  short y1,
                  uint16_t c)
{
    short dx = (x1 >= x0) ?
               (x1 - x0) : (x0 - x1);

    short dy = (y1 >= y0) ?
               (y1 - y0) : (y0 - y1);

    short sx = (x0 < x1) ? 1 : -1;
    short sy = (y0 < y1) ? 1 : -1;

    short err = dx - dy;

    while (1)
    {
        // Only draw pixels inside the LCD
        if (x0 >= 0 && x0 < LCD_WIDTH &&
            y0 >= 0 && y0 < LCD_HEIGHT)
        {
            LCD_drawPixel(
                (uint8_t)x0,
                (uint8_t)y0,
                c
            );
        }

        // Stop when the end point is reached
        if (x0 == x1 && y0 == y1)
        {
            break;
        }

        short e2 = 2 * err;

        if (e2 > -dy)
        {
            err -= dy;
            x0 += sx;
        }

        if (e2 < dx)
        {
            err += dx;
            y0 += sy;
        }
    }
}

/******************************************************************************
 * Part A Function 3: LCD_drawBlock
 ******************************************************************************/

/*
 * Draw a filled rectangle.
 * The two coordinate pairs define opposite corners.
 */
void LCD_drawBlock(uint8_t x0,
                   uint8_t y0,
                   uint8_t x1,
                   uint8_t y1,
                   uint16_t color)
{
    // Swap coordinates if necessary
    if (x0 > x1)
    {
        uint8_t temp = x0;
        x0 = x1;
        x1 = temp;
    }

    if (y0 > y1)
    {
        uint8_t temp = y0;
        y0 = y1;
        y1 = temp;
    }

    // Check boundaries
    if (x0 >= LCD_WIDTH || y0 >= LCD_HEIGHT)
    {
        return;
    }

    if (x1 >= LCD_WIDTH)
    {
        x1 = LCD_WIDTH - 1;
    }

    if (y1 >= LCD_HEIGHT)
    {
        y1 = LCD_HEIGHT - 1;
    }

    // Calculate total pixels
    uint16_t pixels =
        (uint16_t)(x1 - x0 + 1) *
        (uint16_t)(y1 - y0 + 1);

    // Set drawing region once
    gfx_beginWindow(x0, y0, x1, y1);

    // Stream all pixels continuously
    while (pixels--)
    {
        SPI_ControllerTx_16bit_stream(color);
    }

    gfx_endWindow();
}

/******************************************************************************
 * Part A Function 4: LCD_setScreen
 ******************************************************************************/

/*
 * Fill the entire LCD with one color.
 */
void LCD_setScreen(uint16_t color)
{
    LCD_drawBlock(
        0,
        0,
        LCD_WIDTH - 1,
        LCD_HEIGHT - 1,
        color
    );
}

/******************************************************************************
 * Part A Function 5: LCD_drawString
 ******************************************************************************/

/*
 * Draw a string using LCD_drawChar().
 * Each character occupies 6 x 8 pixels.
 */
void LCD_drawString(uint8_t x,
                    uint8_t y,
                    char* str,
                    uint16_t fg,
                    uint16_t bg)
{
    if (str == 0)
    {
        return;
    }

    uint16_t cursorX = x;
    uint16_t cursorY = y;

    while (*str != '\0')
    {
        if (*str == '\n')
        {
            cursorX = x;
            cursorY += 8;
        }
        else
        {
            // Stop if character would exceed screen
            if (cursorX + 6 > LCD_WIDTH ||
                cursorY + 8 > LCD_HEIGHT)
            {
                break;
            }

            LCD_drawChar(
                (uint8_t)cursorX,
                (uint8_t)cursorY,
                (uint8_t)*str,
                fg,
                bg
            );

            cursorX += 6;
        }

        str++;
    }
}
