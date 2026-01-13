/**
 ******************************************************************************
 * @file    i2c_lcd.c
 * @brief   I2C LCD Driver Library Implementation
 * @author  bigwiz
 * @version 0.0.4
 * @date    January 2026
 ******************************************************************************
 */

#include "i2c_lcd.h"
#include <string.h>
#include <stdio.h>

/* ==================== Private Definitions ==================== */

// Default I2C timeout
#define LCD_I2C_TIMEOUT         100

// Timing delays
#define LCD_DELAY_INIT          50
#define LCD_DELAY_CMD           2

// DDRAM addresses for different rows
static const uint8_t ROW_OFFSETS[] = {0x00, 0x40, 0x14, 0x54};

/* ==================== Private Function Prototypes ==================== */

static LCD_StatusTypeDef lcd_write_nibble(I2C_LCD_HandleTypeDef *lcd, uint8_t nibble, uint8_t rs);
static LCD_StatusTypeDef lcd_write_byte(I2C_LCD_HandleTypeDef *lcd, uint8_t data, uint8_t rs);
static void lcd_delay_ms(uint32_t ms);
static void lcd_update_backlight_timeout(I2C_LCD_HandleTypeDef *lcd);

/* ==================== Core Functions ==================== */

/**
 * @brief Initialize LCD with default configuration
 */
LCD_StatusTypeDef lcd_init(I2C_LCD_HandleTypeDef *lcd)
{
    LCD_ConfigTypeDef default_config = {
        .rows = 2,
        .cols = 16,
        .mode = LCD_MODE_4BIT,
        .backlight_enabled = true,
        .backlight_timeout_ms = 0
    };

    return lcd_init_ex(lcd, &default_config);
}

/**
 * @brief Initialize LCD with custom configuration
 */
LCD_StatusTypeDef lcd_init_ex(I2C_LCD_HandleTypeDef *lcd, LCD_ConfigTypeDef *config)
{
    if (lcd == NULL || lcd->hi2c == NULL || config == NULL) {
        return LCD_INVALID_PARAM;
    }

    // Copy configuration
    memcpy(&lcd->config, config, sizeof(LCD_ConfigTypeDef));

    // Initialize state
    lcd->current_row = 0;
    lcd->current_col = 0;
    lcd->cursor_mode = LCD_CURSOR_OFF;
    lcd->backlight = config->backlight_enabled ? LCD_BACKLIGHT_ON : LCD_BACKLIGHT_OFF;
    lcd->direction = LCD_DIR_LEFT_TO_RIGHT;
    lcd->autoscroll = LCD_AUTOSCROLL_OFF;
    lcd->backlight_brightness = 100;
    lcd->backlight_last_update = HAL_GetTick();
    lcd->last_error = LCD_OK;
    lcd->error_count = 0;
    lcd->busy = false;

    // Clear custom char flags
    memset(lcd->custom_char_loaded, 0, sizeof(lcd->custom_char_loaded));

    // Test I2C connection
    if (lcd_test_connection(lcd) != LCD_OK) {
        lcd->last_error = LCD_ERROR;
        lcd->error_count++;
        return LCD_ERROR;
    }

    // Wait for LCD power-up
    lcd_delay_ms(LCD_DELAY_INIT);

    // Initialize LCD in 4-bit mode
    lcd_write_nibble(lcd, 0x03, 0);
    lcd_delay_ms(5);
    lcd_write_nibble(lcd, 0x03, 0);
    lcd_delay_ms(1);
    lcd_write_nibble(lcd, 0x03, 0);
    lcd_delay_ms(1);
    lcd_write_nibble(lcd, 0x02, 0);  // Set to 4-bit mode
    lcd_delay_ms(1);

    // Function set: 4-bit, 2 lines, 5x8 font
    uint8_t function = LCD_CMD_FUNCTION_SET | 0x08;  // 2 lines
    if (config->rows == 1) {
        function = LCD_CMD_FUNCTION_SET;  // 1 line
    }
    lcd_send_cmd(lcd, function);

    // Display control: display off
    lcd->display_control = LCD_CMD_DISPLAY_CTRL;
    lcd_send_cmd(lcd, lcd->display_control);

    // Clear display
    lcd_clear(lcd);

    // Entry mode: increment, no shift
    lcd->display_mode = LCD_CMD_ENTRY_MODE | 0x02;
    lcd_send_cmd(lcd, lcd->display_mode);

    // Display on, cursor off, blink off
    lcd->display_control |= 0x04;
    lcd_send_cmd(lcd, lcd->display_control);

    return LCD_OK;
}

