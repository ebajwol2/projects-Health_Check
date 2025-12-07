#include "MAX30205.h"

#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/irq.h"
#include "hardware/timer.h"
#include <stdlib.h>
#include <stdio.h>

#define SDA_PIN (16)
#define SCL_PIN (17)

volatile float temperature = 0.0f;

void MAX30205_init_i2c() {
    // Initialize I2C0 at 125kHz for temperature sensor
    i2c_init(i2c0, 125000);
    gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(SDA_PIN);
    gpio_pull_up(SCL_PIN);
}

void MAX30205_check_address() {
    printf("Scanning I2C bus for MAX30205...\n");
    fflush(stdout);
    
    printf("   0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F\n");
    fflush(stdout);
    
    for (int addr = 0; addr < (1 << 7); ++addr) {
        if (addr % 16 == 0) {
            printf("%02x ", addr);
        }
        
        int ret;
        uint8_t rxdata;
        uint8_t txdata = 0;
        
        i2c_write_blocking(i2c0, addr, &txdata, 1, true);
        ret = i2c_read_blocking(i2c0, addr, &rxdata, 1, false);
        
        if (ret < 0) {
            printf(".");
        } else {
            printf("@");
        }
        
        printf(addr % 16 == 15 ? "\n" : " ");
        fflush(stdout);
    }
    
    printf("Done\n");
    fflush(stdout);
}

void read_temperature() {
    hw_clear_bits(&timer0_hw->intr, 1u << 0);  // Acknowledge timer interrupt
    
    int addr = 0x48;  // MAX30205 default I2C address
    uint8_t txdata = 0;  // Temperature register
    uint8_t buf[2];
    
    i2c_write_blocking(i2c0, addr, &txdata, 1, true);
    i2c_read_blocking(i2c0, addr, buf, 2, false);
    
    // Convert 16-bit temperature data
    uint16_t raw_data = (uint16_t)(buf[0] << 8 | buf[1]);
    int16_t signed_raw = (int16_t)raw_data;
    
    // Convert to Celsius (0.00390625 = 1/256, offset of 64.0°C)
    temperature = signed_raw * 0.00390625f + 64.0f;
    
    // Schedule next reading (250ms interval)
    uint64_t next_sample = timer0_hw->timerawl + 250000;
    timer0_hw->alarm[0] = (uint32_t)next_sample;
}

void MAX30205_init_timer() {
    hw_set_bits(&timer0_hw->inte, 1u << 0);  // Enable interrupt for timer0 alarm0
    irq_set_exclusive_handler(timer_hardware_alarm_get_irq_num(timer0_hw, 0), read_temperature);
    irq_set_enabled(timer_hardware_alarm_get_irq_num(timer0_hw, 0), true);
    
    // Schedule first reading in 1 second
    uint64_t first_sample = timer0_hw->timerawl + 1000000;
    timer0_hw->alarm[0] = (uint32_t)first_sample;
}

