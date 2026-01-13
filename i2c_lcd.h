/**
 ******************************************************************************
 * @file    i2c_lcd.h
 * @brief   I2C LCD Driver Library for STM32
 * @author  bigwiz
 * @version 0.0.4
 * @date    January 2026
 ******************************************************************************
 * @attention
 *
 * Feature-rich driver supporting:
 * - Multiple LCD instances
 * - Custom character creation (CGRAM)
 * - Display effects (scroll, blink, fade)
 * - Printf-style formatted output
 * - Backlight control with PWM fade
 * - Progress bars and loading animations
 * - Menu system support
 * - Non-blocking operations
 * - Error handling and diagnostics
 * - Power management
 *
 ******************************************************************************
 */

#ifndef I2C_LCD_H
#define I2C_LCD_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>

/**
 * @brief Auto-include appropriate STM32 HAL driver
 */
#if __has_include("stm32f1xx_hal.h")
    #include "stm32f1xx_hal.h"
#elif __has_include("stm32f3xx_hal.h")
    #include "stm32f4xx_hal.h"
#elif __has_include("stm32f4xx_hal.h")
    #include "stm32f4xx_hal.h"
#elif __has_include("stm32c0xx_hal.h")
    #include "stm32c0xx_hal.h"
#elif __has_include("stm32g4xx_hal.h")
    #include "stm32g4xx_hal.h"
#elif __has_include("stm32h7xx_hal.h")
    #include "stm32h7xx_hal.h"
#else
    #error "Unsupported STM32 series"
#endif

/* ==================== Configuration ==================== */

#define LCD_USE_FREERTOS            0  // Set to 1 to use FreeRTOS delays
#define LCD_ENABLE_PRINTF           1  // Enable printf-style functions
#define LCD_ENABLE_BACKLIGHT_PWM    0  // Enable PWM backlight control
#define LCD_MAX_CUSTOM_CHARS        8  // Maximum custom characters
#define LCD_BUFFER_SIZE             128 // Print buffer size

/* ==================== Type Definitions ==================== */

/**
 * @brief LCD status codes
 */
typedef enum {
    LCD_OK = 0,
    LCD_ERROR,
    LCD_TIMEOUT,
    LCD_BUSY,
    LCD_INVALID_PARAM
} LCD_StatusTypeDef;

/**
 * @brief LCD display modes
 */
typedef enum {
    LCD_MODE_4BIT = 0,
    LCD_MODE_8BIT = 1
} LCD_ModeTypeDef;

/**
 * @brief LCD cursor modes
 */
typedef enum {
    LCD_CURSOR_OFF = 0,
    LCD_CURSOR_ON = 1,
    LCD_CURSOR_BLINK = 2
} LCD_CursorTypeDef;

/**
 * @brief LCD backlight states
 */
typedef enum {
    LCD_BACKLIGHT_OFF = 0,
    LCD_BACKLIGHT_ON = 1
} LCD_BacklightTypeDef;

/**
 * @brief LCD text direction
 */
typedef enum {
    LCD_DIR_LEFT_TO_RIGHT = 0,
    LCD_DIR_RIGHT_TO_LEFT = 1
} LCD_DirectionTypeDef;

/**
 * @brief LCD autoscroll mode
 */
typedef enum {
    LCD_AUTOSCROLL_OFF = 0,
    LCD_AUTOSCROLL_ON = 1
} LCD_AutoscrollTypeDef;

/**
 * @brief Progress bar styles
 */
typedef enum {
    LCD_PROGRESS_SOLID = 0,
    LCD_PROGRESS_BLOCKS,
    LCD_PROGRESS_ARROWS,
    LCD_PROGRESS_DOTS
} LCD_ProgressStyleTypeDef;

/**
 * @brief LCD configuration structure
 */
typedef struct {
    uint8_t rows;                    // Number of rows (1, 2, 4)
    uint8_t cols;                    // Number of columns (16, 20)
    LCD_ModeTypeDef mode;            // 4-bit or 8-bit mode
    bool backlight_enabled;          // Backlight initial state
    uint16_t backlight_timeout_ms;   // Auto-off timeout (0 = disabled)
} LCD_ConfigTypeDef;

/**
 * @brief Main LCD handle structure
 */