/**
 * @brief De-initialize LCD
 */
LCD_StatusTypeDef lcd_deinit(I2C_LCD_HandleTypeDef *lcd)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    lcd_display(lcd, false);
    lcd_backlight(lcd, LCD_BACKLIGHT_OFF);

    return LCD_OK;
}

/* ==================== Basic Display Functions ==================== */

/**
 * @brief Clear entire display
 */
LCD_StatusTypeDef lcd_clear(I2C_LCD_HandleTypeDef *lcd)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    LCD_StatusTypeDef status = lcd_send_cmd(lcd, LCD_CMD_CLEAR);
    lcd_delay_ms(LCD_DELAY_CMD);
    lcd->current_row = 0;
    lcd->current_col = 0;

    return status;
}

/**
 * @brief Clear specific line
 */
LCD_StatusTypeDef lcd_clear_line(I2C_LCD_HandleTypeDef *lcd, uint8_t row)
{
    if (lcd == NULL || row >= lcd->config.rows) {
        return LCD_INVALID_PARAM;
    }

    lcd_gotoxy(lcd, 0, row);
    for (uint8_t i = 0; i < lcd->config.cols; i++) {
        lcd_putchar(lcd, ' ');
    }
    lcd_gotoxy(lcd, 0, row);

    return LCD_OK;
}

/**
 * @brief Return cursor to home position
 */
LCD_StatusTypeDef lcd_home(I2C_LCD_HandleTypeDef *lcd)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    LCD_StatusTypeDef status = lcd_send_cmd(lcd, LCD_CMD_HOME);
    lcd_delay_ms(LCD_DELAY_CMD);
    lcd->current_row = 0;
    lcd->current_col = 0;

    return status;
}

/**
 * @brief Set cursor position
 */
LCD_StatusTypeDef lcd_gotoxy(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row)
{
    if (lcd == NULL || row >= lcd->config.rows || col >= lcd->config.cols) {
        return LCD_INVALID_PARAM;
    }

    uint8_t address = LCD_CMD_SET_DDRAM | (ROW_OFFSETS[row] + col);
    LCD_StatusTypeDef status = lcd_send_cmd(lcd, address);

    if (status == LCD_OK) {
        lcd->current_row = row;
        lcd->current_col = col;
    }

    return status;
}

/**
 * @brief Get current cursor position
 */
LCD_StatusTypeDef lcd_get_position(I2C_LCD_HandleTypeDef *lcd, uint8_t *col, uint8_t *row)
{
    if (lcd == NULL || col == NULL || row == NULL) {
        return LCD_INVALID_PARAM;
    }

    *col = lcd->current_col;
    *row = lcd->current_row;

    return LCD_OK;
}

/* ==================== Text Output Functions ==================== */

/**
 * @brief Print single character
 */
LCD_StatusTypeDef lcd_putchar(I2C_LCD_HandleTypeDef *lcd, char ch)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    lcd_update_backlight_timeout(lcd);

    LCD_StatusTypeDef status = lcd_send_data(lcd, (uint8_t)ch);

    if (status == LCD_OK) {
        lcd->current_col++;
        if (lcd->current_col >= lcd->config.cols) {
            lcd->current_col = 0;
            lcd->current_row = (lcd->current_row + 1) % lcd->config.rows;
        }
    }

    return status;
}

/**
 * @brief Print string
 */
LCD_StatusTypeDef lcd_puts(I2C_LCD_HandleTypeDef *lcd, const char *str)
{
    if (lcd == NULL || str == NULL) {
        return LCD_INVALID_PARAM;
    }

    while (*str) {
        if (lcd_putchar(lcd, *str++) != LCD_OK) {
            return LCD_ERROR;
        }
    }

    return LCD_OK;
}

/**
 * @brief Print string at specific position
 */
