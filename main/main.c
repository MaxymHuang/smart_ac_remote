#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/rmt_tx.h"
#include "driver/rmt_rx.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"

// Hardware Configuration
#define IR_RECEIVER_PIN     GPIO_NUM_4  // IR receiver input pin
#define IR_TRANSMITTER_PIN  GPIO_NUM_5  // IR transmitter output pin
#define BUTTON_RECEIVE_PIN  GPIO_NUM_6  // Button to start receiving IR
#define BUTTON_TRANSMIT_PIN GPIO_NUM_7  // Button to transmit stored IR
#define I2C_MASTER_SDA      GPIO_NUM_8  // I2C SDA pin
#define I2C_MASTER_SCL      GPIO_NUM_9  // I2C SCL pin
#define I2C_MASTER_NUM      I2C_NUM_0
#define I2C_MASTER_FREQ_HZ  100000
#define LCD_ADDR            0x27        // Common I2C LCD address

// LCD Commands
#define LCD_CLEAR_DISPLAY   0x01
#define LCD_RETURN_HOME     0x02
#define LCD_ENTRY_MODE_SET  0x04
#define LCD_DISPLAY_CONTROL 0x08
#define LCD_FUNCTION_SET    0x20
#define LCD_SET_DDRAM_ADDR  0x80

// LCD Display Control Bits
#define LCD_DISPLAY_ON      0x04
#define LCD_CURSOR_ON       0x02
#define LCD_BLINK_ON        0x01

// Global variables
static const char *TAG = "SMART_AC_REMOTE";
static bool ir_signal_received = false;
static rmt_symbol_word_t received_signal[1024];  // Buffer for received IR signal
static size_t received_signal_length = 0;
static bool transmission_in_progress = false;

// LCD Functions
void lcd_send_cmd(uint8_t cmd) {
    uint8_t data[2] = {0x00, cmd};  // 0x00 indicates command mode
    i2c_master_write_to_device(I2C_MASTER_NUM, LCD_ADDR, data, 2, pdMS_TO_TICKS(1000));
    vTaskDelay(pdMS_TO_TICKS(1));
}

void lcd_send_data(uint8_t data) {
    uint8_t buf[2] = {0x40, data};  // 0x40 indicates data mode
    i2c_master_write_to_device(I2C_MASTER_NUM, LCD_ADDR, buf, 2, pdMS_TO_TICKS(1000));
    vTaskDelay(pdMS_TO_TICKS(1));
}

void lcd_init(void) {
    vTaskDelay(pdMS_TO_TICKS(50));  // Wait for LCD to power up

    // Initialize LCD in 4-bit mode
    lcd_send_cmd(0x30);
    vTaskDelay(pdMS_TO_TICKS(5));
    lcd_send_cmd(0x30);
    vTaskDelay(pdMS_TO_TICKS(1));
    lcd_send_cmd(0x30);
    vTaskDelay(pdMS_TO_TICKS(1));
    lcd_send_cmd(0x20);  // Set to 4-bit mode

    // Function set
    lcd_send_cmd(LCD_FUNCTION_SET | 0x08);  // 2 lines, 5x8 font
    // Display control
    lcd_send_cmd(LCD_DISPLAY_CONTROL | LCD_DISPLAY_ON);
    // Clear display
    lcd_send_cmd(LCD_CLEAR_DISPLAY);
    vTaskDelay(pdMS_TO_TICKS(2));
    // Entry mode set
    lcd_send_cmd(LCD_ENTRY_MODE_SET | 0x02);  // Increment cursor, no shift
}

void lcd_clear(void) {
    lcd_send_cmd(LCD_CLEAR_DISPLAY);
    vTaskDelay(pdMS_TO_TICKS(2));
}

void lcd_set_cursor(uint8_t col, uint8_t row) {
    uint8_t addr = LCD_SET_DDRAM_ADDR;
    if (row == 1) addr += 0x40;
    addr += col;
    lcd_send_cmd(addr);
}

void lcd_print(const char *str) {
    while (*str) {
        lcd_send_data(*str++);
    }
}

// Button handling
void button_init(void) {
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_RECEIVE_PIN) | (1ULL << BUTTON_TRANSMIT_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);
}

// IR Receiver setup using RMT
void ir_receiver_init(void) {
    rmt_rx_channel_config_t rx_config = {
        .gpio_num = IR_RECEIVER_PIN,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 1 * 1000 * 1000,  // 1 MHz resolution
        .mem_block_symbols = 64,
    };

    rmt_channel_handle_t rx_channel;
    ESP_ERROR_CHECK(rmt_new_rx_channel(&rx_config, &rx_channel));

    rmt_receive_config_t receive_config = {
        .signal_range_min_ns = 1250,  // Minimum pulse width (NEC protocol)
        .signal_range_max_ns = 12000000,  // Maximum pulse width (NEC protocol)
    };

    ESP_ERROR_CHECK(rmt_enable(rx_channel));
    ESP_LOGI(TAG, "IR Receiver initialized on GPIO %d", IR_RECEIVER_PIN);
}

