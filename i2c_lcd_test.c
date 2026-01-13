/**
 ******************************************************************************
 * @file    i2c_lcd.c
 * @brief   I2C LCD Driver Library Test Suite Implementation
 * @author  bigwiz
 * @version 0.0.4
 * @date    January 2026
 ******************************************************************************
 */

#include "i2c_lcd.h"
#include "main.h"

/* External I2C handle (from main.c) */
extern I2C_HandleTypeDef hi2c1;

/* ==================== Test 1: Basic Usage ==================== */
void test_basic_usage(void)
{
    // Create LCD handle
    I2C_LCD_HandleTypeDef lcd;
    lcd.hi2c = &hi2c1;
    lcd.address = LCD_ADDRESS_DEFAULT;  // 0x4E (0x27 << 1)

    // Initialize with default settings (2x16)
    if (lcd_init(&lcd) != LCD_OK) {
        // Handle initialization error
        return;
    }

    // Display text
    lcd_clear(&lcd);
    lcd_puts(&lcd, "Hello, World!");
    lcd_gotoxy(&lcd, 0, 1);
    lcd_puts(&lcd, "STM32 LCD Driver");
}

/* ==================== Test 2: Custom Configuration ==================== */
void test_custom_config(void)
{
    I2C_LCD_HandleTypeDef lcd;
    lcd.hi2c = &hi2c1;
    lcd.address = LCD_ADDRESS_DEFAULT;

    // Create custom configuration for 20x4 LCD
    LCD_ConfigTypeDef config = {
        .rows = 4,
        .cols = 20,
        .mode = LCD_MODE_4BIT,
        .backlight_enabled = true,
        .backlight_timeout_ms = 30000  // 30 seconds auto-off
    };

    // Initialize with custom config
    lcd_init_ex(&lcd, &config);

    // Display on all 4 lines
    lcd_puts_at(&lcd, 0, 0, "Line 1: 20x4 LCD");
    lcd_puts_at(&lcd, 0, 1, "Line 2: Custom cfg");
    lcd_puts_at(&lcd, 0, 2, "Line 3: Professional");
    lcd_puts_at(&lcd, 0, 3, "Line 4: Features!");
}

/* ==================== Test 3: Printf-Style Output ==================== */
void test_printf_usage(void)
{
    I2C_LCD_HandleTypeDef lcd;
    lcd.hi2c = &hi2c1;
    lcd.address = LCD_ADDRESS_DEFAULT;
    lcd_init(&lcd);

    int temperature = 25;
    float voltage = 3.14;

    // Printf at current position
    lcd_clear(&lcd);
    lcd_printf(&lcd, "Temp: %d C", temperature);

    // Printf at specific position
    lcd_printf_at(&lcd, 0, 1, "Volt: %.2fV", voltage);

    // Update values in a loop
    for (int i = 0; i < 100; i++) {
        lcd_printf_at(&lcd, 0, 0, "Counter: %3d", i);
        HAL_Delay(100);
    }
}

/* ==================== Test 4: Custom Characters ==================== */
void test_custom_characters(void)
{
    I2C_LCD_HandleTypeDef lcd;
    lcd.hi2c = &hi2c1;
    lcd.address = LCD_ADDRESS_DEFAULT;
    lcd_init(&lcd);

    // Define custom characters (5x8 pixel arrays)

    // Heart symbol
    const uint8_t heart[8] = {
        0b00000,
        0b01010,
        0b11111,
        0b11111,
        0b01110,
        0b00100,
        0b00000,
        0b00000
    };

    // Bell symbol
    const uint8_t bell[8] = {
        0b00100,
        0b01110,
        0b01110,
        0b01110,
        0b11111,
        0b00000,
        0b00100,
        0b00000
    };

    // Smiley face
    const uint8_t smiley[8] = {
        0b00000,
        0b01010,
        0b01010,
        0b00000,
        0b10001,
        0b01110,
        0b00000,
        0b00000
    };

    // Battery full
    const uint8_t battery_full[8] = {
        0b01110,
        0b11111,
        0b11111,
        0b11111,
        0b11111,
        0b11111,
        0b11111,
        0b11111
    };

    // Battery empty
    const uint8_t battery_empty[8] = {
        0b01110,
        0b10001,
        0b10001,
        0b10001,
        0b10001,
        0b10001,
        0b10001,
        0b11111
    };

    // Load custom characters into CGRAM
    lcd_create_char(&lcd, 0, heart);
    lcd_create_char(&lcd, 1, bell);
    lcd_create_char(&lcd, 2, smiley);
    lcd_create_char(&lcd, 3, battery_full);
    lcd_create_char(&lcd, 4, battery_empty);

    // Display custom characters
    lcd_clear(&lcd);
    lcd_puts(&lcd, "Custom chars:");
    lcd_gotoxy(&lcd, 0, 1);
    lcd_write_custom_char(&lcd, 0);  // Heart
    lcd_putchar(&lcd, ' ');
    lcd_write_custom_char(&lcd, 1);  // Bell
    lcd_putchar(&lcd, ' ');
    lcd_write_custom_char(&lcd, 2);  // Smiley
    lcd_putchar(&lcd, ' ');
    lcd_write_custom_char(&lcd, 3);  // Battery full
    lcd_putchar(&lcd, ' ');
    lcd_write_custom_char(&lcd, 4);  // Battery empty
}