LCD_StatusTypeDef lcd_puts_at(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row, const char *str)
{
    LCD_StatusTypeDef status = lcd_gotoxy(lcd, col, row);
    if (status != LCD_OK) {
        return status;
    }

    return lcd_puts(lcd, str);
}

#if LCD_ENABLE_PRINTF
/**
 * @brief Printf-style formatted output
 */
LCD_StatusTypeDef lcd_printf(I2C_LCD_HandleTypeDef *lcd, const char *format, ...)
{
    if (lcd == NULL || format == NULL) {
        return LCD_INVALID_PARAM;
    }

    char buffer[LCD_BUFFER_SIZE];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, LCD_BUFFER_SIZE, format, args);
    va_end(args);

    return lcd_puts(lcd, buffer);
}

/**
 * @brief Printf at specific position
 */
LCD_StatusTypeDef lcd_printf_at(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row, const char *format, ...)
{
    if (lcd == NULL || format == NULL) {
        return LCD_INVALID_PARAM;
    }

    char buffer[LCD_BUFFER_SIZE];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, LCD_BUFFER_SIZE, format, args);
    va_end(args);

    return lcd_puts_at(lcd, col, row, buffer);
}
#endif

/**
 * @brief Print centered text
 */
LCD_StatusTypeDef lcd_print_centered(I2C_LCD_HandleTypeDef *lcd, uint8_t row, const char *str)
{
    if (lcd == NULL || str == NULL) {
        return LCD_INVALID_PARAM;
    }

    uint8_t len = strlen(str);
    if (len > lcd->config.cols) {
        len = lcd->config.cols;
    }

    uint8_t start_col = (lcd->config.cols - len) / 2;
    return lcd_puts_at(lcd, start_col, row, str);
}

/**
 * @brief Print right-aligned text
 */
LCD_StatusTypeDef lcd_print_right(I2C_LCD_HandleTypeDef *lcd, uint8_t row, const char *str)
{
    if (lcd == NULL || str == NULL) {
        return LCD_INVALID_PARAM;
    }

    uint8_t len = strlen(str);
    if (len > lcd->config.cols) {
        len = lcd->config.cols;
    }

    uint8_t start_col = lcd->config.cols - len;
    return lcd_puts_at(lcd, start_col, row, str);
}

/* ==================== Display Control Functions ==================== */

/**
 * @brief Turn display on/off
 */
LCD_StatusTypeDef lcd_display(I2C_LCD_HandleTypeDef *lcd, bool state)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    if (state) {
        lcd->display_control |= 0x04;
    } else {
        lcd->display_control &= ~0x04;
    }

    return lcd_send_cmd(lcd, lcd->display_control);
}

/**
 * @brief Set cursor visibility and blink mode
 */
LCD_StatusTypeDef lcd_cursor(I2C_LCD_HandleTypeDef *lcd, LCD_CursorTypeDef mode)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    lcd->cursor_mode = mode;

    // Clear cursor bits
    lcd->display_control &= ~0x03;

    switch (mode) {
        case LCD_CURSOR_ON:
            lcd->display_control |= 0x02;
            break;
        case LCD_CURSOR_BLINK:
            lcd->display_control |= 0x03;
            break;
        default:
            break;
    }

    return lcd_send_cmd(lcd, lcd->display_control);
}

/**
 * @brief Set text direction
 */
LCD_StatusTypeDef lcd_set_direction(I2C_LCD_HandleTypeDef *lcd, LCD_DirectionTypeDef direction)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    lcd->direction = direction;

    if (direction == LCD_DIR_LEFT_TO_RIGHT) {
        lcd->display_mode |= 0x02;
    } else {
        lcd->display_mode &= ~0x02;
    }

    return lcd_send_cmd(lcd, lcd->display_mode);
}

/**
 * @brief Enable/disable autoscroll
 */
LCD_StatusTypeDef lcd_set_autoscroll(I2C_LCD_HandleTypeDef *lcd, LCD_AutoscrollTypeDef mode)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    lcd->autoscroll = mode;

    if (mode == LCD_AUTOSCROLL_ON) {
        lcd->display_mode |= 0x01;
    } else {
        lcd->display_mode &= ~0x01;
    }

    return lcd_send_cmd(lcd, lcd->display_mode);
}