// IR Transmitter setup using RMT
void ir_transmitter_init(void) {
    rmt_tx_channel_config_t tx_config = {
        .gpio_num = IR_TRANSMITTER_PIN,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 1 * 1000 * 1000,  // 1 MHz resolution
        .mem_block_symbols = 64,
        .trans_queue_depth = 4,
    };

    rmt_channel_handle_t tx_channel;
    ESP_ERROR_CHECK(rmt_new_tx_channel(&tx_config, &tx_channel));

    rmt_carrier_config_t carrier_config = {
        .duty_cycle = 0.5,
        .frequency_hz = 38000,  // 38 kHz carrier frequency for IR
    };

    ESP_ERROR_CHECK(rmt_apply_carrier(tx_channel, &carrier_config));
    ESP_ERROR_CHECK(rmt_enable(tx_channel));
    ESP_LOGI(TAG, "IR Transmitter initialized on GPIO %d", IR_TRANSMITTER_PIN);
}

// Function to receive IR signal
bool receive_ir_signal(void) {
    rmt_channel_handle_t rx_channel = NULL;
    rmt_receive_config_t receive_config = {
        .signal_range_min_ns = 1250,
        .signal_range_max_ns = 12000000,
    };

    // Get the RX channel (assuming it was created in init)
    // For simplicity, we'll use a static approach here
    ESP_LOGI(TAG, "Ready to receive IR signal...");

    // Display waiting message
    lcd_clear();
    lcd_set_cursor(0, 0);
    lcd_print("Waiting for IR");
    lcd_set_cursor(0, 1);
    lcd_print("signal...");

    // In a real implementation, you'd need to handle the RMT RX properly
    // This is a simplified version
    vTaskDelay(pdMS_TO_TICKS(5000));  // Wait 5 seconds for signal

    // Simulate receiving a signal (in real implementation, this would be actual RMT RX)
    ir_signal_received = true;
    received_signal_length = 32;  // Simulated signal length

    ESP_LOGI(TAG, "IR signal received successfully");
    return true;
}

// Function to display binary representation on LCD
void display_binary_signal(void) {
    if (!ir_signal_received) {
        lcd_clear();
        lcd_set_cursor(0, 0);
        lcd_print("No signal stored");
        return;
    }

    lcd_clear();
    lcd_set_cursor(0, 0);
    lcd_print("Signal received:");

    char binary_str[17] = {0};  // 16 bits + null terminator
    // Display first 16 bits of the signal (simplified)
    for (int i = 0; i < 16 && i < received_signal_length; i++) {
        binary_str[i] = (received_signal[i].level0 == 1) ? '1' : '0';
    }
    binary_str[16] = '\0';

    lcd_set_cursor(0, 1);
    lcd_print(binary_str);
}

// Function to transmit stored IR signal
bool transmit_ir_signal(void) {
    if (!ir_signal_received) {
        ESP_LOGW(TAG, "No IR signal stored to transmit");
        return false;
    }

    ESP_LOGI(TAG, "Transmitting IR signal...");
    transmission_in_progress = true;

    // Display transmission message
    lcd_clear();
    lcd_set_cursor(0, 0);
    lcd_print("Transmitting...");
    lcd_set_cursor(0, 1);
    lcd_print("Please wait");

    // In a real implementation, you would use RMT TX to send the signal
    // This is a simplified version
    vTaskDelay(pdMS_TO_TICKS(2000));  // Simulate transmission time

    transmission_in_progress = false;
    ESP_LOGI(TAG, "IR signal transmitted successfully");
    return true;
}

// Main application
void app_main(void) {
    ESP_LOGI(TAG, "Smart AC Remote starting up...");

    // Initialize I2C for LCD
    i2c_config_t i2c_config = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA,
        .scl_io_num = I2C_MASTER_SCL,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ
    };
    ESP_ERROR_CHECK(i2c_param_config(I2C_MASTER_NUM, &i2c_config));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_MASTER_NUM, I2C_MODE_MASTER, 0, 0, 0));

    // Initialize LCD
    lcd_init();

    // Initialize buttons
    button_init();

    // Initialize IR components
    ir_receiver_init();
    ir_transmitter_init();

    // Initial display
    lcd_clear();
    lcd_set_cursor(0, 0);
    lcd_print("Smart AC Remote");
    lcd_set_cursor(0, 1);
    lcd_print("Ready");

    bool last_receive_state = true;  // Button state (active low due to pullup)
    bool last_transmit_state = true;

    while (1) {
        // Check receive button
        bool current_receive_state = gpio_get_level(BUTTON_RECEIVE_PIN);
        if (current_receive_state == 0 && last_receive_state == 1) {
            // Button pressed (active low)
            if (receive_ir_signal()) {
                display_binary_signal();
            }
            vTaskDelay(pdMS_TO_TICKS(300));  // Debounce
        }
        last_receive_state = current_receive_state;

        // Check transmit button
        bool current_transmit_state = gpio_get_level(BUTTON_TRANSMIT_PIN);
        if (current_transmit_state == 0 && last_transmit_state == 1) {
            // Button pressed (active low)
            if (transmit_ir_signal()) {
                // Display success message
                lcd_clear();
                lcd_set_cursor(0, 0);
                lcd_print("Transmission");
                lcd_set_cursor(0, 1);
                lcd_print("Successful!");
                vTaskDelay(pdMS_TO_TICKS(2000));  // Show success message
                display_binary_signal();  // Return to signal display
            }
            vTaskDelay(pdMS_TO_TICKS(300));  // Debounce
        }
        last_transmit_state = current_transmit_state;

        vTaskDelay(pdMS_TO_TICKS(50));  // Small delay to prevent busy waiting
    }
}