/* ==================== Test 5: Progress Bar ==================== */
void test_progress_bar(void)
{
    I2C_LCD_HandleTypeDef lcd;
    lcd.hi2c = &hi2c1;
    lcd.address = LCD_ADDRESS_DEFAULT;
    lcd_init(&lcd);

    lcd_clear(&lcd);
    lcd_puts(&lcd, "Loading...");

    // Animate progress bar
    for (uint8_t i = 0; i <= 100; i += 5) {
        lcd_progress_bar(&lcd, 1, i, 16, LCD_PROGRESS_SOLID);
        lcd_printf_at(&lcd, 7, 0, "%3d%%", i);
        HAL_Delay(100);
    }

    lcd_puts_at(&lcd, 0, 0, "Complete!       ");
    HAL_Delay(1000);

    // Try different styles
    lcd_clear(&lcd);
    lcd_puts_at(&lcd, 0, 0, "Style: Blocks");
    lcd_progress_bar(&lcd, 1, 75, 16, LCD_PROGRESS_BLOCKS);
    HAL_Delay(2000);

    lcd_puts_at(&lcd, 0, 0, "Style: Arrows");
    lcd_progress_bar(&lcd, 1, 75, 16, LCD_PROGRESS_ARROWS);
    HAL_Delay(2000);

    lcd_puts_at(&lcd, 0, 0, "Style: Dots  ");
    lcd_progress_bar(&lcd, 1, 75, 16, LCD_PROGRESS_DOTS);
}

/* ==================== Test 6: Text Effects ==================== */
void test_text_effects(void)
{
    I2C_LCD_HandleTypeDef lcd;
    lcd.hi2c = &hi2c1;
    lcd.address = LCD_ADDRESS_DEFAULT;
    lcd_init(&lcd);

    // Typewriter effect
    lcd_clear(&lcd);
    lcd_typewriter(&lcd, 0, 0, "Typing effect...", 100);
    HAL_Delay(2000);

    // Blinking text
    lcd_clear(&lcd);
    lcd_blink_text(&lcd, 0, 0, "ALERT!", 5, 300);

    // Centered text
    lcd_clear(&lcd);
    lcd_print_centered(&lcd, 0, "Centered");
    lcd_print_centered(&lcd, 1, "Text Display");
    HAL_Delay(2000);

    // Right-aligned text
    lcd_clear(&lcd);
    lcd_puts_at(&lcd, 0, 0, "Left");
    lcd_print_right(&lcd, 1, "Right");
}

/* ==================== Test 7: Scrolling Text ==================== */
void test_scrolling(void)
{
    I2C_LCD_HandleTypeDef lcd;
    lcd.hi2c = &hi2c1;
    lcd.address = LCD_ADDRESS_DEFAULT;
    lcd_init(&lcd);

    // Horizontal scrolling (marquee)
    const char *long_text = "This is a very long message that will scroll across the display!";
    lcd_clear(&lcd);
    lcd_scroll_text(&lcd, 0, long_text, 300, 2);  // Scroll 2 times

    // Manual scrolling
    lcd_clear(&lcd);
    lcd_puts_at(&lcd, 0, 0, "Manual Scroll");
    lcd_puts_at(&lcd, 0, 1, "Left & Right");

    for (int i = 0; i < 5; i++) {
        HAL_Delay(500);
        lcd_scroll_left(&lcd);
    }

    for (int i = 0; i < 5; i++) {
        HAL_Delay(500);
        lcd_scroll_right(&lcd);
    }
}