/* ==================== Backlight Control ==================== */

/**
 * @brief Turn backlight on/off
 */
LCD_StatusTypeDef lcd_backlight(I2C_LCD_HandleTypeDef *lcd, LCD_BacklightTypeDef state)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    lcd->backlight = state;

    // Send dummy command to update backlight
    uint8_t data = (state == LCD_BACKLIGHT_ON) ? LCD_BACKLIGHT_BIT : 0x00;
    HAL_StatusTypeDef hal_status = HAL_I2C_Master_Transmit(lcd->hi2c, lcd->address, &data, 1, LCD_I2C_TIMEOUT);

    return (hal_status == HAL_OK) ? LCD_OK : LCD_ERROR;
}

/**
 * @brief Set backlight brightness
 */
LCD_StatusTypeDef lcd_set_brightness(I2C_LCD_HandleTypeDef *lcd, uint8_t brightness)
{
    if (lcd == NULL || brightness > 100) {
        return LCD_INVALID_PARAM;
    }

    lcd->backlight_brightness = brightness;

    // Note: Basic I2C backpacks don't support PWM
    // This would require hardware PWM support
    if (brightness > 50) {
        return lcd_backlight(lcd, LCD_BACKLIGHT_ON);
    } else if (brightness == 0) {
        return lcd_backlight(lcd, LCD_BACKLIGHT_OFF);
    }

    return LCD_OK;
}

/**
 * @brief Fade backlight (simulated)
 */
LCD_StatusTypeDef lcd_fade_backlight(I2C_LCD_HandleTypeDef *lcd, uint8_t target, uint16_t duration_ms)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    // Simplified fade (requires PWM for true fade)
    lcd_delay_ms(duration_ms / 2);
    return lcd_set_brightness(lcd, target);
}

/**
 * @brief Enable auto-off backlight
 */
LCD_StatusTypeDef lcd_backlight_auto_off(I2C_LCD_HandleTypeDef *lcd, uint16_t timeout_ms)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    lcd->config.backlight_timeout_ms = timeout_ms;
    lcd->backlight_last_update = HAL_GetTick();

    return LCD_OK;
}

/* ==================== Scrolling Functions ==================== */

/**
 * @brief Scroll display left
 */
LCD_StatusTypeDef lcd_scroll_left(I2C_LCD_HandleTypeDef *lcd)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    return lcd_send_cmd(lcd, LCD_CMD_CURSOR_SHIFT | 0x08);
}

/**
 * @brief Scroll display right
 */
LCD_StatusTypeDef lcd_scroll_right(I2C_LCD_HandleTypeDef *lcd)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    return lcd_send_cmd(lcd, LCD_CMD_CURSOR_SHIFT | 0x0C);
}

/**
 * @brief Scroll text horizontally
 */
LCD_StatusTypeDef lcd_scroll_text(I2C_LCD_HandleTypeDef *lcd, uint8_t row, const char *text, uint16_t delay_ms, uint8_t loops)
{
    if (lcd == NULL || text == NULL) {
        return LCD_INVALID_PARAM;
    }

    uint8_t text_len = strlen(text);
    uint8_t display_width = lcd->config.cols;

    if (text_len <= display_width) {
        return lcd_puts_at(lcd, 0, row, text);
    }

    uint8_t loop_count = (loops == 0) ? 1 : loops;

    for (uint8_t l = 0; l < loop_count; l++) {
        for (uint8_t pos = 0; pos <= text_len - display_width; pos++) {
            lcd_gotoxy(lcd, 0, row);
            for (uint8_t i = 0; i < display_width; i++) {
                lcd_putchar(lcd, text[pos + i]);
            }
            lcd_delay_ms(delay_ms);
        }
    }

    return LCD_OK;
}

/* ==================== Custom Characters ==================== */

/**
 * @brief Create custom character
 */