typedef struct {
    // Hardware interface
    I2C_HandleTypeDef *hi2c;         // I2C handler
    uint8_t address;                 // I2C address (7-bit)

    // Configuration
    LCD_ConfigTypeDef config;        // LCD configuration

    // State management
    uint8_t current_row;             // Current cursor row
    uint8_t current_col;             // Current cursor column
    LCD_CursorTypeDef cursor_mode;   // Cursor display mode
    LCD_BacklightTypeDef backlight;  // Backlight state
    LCD_DirectionTypeDef direction;  // Text direction
    LCD_AutoscrollTypeDef autoscroll;// Autoscroll mode

    // Display control
    uint8_t display_control;         // Display control register
    uint8_t display_mode;            // Display mode register

    // Backlight control
    uint8_t backlight_brightness;    // Brightness (0-100)
    uint32_t backlight_last_update;  // Last backlight activity

    // Error handling
    LCD_StatusTypeDef last_error;    // Last error code
    uint32_t error_count;            // Total error count

    // Custom characters
    bool custom_char_loaded[LCD_MAX_CUSTOM_CHARS];

    // Non-blocking support
    bool busy;                       // Operation in progress flag

} I2C_LCD_HandleTypeDef;

/* ==================== Core Functions ==================== */

/**
 * @brief Initialize LCD with default configuration
 * @param lcd Pointer to LCD handle
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_init(I2C_LCD_HandleTypeDef *lcd);

/**
 * @brief Initialize LCD with custom configuration
 * @param lcd Pointer to LCD handle
 * @param config Pointer to configuration structure
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_init_ex(I2C_LCD_HandleTypeDef *lcd, LCD_ConfigTypeDef *config);

/**
 * @brief De-initialize LCD and free resources
 * @param lcd Pointer to LCD handle
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_deinit(I2C_LCD_HandleTypeDef *lcd);

/* ==================== Basic Display Functions ==================== */

/**
 * @brief Clear entire display
 * @param lcd Pointer to LCD handle
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_clear(I2C_LCD_HandleTypeDef *lcd);

/**
 * @brief Clear specific line
 * @param lcd Pointer to LCD handle
 * @param row Row number to clear
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_clear_line(I2C_LCD_HandleTypeDef *lcd, uint8_t row);

/**
 * @brief Return cursor to home position (0,0)
 * @param lcd Pointer to LCD handle
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_home(I2C_LCD_HandleTypeDef *lcd);

/**
 * @brief Set cursor position
 * @param lcd Pointer to LCD handle
 * @param col Column (0 to cols-1)
 * @param row Row (0 to rows-1)
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_gotoxy(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row);

/**
 * @brief Get current cursor position
 * @param lcd Pointer to LCD handle
 * @param col Pointer to store column
 * @param row Pointer to store row
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_get_position(I2C_LCD_HandleTypeDef *lcd, uint8_t *col, uint8_t *row);

/* ==================== Text Output Functions ==================== */

/**
 * @brief Print single character
 * @param lcd Pointer to LCD handle
 * @param ch Character to print
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_putchar(I2C_LCD_HandleTypeDef *lcd, char ch);

/**
 * @brief Print string
 * @param lcd Pointer to LCD handle
 * @param str Null-terminated string
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_puts(I2C_LCD_HandleTypeDef *lcd, const char *str);

/**
 * @brief Print string at specific position
 * @param lcd Pointer to LCD handle
 * @param col Column position
 * @param row Row position
 * @param str Null-terminated string
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_puts_at(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row, const char *str);

#if LCD_ENABLE_PRINTF
/**
 * @brief Printf-style formatted output
 * @param lcd Pointer to LCD handle
 * @param format Format string (like printf)
 * @param ... Variable arguments
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_printf(I2C_LCD_HandleTypeDef *lcd, const char *format, ...);

/**
 * @brief Printf at specific position
 * @param lcd Pointer to LCD handle
 * @param col Column position
 * @param row Row position
 * @param format Format string
 * @param ... Variable arguments
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_printf_at(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row, const char *format, ...);
#endif

/**
 * @brief Print centered text on a line
 * @param lcd Pointer to LCD handle
 * @param row Row number
 * @param str String to center
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_print_centered(I2C_LCD_HandleTypeDef *lcd, uint8_t row, const char *str);

/**
 * @brief Print right-aligned text
 * @param lcd Pointer to LCD handle
 * @param row Row number
 * @param str String to align right
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_print_right(I2C_LCD_HandleTypeDef *lcd, uint8_t row, const char *str);

/* ==================== Display Control Functions ==================== */

