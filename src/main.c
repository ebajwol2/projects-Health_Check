#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/gpio.h"
#include "hardware/regs/pads_bank0.h"
#include "hardware/regs/io_bank0.h"

#include "tft_display.h"
#include "MAX30205.h"
#include "ADXL345.h"
#include "MAX30102.h"

// Button and LED pins
#define BUTTON_PIN 26
#define LED_PIN    25
#define LED_R 37
#define LED_G 38
#define LED_B 39

typedef enum { 
    SCREEN_HEART = 0, 
    SCREEN_TEMP  = 1, 
    SCREEN_STEPS = 2 
} screen_t;

static volatile screen_t current_screen = SCREEN_HEART;
static volatile bool button_pressed = false;

// ----------------------------
// Screen Rendering
// ----------------------------
static void render() {
    switch (current_screen) {
    case SCREEN_HEART:
        tft_show_heart(heart_rate);
        break;
    case SCREEN_TEMP:
        tft_show_temp(temperature);
        break;
    case SCREEN_STEPS:
        tft_show_steps(accel_get_steps());
        break;
    }
}

// ----------------------------
// Button Interrupt Handler
// ----------------------------
static void button_isr(uint gpio, uint32_t events) {
    static uint32_t last = 0;
    uint32_t now = to_ms_since_boot(get_absolute_time());
    
    // Debounce: ignore if less than 200ms since last interrupt
    if (now - last < 200) return;
    last = now;
    
    // Only trigger when pin is pulled to GND (active-low button)
    int level = gpio_get(gpio);
    if (level == 0) {
        printf("Button pressed on GPIO %d\n", gpio);
        button_pressed = true;
    }
}

// ----------------------------
// Button Configuration
// ----------------------------
static void configure_button_pin() {
    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    
    // Disable any conflicting pulls
    gpio_disable_pulls(BUTTON_PIN);
    gpio_pull_up(BUTTON_PIN);
    
    // Configure hardware pad for open-drain input
    hw_write_masked(
        &pads_bank0_hw->io[BUTTON_PIN],
        PADS_BANK0_GPIO0_IE_BITS,
        PADS_BANK0_GPIO0_IE_BITS  |
        PADS_BANK0_GPIO0_OD_BITS  |
        PADS_BANK0_GPIO0_DRIVE_BITS |
        PADS_BANK0_GPIO0_PUE_BITS |
        PADS_BANK0_GPIO0_PDE_BITS
    );
    
    // Set falling-edge interrupt
    gpio_set_irq_enabled_with_callback(
        BUTTON_PIN,
        GPIO_IRQ_EDGE_FALL,
        true,
        &button_isr
    );
}

// ----------------------------
// RGB LED Control (Visual Alerts)
// ----------------------------
static void rgb_off() {
    gpio_put(LED_R, 1);
    gpio_put(LED_G, 1);
    gpio_put(LED_B, 1);
}

static void rgb_red() {
    gpio_put(LED_R, 0);
    gpio_put(LED_G, 1);
    gpio_put(LED_B, 1);
}

static void rgb_green() {
    gpio_put(LED_R, 1);
    gpio_put(LED_G, 0);
    gpio_put(LED_B, 1);
}

static void rgb_blue() {
    gpio_put(LED_R, 1);
    gpio_put(LED_G, 1);
    gpio_put(LED_B, 0);
}

static void rgb_yellow() {
    gpio_put(LED_R, 0);
    gpio_put(LED_G, 0);
    gpio_put(LED_B, 1);
}

static void check_alarm() {
    bool temp_alert  = (temperature > 38.0f);  // High temperature threshold
    bool heart_alert = (heart_rate > 120 && heart_rate < 200);  // Elevated heart rate
    
    if (temp_alert && heart_alert) {
        // Critical: both high temp and elevated heart rate
        rgb_red();
        sleep_ms(40);
        rgb_yellow();
        sleep_ms(40);
        return;
    }
    
    if (temp_alert) {
        // High temperature alert
        rgb_blue();
        sleep_ms(60);
        rgb_off();
        sleep_ms(60);
        return;
    }
    
    if (heart_alert) {
        // Elevated heart rate alert
        rgb_red();
        sleep_ms(80);
        rgb_off();
        sleep_ms(80);
        return;
    }
    
    // Normal readings
    rgb_off();
}

// ----------------------------
// Main Entry Point
// ----------------------------
int main() {
    stdio_init_all();
    sleep_ms(1000);
    
    printf("Health Monitor System Initializing...\n");
    
    // Initialize TFT display
    tft_init();
    printf("TFT Display: OK\n");
    
    // Initialize temperature sensor
    MAX30205_init_i2c();
    MAX30205_init_timer();
    printf("MAX30205 Temperature Sensor: OK\n");
    
    // Initialize accelerometer
    accel_init();
    printf("ADXL345 Accelerometer: OK\n");
    
    // Initialize heart rate sensor
    max30102_init();
    timer_irq();
    printf("MAX30102 Heart Rate Sensor: OK\n");
    
    // Initialize RGB LED
    gpio_init(LED_R);
    gpio_set_dir(LED_R, GPIO_OUT);
    gpio_put(LED_R, 1);  // Off (common anode configuration)
    
    gpio_init(LED_G);
    gpio_set_dir(LED_G, GPIO_OUT);
    gpio_put(LED_G, 1);
    
    gpio_init(LED_B);
    gpio_set_dir(LED_B, GPIO_OUT);
    gpio_put(LED_B, 1);
    
    // Initialize status LED
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    gpio_put(LED_PIN, 0);
    
    // Configure button
    configure_button_pin();
    printf("Button: OK\n");
    
    printf("System ready. Press button to cycle through screens.\n");
    
    // Show initial screen
    render();
    
    uint64_t last_refresh = time_us_64();
    
    while (1) {
        // Update accelerometer step count
        accel_update_steps();
        
        // Heart rate is updated via timer interrupt
        // (max30102_read_red() is called by the interrupt handler)
        
        uint64_t now = time_us_64();
        
        // Refresh display every 200ms (5Hz refresh rate)
        if (now - last_refresh >= 200000) {
            last_refresh = now;
            render();
        }
        
        // Handle button press to cycle screens
        if (button_pressed) {
            button_pressed = false;
            current_screen = (current_screen + 1) % 3;
            render();
            
            // Brief LED feedback
            gpio_put(LED_PIN, 1);
            sleep_ms(80);
            gpio_put(LED_PIN, 0);
        }
        
        // Check for health alerts and update RGB LED
        check_alarm();
    }
    
    return 0;
}