LCD_StatusTypeDef lcd_create_char(I2C_LCD_HandleTypeDef *lcd, uint8_t location, const uint8_t charmap[8])
{
    if (lcd == NULL || charmap == NULL || location >= LCD_MAX_CUSTOM_CHARS) {
        return LCD_INVALID_PARAM;
    }

    location &= 0x07;
    lcd_send_cmd(lcd, LCD_CMD_SET_CGRAM | (location << 3));

    for (uint8_t i = 0; i < 8; i++) {
        lcd_send_data(lcd, charmap[i]);
    }

    lcd->custom_char_loaded[location] = true;

    return LCD_OK;
}

/**
 * @brief Write custom character
 */
LCD_StatusTypeDef lcd_write_custom_char(I2C_LCD_HandleTypeDef *lcd, uint8_t location)
{
    if (lcd == NULL || location >= LCD_MAX_CUSTOM_CHARS) {
        return LCD_INVALID_PARAM;
    }

    return lcd_putchar(lcd, location);
}

/* ==================== Progress Bar & UI Elements ==================== */

/**
 * @brief Draw progress bar
 */
LCD_StatusTypeDef lcd_progress_bar(I2C_LCD_HandleTypeDef *lcd, uint8_t row, uint8_t percent, uint8_t width, LCD_ProgressStyleTypeDef style)
{
    if (lcd == NULL || percent > 100 || width > lcd->config.cols) {
        return LCD_INVALID_PARAM;
    }

    uint8_t filled = (percent * width) / 100;

    lcd_gotoxy(lcd, 0, row);

    char fill_char = 0xFF;  // Solid block
    char empty_char = '-';

    switch (style) {
        case LCD_PROGRESS_BLOCKS:
            fill_char = 0xFF;
            break;
        case LCD_PROGRESS_ARROWS:
            fill_char = '>';
            break;
        case LCD_PROGRESS_DOTS:
            fill_char = '.';
            break;
        default:
            break;
    }

    for (uint8_t i = 0; i < width; i++) {
        lcd_putchar(lcd, (i < filled) ? fill_char : empty_char);
    }

    return LCD_OK;
}



/**
 * @brief Draw progress bar at a specific starting column
 */
LCD_StatusTypeDef lcd_progress_bar_at(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row, uint8_t percent, uint8_t width, LCD_ProgressStyleTypeDef style)
{
    if (lcd == NULL || percent > 100 || (col + width) > lcd->config.cols) {
        return LCD_INVALID_PARAM;
    }

    uint8_t filled = (percent * width) / 100;

    // Use the specific column provided instead of 0
    lcd_gotoxy(lcd, col, row);

    char fill_char = 0xFF;  // Solid block
    char empty_char = '-';

    switch (style) {
        case LCD_PROGRESS_BLOCKS: fill_char = 0xFF; break;
        case LCD_PROGRESS_ARROWS: fill_char = '>'; break;
        case LCD_PROGRESS_DOTS:   fill_char = '.'; break;
        default: break;
    }

    for (uint8_t i = 0; i < width; i++) {
        lcd_putchar(lcd, (i < filled) ? fill_char : empty_char);
    }

    return LCD_OK;
}



/**
 * @brief Draw horizontal line
 */
LCD_StatusTypeDef lcd_draw_hline(I2C_LCD_HandleTypeDef *lcd, uint8_t row, uint8_t start_col, uint8_t length, char character)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    lcd_gotoxy(lcd, start_col, row);
    for (uint8_t i = 0; i < length; i++) {
        lcd_putchar(lcd, character);
    }

    return LCD_OK;
}

/**
 * @brief Draw box/frame
 */
LCD_StatusTypeDef lcd_draw_box(I2C_LCD_HandleTypeDef *lcd, uint8_t start_col, uint8_t start_row, uint8_t width, uint8_t height)
{
    if (lcd == NULL || start_col + width > lcd->config.cols || start_row + height > lcd->config.rows) {
        return LCD_INVALID_PARAM;
    }

    // Top border
    lcd_gotoxy(lcd, start_col, start_row);
    lcd_putchar(lcd, '+');
    for (uint8_t i = 1; i < width - 1; i++) lcd_putchar(lcd, '-');
    lcd_putchar(lcd, '+');

    // Sides
    for (uint8_t r = 1; r < height - 1; r++) {
        lcd_gotoxy(lcd, start_col, start_row + r);
        lcd_putchar(lcd, '|');
        lcd_gotoxy(lcd, start_col + width - 1, start_row + r);
        lcd_putchar(lcd, '|');
    }

    // Bottom border
    if (height > 1) {
        lcd_gotoxy(lcd, start_col, start_row + height - 1);
        lcd_putchar(lcd, '+');
        for (uint8_t i = 1; i < width - 1; i++) lcd_putchar(lcd, '-');
        lcd_putchar(lcd, '+');
    }

    return LCD_OK;
}