/**
 * @brief Turn display on/off
 * @param lcd Pointer to LCD handle
 * @param state true = on, false = off
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_display(I2C_LCD_HandleTypeDef *lcd, bool state);

/**
 * @brief Set cursor visibility and blink mode
 * @param lcd Pointer to LCD handle
 * @param mode Cursor mode (OFF, ON, BLINK)
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_cursor(I2C_LCD_HandleTypeDef *lcd, LCD_CursorTypeDef mode);

/**
 * @brief Set text direction
 * @param lcd Pointer to LCD handle
 * @param direction LEFT_TO_RIGHT or RIGHT_TO_LEFT
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_set_direction(I2C_LCD_HandleTypeDef *lcd, LCD_DirectionTypeDef direction);

/**
 * @brief Enable/disable autoscroll
 * @param lcd Pointer to LCD handle
 * @param mode AUTOSCROLL_ON or AUTOSCROLL_OFF
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_set_autoscroll(I2C_LCD_HandleTypeDef *lcd, LCD_AutoscrollTypeDef mode);

/* ==================== Backlight Control ==================== */

/**
 * @brief Turn backlight on/off
 * @param lcd Pointer to LCD handle
 * @param state BACKLIGHT_ON or BACKLIGHT_OFF
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_backlight(I2C_LCD_HandleTypeDef *lcd, LCD_BacklightTypeDef state);

/**
 * @brief Set backlight brightness (0-100%)
 * @param lcd Pointer to LCD handle
 * @param brightness Brightness level (0-100)
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_set_brightness(I2C_LCD_HandleTypeDef *lcd, uint8_t brightness);

/**
 * @brief Fade backlight to target brightness
 * @param lcd Pointer to LCD handle
 * @param target Target brightness (0-100)
 * @param duration_ms Fade duration in milliseconds
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_fade_backlight(I2C_LCD_HandleTypeDef *lcd, uint8_t target, uint16_t duration_ms);

/**
 * @brief Enable auto-off backlight with timeout
 * @param lcd Pointer to LCD handle
 * @param timeout_ms Timeout in milliseconds (0 = disable)
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_backlight_auto_off(I2C_LCD_HandleTypeDef *lcd, uint16_t timeout_ms);

/* ==================== Scrolling Functions ==================== */

/**
 * @brief Scroll display left by one position
 * @param lcd Pointer to LCD handle
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_scroll_left(I2C_LCD_HandleTypeDef *lcd);

/**
 * @brief Scroll display right by one position
 * @param lcd Pointer to LCD handle
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_scroll_right(I2C_LCD_HandleTypeDef *lcd);

/**
 * @brief Scroll text horizontally (marquee effect)
 * @param lcd Pointer to LCD handle
 * @param row Row number
 * @param text Text to scroll
 * @param delay_ms Delay between scroll steps
 * @param loops Number of complete scrolls (0 = infinite)
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_scroll_text(I2C_LCD_HandleTypeDef *lcd, uint8_t row, const char *text, uint16_t delay_ms, uint8_t loops);

/* ==================== Custom Characters (CGRAM) ==================== */

/**
 * @brief Create custom character
 * @param lcd Pointer to LCD handle
 * @param location Character location (0-7)
 * @param charmap 8-byte array defining 5x8 character
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_create_char(I2C_LCD_HandleTypeDef *lcd, uint8_t location, const uint8_t charmap[8]);

/**
 * @brief Write custom character to display
 * @param lcd Pointer to LCD handle
 * @param location Custom character location (0-7)
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_write_custom_char(I2C_LCD_HandleTypeDef *lcd, uint8_t location);

/* ==================== Progress Bar & UI Elements ==================== */

/**
 * @brief Draw progress bar
 * @param lcd Pointer to LCD handle
 * @param row Row number
 * @param percent Progress percentage (0-100)
 * @param width Bar width in characters
 * @param style Progress bar style
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_progress_bar(I2C_LCD_HandleTypeDef *lcd, uint8_t row, uint8_t percent, uint8_t width, LCD_ProgressStyleTypeDef style);

/**
 * @brief Draw a progress bar at a specific column and row
 * @note Useful for displaying bars alongside labels without overwriting them.
 * @param lcd Pointer to LCD handle
 * @param col Starting column (0 to config.cols - 1)
 * @param row Row number (0 to config.rows - 1)
 * @param percent Progress percentage (0-100)
 * @param width Bar width in characters
 * @param style Progress bar style
 * @retval LCD status (Returns LCD_INVALID_PARAM if col + width exceeds display limits)
 */
LCD_StatusTypeDef lcd_progress_bar_at(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row, uint8_t percent, uint8_t width, LCD_ProgressStyleTypeDef style);