/* ==================== Test 8: Loading Animation ==================== */
void test_loading_animation(void)
{
    I2C_LCD_HandleTypeDef lcd;
    lcd.hi2c = &hi2c1;
    lcd.address = LCD_ADDRESS_DEFAULT;
    lcd_init(&lcd);

    lcd_clear(&lcd);
    lcd_puts(&lcd, "Loading ");

    // Spinner animation
    for (int i = 0; i < 40; i++) {
        lcd_loading_animation(&lcd, 8, 0, i);
        HAL_Delay(100);
    }

    lcd_puts_at(&lcd, 0, 0, "Done!           ");
}

/* ==================== Test 9: UI Elements ==================== */
void test_ui_elements(void)
{
    I2C_LCD_HandleTypeDef lcd;
    lcd.hi2c = &hi2c1;
    lcd.address = LCD_ADDRESS_DEFAULT;
    lcd_init(&lcd);

    // Draw box
    lcd_clear(&lcd);
    lcd_draw_box(&lcd, 0, 0, 16, 2);
    lcd_puts_at(&lcd, 2, 0, "Menu System");
    HAL_Delay(2000);

    // Horizontal lines
    lcd_clear(&lcd);
    lcd_puts_at(&lcd, 0, 0, "Header");
    lcd_draw_hline(&lcd, 1, 0, 16, '-');
    HAL_Delay(2000);
}

/* ==================== Test 10: Real-Time Sensor Display ==================== */
void test_sensor_display(void)
{
    I2C_LCD_HandleTypeDef lcd;
    lcd.hi2c = &hi2c1;
    lcd.address = LCD_ADDRESS_DEFAULT;

    if (lcd_init(&lcd) != LCD_OK) return;

    // DRAW STATIC LABELS ONCE
    lcd_clear(&lcd);
    lcd_puts_at(&lcd, 0, 0, "Temp:");
    lcd_puts_at(&lcd, 0, 1, "Hum:");

    for (int i = 0; i < 100; i++) {
        float temp = 20.0 + (i * 0.1);
        int temp_scaled = 200 + i;
        int t_whole = temp_scaled / 10;
        int t_decimal = temp_scaled % 10;

        float humidity = 45.0 + (i * 0.2);
        int bat = 100 - i;

        // --- DYNAMIC BATTERY ICON LOGIC ---
        uint8_t battery_map[8];
        battery_map[0] = 0b01110; // Terminal top (always on)

        // Fill the 7 body rows based on percentage
        for (int row = 1; row < 8; row++) {
            // As bat decreases, more top rows turn off (0x11 for outline)
            // 7 rows total: ~14% per row
            if (bat > (7 - row) * 14) {
                battery_map[row] = 0b11111; // Filled
            } else {
                battery_map[row] = 0b10001; // Empty/Outline
            }
        }
        battery_map[7] = 0b11111; // Bottom base (always on)

        // Update CGRAM location 0 with the new map
        lcd_create_char(&lcd, 0, battery_map);

        // 1. Update Temperature
        lcd_printf_at(&lcd, 6, 0, "%-4.1f", temp); // Use for float-safe environments
        // lcd_printf_at(&lcd, 6, 0, "%2d.%1d", t_whole, t_decimal); // Use for non-float-safe environments
        lcd_putchar(&lcd, 0xDF);
        lcd_putchar(&lcd, 'C');

        // 2. Update Humidity Bar
        lcd_progress_bar_at(&lcd, 5, 1, (uint8_t)humidity, 7, LCD_PROGRESS_BLOCKS);

        // 3. Update Humidity Percentage
        lcd_printf_at(&lcd, 13, 1, "%2d%%", (int)humidity);

        // 4. Update Battery Info and Dynamic Icon
        lcd_printf_at(&lcd, 12, 0, "%3d", bat);
        lcd_write_custom_char(&lcd, 0);

        HAL_Delay(250);
    }
}


/* ==================== Test 11: Menu System ==================== */
typedef struct {
    const char *title;
    void (*action)(void);
} MenuItem;

void menu_action_1(void) { /* Do something */ }
void menu_action_2(void) { /* Do something */ }
void menu_action_3(void) { /* Do something */ }

void test_menu_system(void)
{
    I2C_LCD_HandleTypeDef lcd;
    lcd.hi2c = &hi2c1;
    lcd.address = LCD_ADDRESS_DEFAULT;
    lcd_init(&lcd);

    MenuItem menu[] = {
        {"1. Settings", menu_action_1},
        {"2. Display", menu_action_2},
        {"3. About", menu_action_3}
    };

    uint8_t menu_size = sizeof(menu) / sizeof(MenuItem);
    uint8_t current_item = 0;

    // Display menu
    for (int demo = 0; demo < 5; demo++) {
        lcd_clear(&lcd);
        lcd_puts_at(&lcd, 0, 0, "== MENU ==");

        // Show current and next item
        if (current_item < menu_size) {
            lcd_printf_at(&lcd, 0, 1, ">%s", menu[current_item].title);
        }

        HAL_Delay(1000);
        current_item = (current_item + 1) % menu_size;
    }
}