/**
 * @brief Display loading animation
 */
LCD_StatusTypeDef lcd_loading_animation(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row, uint8_t frame)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    const char spinner[] = {'|', '/', '-', '\\'};
    lcd_gotoxy(lcd, col, row);
    lcd_putchar(lcd, spinner[frame % 4]);

    return LCD_OK;
}

/* ==================== Advanced Effects ==================== */

/**
 * @brief Blink text
 */
LCD_StatusTypeDef lcd_blink_text(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row, const char *text, uint8_t times, uint16_t delay_ms)
{
    if (lcd == NULL || text == NULL) {
        return LCD_INVALID_PARAM;
    }

    uint8_t len = strlen(text);

    for (uint8_t i = 0; i < times; i++) {
        lcd_puts_at(lcd, col, row, text);
        lcd_delay_ms(delay_ms);

        lcd_gotoxy(lcd, col, row);
        for (uint8_t j = 0; j < len; j++) {
            lcd_putchar(lcd, ' ');
        }
        lcd_delay_ms(delay_ms);
    }

    return LCD_OK;
}

/**
 * @brief Typewriter effect
 */
LCD_StatusTypeDef lcd_typewriter(I2C_LCD_HandleTypeDef *lcd, uint8_t col, uint8_t row, const char *text, uint16_t delay_ms)
{
    if (lcd == NULL || text == NULL) {
        return LCD_INVALID_PARAM;
    }

    lcd_gotoxy(lcd, col, row);

    while (*text) {
        lcd_putchar(lcd, *text++);
        lcd_delay_ms(delay_ms);
    }

    return LCD_OK;
}

/**
 * @brief Fade in effect
 */
LCD_StatusTypeDef lcd_fade_in(I2C_LCD_HandleTypeDef *lcd, uint16_t duration_ms)
{
    return lcd_fade_backlight(lcd, 100, duration_ms);
}

/**
 * @brief Fade out effect
 */
LCD_StatusTypeDef lcd_fade_out(I2C_LCD_HandleTypeDef *lcd, uint16_t duration_ms)
{
    return lcd_fade_backlight(lcd, 0, duration_ms);
}

/* ==================== Diagnostics ==================== */

/**
 * @brief Test I2C connection
 */
LCD_StatusTypeDef lcd_test_connection(I2C_LCD_HandleTypeDef *lcd)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(lcd->hi2c, lcd->address, 3, 100);
    return (status == HAL_OK) ? LCD_OK : LCD_ERROR;
}

/**
 * @brief Get last error
 */
LCD_StatusTypeDef lcd_get_last_error(I2C_LCD_HandleTypeDef *lcd)
{
    return (lcd != NULL) ? lcd->last_error : LCD_INVALID_PARAM;
}

/**
 * @brief Get error count
 */
uint32_t lcd_get_error_count(I2C_LCD_HandleTypeDef *lcd)
{
    return (lcd != NULL) ? lcd->error_count : 0;
}

/**
 * @brief Reset errors
 */
LCD_StatusTypeDef lcd_reset_errors(I2C_LCD_HandleTypeDef *lcd)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    lcd->error_count = 0;
    lcd->last_error = LCD_OK;

    return LCD_OK;
}

/**
 * @brief Self-test
 */
LCD_StatusTypeDef lcd_self_test(I2C_LCD_HandleTypeDef *lcd)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    lcd_clear(lcd);
    lcd_puts_at(lcd, 0, 0, "LCD Self-Test");
    lcd_delay_ms(1000);

    // Test all characters
    for (uint8_t r = 0; r < lcd->config.rows; r++) {
        lcd_gotoxy(lcd, 0, r);
        for (uint8_t c = 0; c < lcd->config.cols; c++) {
            lcd_putchar(lcd, '0' + ((r * lcd->config.cols + c) % 10));
        }
    }
    lcd_delay_ms(2000);

    // Test backlight
    lcd_backlight(lcd, LCD_BACKLIGHT_OFF);
    lcd_delay_ms(500);
    lcd_backlight(lcd, LCD_BACKLIGHT_ON);

    lcd_clear(lcd);
    lcd_puts_at(lcd, 0, 0, "Test Complete");
    lcd_delay_ms(1000);

    return LCD_OK;
}