/**
 * @brief Draw horizontal line
 * @param lcd Pointer to LCD handle
 * @param row Row number
 * @param start_col Start column
 * @param length Line length
 * @param character Character to use for line
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_draw_hline(I2C_LCD_HandleTypeDef *lcd, uint8_t row, uint8_t start_col, uint8_t length, char character);

/**
 * @brief Draw box/frame
 * @param lcd Pointer to LCD handle
 * @param start_col Start column
 * @param start_row Start row
 * @param width Box width
 * @param height Box height
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_draw_box(I2C_LCD_HandleTypeDef *lcd, uint8_t start_col, uint8_t start_row, uint8_t width, uint8_t height);

/**
 * @brief Display loading animation
 * @param lcd Pointer to LCD handle
 * @param col Column position
 * @param row Row position
 * @param frame Animation frame (0-3)
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_loading_animation(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row, uint8_t frame);

/* ==================== Advanced Effects ==================== */

/**
 * @brief Blink text on/off
 * @param lcd Pointer to LCD handle
 * @param col Column position
 * @param row Row position
 * @param text Text to blink
 * @param times Number of blinks
 * @param delay_ms Delay between blinks
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_blink_text(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row, const char *text, uint8_t times, uint16_t delay_ms);

/**
 * @brief Typewriter effect
 * @param lcd Pointer to LCD handle
 * @param col Column position
 * @param row Row position
 * @param text Text to display
 * @param delay_ms Delay between characters
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_typewriter(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row, const char *text, uint16_t delay_ms);

/**
 * @brief Fade in effect (requires backlight PWM)
 * @param lcd Pointer to LCD handle
 * @param duration_ms Fade duration
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_fade_in(I2C_LCD_HandleTypeDef *lcd, uint16_t duration_ms);

/**
 * @brief Fade out effect (requires backlight PWM)
 * @param lcd Pointer to LCD handle
 * @param duration_ms Fade duration
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_fade_out(I2C_LCD_HandleTypeDef *lcd, uint16_t duration_ms);

/* ==================== Diagnostics & Utilities ==================== */

/**
 * @brief Test I2C connection to LCD
 * @param lcd Pointer to LCD handle
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_test_connection(I2C_LCD_HandleTypeDef *lcd);

/**
 * @brief Get last error code
 * @param lcd Pointer to LCD handle
 * @retval Last error code
 */
LCD_StatusTypeDef lcd_get_last_error(I2C_LCD_HandleTypeDef *lcd);

/**
 * @brief Get total error count
 * @param lcd Pointer to LCD handle
 * @retval Error count
 */
uint32_t lcd_get_error_count(I2C_LCD_HandleTypeDef *lcd);

/**
 * @brief Reset error counters
 * @param lcd Pointer to LCD handle
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_reset_errors(I2C_LCD_HandleTypeDef *lcd);

/**
 * @brief Display self-test pattern
 * @param lcd Pointer to LCD handle
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_self_test(I2C_LCD_HandleTypeDef *lcd);

/* ==================== Low-Level Functions ==================== */

/**
 * @brief Send command to LCD
 * @param lcd Pointer to LCD handle
 * @param cmd Command byte
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_send_cmd(I2C_LCD_HandleTypeDef *lcd, uint8_t cmd);

/**
 * @brief Send data to LCD
 * @param lcd Pointer to LCD handle
 * @param data Data byte
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_send_data(I2C_LCD_HandleTypeDef *lcd, uint8_t data);

/**
 * @brief Send raw I2C data
 * @param lcd Pointer to LCD handle
 * @param data Data array
 * @param size Data size
 * @retval LCD status
 */
LCD_StatusTypeDef lcd_send_raw(I2C_LCD_HandleTypeDef *lcd, uint8_t *data, uint16_t size);

/* ==================== Helper Macros ==================== */

#define LCD_ADDRESS_DEFAULT     0x4E  // Common I2C address << 1
#define LCD_ADDRESS_ALT1        0x7E  // Alternative address 0x3F << 1
#define LCD_ADDRESS_ALT2        0x4E  // Alternative address 0x27 << 1

// LCD Commands
#define LCD_CMD_CLEAR           0x01
#define LCD_CMD_HOME            0x02
#define LCD_CMD_ENTRY_MODE      0x04
#define LCD_CMD_DISPLAY_CTRL    0x08
#define LCD_CMD_CURSOR_SHIFT    0x10
#define LCD_CMD_FUNCTION_SET    0x20
#define LCD_CMD_SET_CGRAM       0x40
#define LCD_CMD_SET_DDRAM       0x80

// Control bits
#define LCD_BACKLIGHT_BIT       0x08
#define LCD_ENABLE_BIT          0x04
#define LCD_RW_BIT              0x02
#define LCD_RS_BIT              0x01

#ifdef __cplusplus
}
#endif

#endif /* I2C_LCD_H */