/* ==================== Test 12: Backlight Control ==================== */
void test_backlight_control(void)
{
    I2C_LCD_HandleTypeDef lcd;
    lcd.hi2c = &hi2c1;
    lcd.address = LCD_ADDRESS_DEFAULT;
    lcd_init(&lcd);

    lcd_clear(&lcd);
    lcd_puts(&lcd, "Backlight Demo");

    // Blink backlight
    for (int i = 0; i < 5; i++) {
        lcd_backlight(&lcd, LCD_BACKLIGHT_OFF);
        HAL_Delay(300);
        lcd_backlight(&lcd, LCD_BACKLIGHT_ON);
        HAL_Delay(300);
    }

    // Fade effects (simulated)
    lcd_puts_at(&lcd, 0, 1, "Fade out...");
    lcd_fade_out(&lcd, 1000);
    HAL_Delay(500);

    lcd_puts_at(&lcd, 0, 1, "Fade in...      ");
    lcd_fade_in(&lcd, 1000);

    // Auto-off after 5 seconds
    lcd_clear(&lcd);
    lcd_puts(&lcd, "Auto-off in 5s");
    lcd_backlight_auto_off(&lcd, 5000);
}

/* ==================== Test 13: Error Handling ==================== */
void test_error_handling(void)
{
    I2C_LCD_HandleTypeDef lcd;
    lcd.hi2c = &hi2c1;
    lcd.address = LCD_ADDRESS_DEFAULT;

    // Test connection before init
    lcd.hi2c = &hi2c1;
    lcd.address = LCD_ADDRESS_DEFAULT;

    if (lcd_test_connection(&lcd) != LCD_OK) {
        // Handle connection error
        // Try alternative address
        lcd.address = LCD_ADDRESS_ALT1;
        if (lcd_test_connection(&lcd) != LCD_OK) {
            // LCD not found
            return;
        }
    }

    // Initialize
    LCD_StatusTypeDef status = lcd_init(&lcd);
    if (status != LCD_OK) {
        // Handle initialization error
        return;
    }

    // Check for errors during operation
    lcd_puts(&lcd, "Test");
    if (lcd_get_last_error(&lcd) != LCD_OK) {
        // Handle error
        uint32_t errors = lcd_get_error_count(&lcd);
        // Log or display error count
    }

    // Reset error counters
    lcd_reset_errors(&lcd);
}

/* ==================== Test 14: Self-Test ==================== */
void test_self_test(void)
{
    I2C_LCD_HandleTypeDef lcd;
    lcd.hi2c = &hi2c1;
    lcd.address = LCD_ADDRESS_DEFAULT;
    lcd_init(&lcd);

    // Run comprehensive self-test
    LCD_StatusTypeDef result = lcd_self_test(&lcd);

    if (result == LCD_OK) {
        lcd_clear(&lcd);
        lcd_print_centered(&lcd, 0, "Test PASSED");
        lcd_print_centered(&lcd, 1, "LCD is ready!");
    } else {
        lcd_clear(&lcd);
        lcd_print_centered(&lcd, 0, "Test FAILED");
        lcd_printf_at(&lcd, 0, 1, "Errors: %lu", lcd_get_error_count(&lcd));
    }
}

/* ==================== Test 15: Multi-LCD Support ==================== */
void test_multi_lcd(void)
{
    // LCD 1 on address 0x27
    I2C_LCD_HandleTypeDef lcd1;
    lcd1.hi2c = &hi2c1;
    lcd1.address = 0x4E;  // 0x27 << 1
    lcd_init(&lcd1);

    // LCD 2 on address 0x3F
    I2C_LCD_HandleTypeDef lcd2;
    lcd2.hi2c = &hi2c1;
    lcd2.address = 0x7E;  // 0x3F << 1
    lcd_init(&lcd2);

    // Control both LCDs independently
    lcd_puts_at(&lcd1, 0, 0, "LCD 1");
    lcd_puts_at(&lcd2, 0, 0, "LCD 2");

    // Synchronized display
    for (int i = 0; i < 100; i++) {
        lcd_printf_at(&lcd1, 0, 1, "Count: %3d", i);
        lcd_printf_at(&lcd2, 0, 1, "Count: %3d", i);
        HAL_Delay(100);
    }
}