/* ==================== Low-Level Functions ==================== */

/**
 * @brief Send command to LCD
 */
LCD_StatusTypeDef lcd_send_cmd(I2C_LCD_HandleTypeDef *lcd, uint8_t cmd)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    return lcd_write_byte(lcd, cmd, 0);
}

/**
 * @brief Send data to LCD
 */
LCD_StatusTypeDef lcd_send_data(I2C_LCD_HandleTypeDef *lcd, uint8_t data)
{
    if (lcd == NULL) {
        return LCD_INVALID_PARAM;
    }

    return lcd_write_byte(lcd, data, LCD_RS_BIT);
}

/**
 * @brief Send raw I2C data
 */
LCD_StatusTypeDef lcd_send_raw(I2C_LCD_HandleTypeDef *lcd, uint8_t *data, uint16_t size)
{
    if (lcd == NULL || data == NULL) {
        return LCD_INVALID_PARAM;
    }

    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(lcd->hi2c, lcd->address, data, size, LCD_I2C_TIMEOUT);

    if (status != HAL_OK) {
        lcd->last_error = LCD_ERROR;
        lcd->error_count++;
        return LCD_ERROR;
    }

    return LCD_OK;
}

/* ==================== Private Functions ==================== */

/**
 * @brief Write 4-bit nibble to LCD
 */
static LCD_StatusTypeDef lcd_write_nibble(I2C_LCD_HandleTypeDef *lcd, uint8_t nibble, uint8_t rs)
{
    uint8_t data[2];
    uint8_t backlight = (lcd->backlight == LCD_BACKLIGHT_ON) ? LCD_BACKLIGHT_BIT : 0x00;

    nibble = (nibble << 4) & 0xF0;

    // Enable high
    data[0] = nibble | LCD_ENABLE_BIT | rs | backlight;
    // Enable low
    data[1] = nibble | rs | backlight;

    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(lcd->hi2c, lcd->address, data, 2, LCD_I2C_TIMEOUT);

    if (status != HAL_OK) {
        lcd->last_error = LCD_ERROR;
        lcd->error_count++;
        return LCD_ERROR;
    }

    return LCD_OK;
}

/**
 * @brief Write byte to LCD in 4-bit mode
 */
static LCD_StatusTypeDef lcd_write_byte(I2C_LCD_HandleTypeDef *lcd, uint8_t data, uint8_t rs)
{
    uint8_t upper_nibble = (data >> 4) & 0x0F;
    uint8_t lower_nibble = data & 0x0F;

    LCD_StatusTypeDef status;

    status = lcd_write_nibble(lcd, upper_nibble, rs);
    if (status != LCD_OK) {
        return status;
    }

    status = lcd_write_nibble(lcd, lower_nibble, rs);
    if (status != LCD_OK) {
        return status;
    }

    return LCD_OK;
}

/**
 * @brief Delay function
 */
static void lcd_delay_ms(uint32_t ms)
{
#if LCD_USE_FREERTOS
    osDelay(ms);
#else
    HAL_Delay(ms);
#endif
}

/**
 * @brief Update backlight timeout
 */
static void lcd_update_backlight_timeout(I2C_LCD_HandleTypeDef *lcd)
{
    if (lcd->config.backlight_timeout_ms == 0) {
        return;
    }

    uint32_t current_tick = HAL_GetTick();

    if (lcd->backlight == LCD_BACKLIGHT_ON) {
        lcd->backlight_last_update = current_tick;
    } else {
        if ((current_tick - lcd->backlight_last_update) < lcd->config.backlight_timeout_ms) {
            lcd_backlight(lcd, LCD_BACKLIGHT_ON);
            lcd->backlight_last_update = current_tick;
        }
    }
}
