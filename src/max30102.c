#include "MAX30102.h"

#include <stdbool.h>
#include <stdint.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/irq.h"
#include "hardware/timer.h"

const int I2C_SDA = 32;
const int I2C_SCL = 33; 
const uint8_t SENSOR_ADDRESS = 0x57;

uint32_t sample = 0;
volatile uint32_t heart_rate = 0;

// PBA (Pulse Beat Algorithm) variables
static int16_t IR_AC_Max = 20;
static int16_t IR_AC_Min = -20;
static int16_t IR_AC_Signal_Current = 0;
static int16_t IR_AC_Signal_Previous = 0;
static int16_t IR_AC_Signal_min = 0;
static int16_t IR_AC_Signal_max = 0;
static int16_t IR_Average_Estimated = 0;
static int16_t positiveEdge = 0;
static int16_t negativeEdge = 0;
static int32_t ir_avg_reg = 0;
static int16_t cbuf[32] = {0};
static uint8_t offset = 0;

static const uint16_t FIRCoeffs[12] = {
    172, 321, 579, 927, 1360, 1858, 2390, 2916, 3391, 3768, 4012, 4096
};

// Determines the DC component so it can be subtracted from the sample
static int16_t averageDCEstimator(int32_t *p, int32_t x) {
    *p += (((x << 15) - *p) >> 4);
    return (*p >> 15);
}

static int32_t mul16(int16_t x, int16_t y) {
    return ((int32_t)x * (int32_t)y);
}

static int16_t lowPassFIRFilter(int16_t din) {
    cbuf[offset] = din;
    int32_t z = mul16(FIRCoeffs[11], cbuf[(offset - 11) & 0x1F]);
    
    // Convolution
    for (uint8_t i = 0; i < 11; i++) {
        z += mul16(FIRCoeffs[i], cbuf[(offset - i) & 0x1F] + cbuf[(offset - 22 + i) & 0x1F]);
    }
    
    offset = (offset + 1) & 0x1F;
    return (int16_t)(z >> 15);
}

// Returns true if a heartbeat is detected using zero-crossing detection
static bool checkForBeat(int32_t sample) {
    bool beatDetected = false;
    IR_AC_Signal_Previous = IR_AC_Signal_Current;
    
    IR_Average_Estimated = averageDCEstimator(&ir_avg_reg, sample);
    IR_AC_Signal_Current = lowPassFIRFilter(sample - IR_Average_Estimated);
    
    // Positive zero crossing
    if ((IR_AC_Signal_Previous < 0) && (IR_AC_Signal_Current >= 0)) {
        IR_AC_Max = IR_AC_Signal_max;
        IR_AC_Min = IR_AC_Signal_min;
        positiveEdge = 1;
        negativeEdge = 0;
        IR_AC_Signal_max = 0;
        
        // Validate pulse amplitude
        if ((IR_AC_Max - IR_AC_Min) > 20 && (IR_AC_Max - IR_AC_Min) < 1000) {
            beatDetected = true;
        }
    }
    
    // Negative zero crossing
    if ((IR_AC_Signal_Previous > 0) && (IR_AC_Signal_Current <= 0)) {
        positiveEdge = 0;
        negativeEdge = 1;
        IR_AC_Signal_min = 0;
    }
    
    // Track max in positive cycle
    if (positiveEdge && IR_AC_Signal_Current > IR_AC_Signal_Previous) {
        IR_AC_Signal_max = IR_AC_Signal_Current;
    }
    
    // Track min in negative cycle
    if (negativeEdge && IR_AC_Signal_Current < IR_AC_Signal_Previous) {
        IR_AC_Signal_min = IR_AC_Signal_Current;
    }
    
    return beatDetected;
}

void init_i2c() {
    i2c_init(i2c0, 400 * 1000); 
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);
}

void max30102_init() {
    init_i2c();
    
    // FIFO configuration: sample averaging = 4, FIFO rollover enabled
    uint8_t fifo_cfg[] = {0x08, 0x04};
    i2c_write_blocking(i2c0, SENSOR_ADDRESS, fifo_cfg, 2, false);
    
    // Mode configuration: SpO2 mode
    uint8_t mode_cfg[] = {0x09, 0x02};
    i2c_write_blocking(i2c0, SENSOR_ADDRESS, mode_cfg, 2, false);
    
    // SpO2 configuration: LED pulse width = 411us, sample rate = 100Hz
    uint8_t spo2_cfg[] = {0x0A, 0x27};
    i2c_write_blocking(i2c0, SENSOR_ADDRESS, spo2_cfg, 2, false);
    
    // LED configuration: Red LED = 0x24, IR LED = 0x24
    uint8_t led_cfg[] = {0x0C, 0x24};
    i2c_write_blocking(i2c0, SENSOR_ADDRESS, led_cfg, 2, false);
}

static uint64_t last_peak = 0;
static uint64_t total_bpm_sum = 0;
static uint32_t total_beats = 0;

void max30102_read_red() {
    hw_clear_bits(&timer1_hw->intr, 1u << 0);
    
    uint8_t reg = 0x07;  // FIFO_DATA register
    uint8_t raw[3];
    
    i2c_write_blocking(i2c0, SENSOR_ADDRESS, &reg, 1, true);
    i2c_read_blocking(i2c0, SENSOR_ADDRESS, raw, 3, false);
    
    // Read 18-bit red LED value
    sample = ((raw[0] << 16) | (raw[1] << 8) | raw[2]) & 0x3FFFF;
    
    if (checkForBeat(sample)) {
        uint64_t now = time_us_64();
        
        if (last_peak != 0) {
            double dt = (now - last_peak) / 1e6;  // Convert to seconds
            double bpm = 60.0 / dt;
            
            // Running average calculation
            total_bpm_sum += bpm;
            total_beats++;
            
            heart_rate = (uint32_t)(total_bpm_sum / total_beats);
        }
        
        last_peak = now;
    }
    
    // Reset if finger removed (low signal indicates no contact)
    if (sample < 10000) {
        total_bpm_sum = 0;
        total_beats = 0;
        heart_rate = 0;
    }
    
    // Schedule next interrupt for ~66.7Hz sampling (15ms interval)
    timer1_hw->alarm[0] = (uint32_t)timer1_hw->timerawl + 15000;
}

void timer_irq() {
    hw_set_bits(&timer1_hw->inte, 1u << 0);
    irq_set_exclusive_handler(timer_hardware_alarm_get_irq_num(timer1_hw, 0), max30102_read_red);
    irq_set_enabled(timer_hardware_alarm_get_irq_num(timer1_hw, 0), true);
    timer1_hw->alarm[0] = (uint32_t)timer1_hw->timerawl + 15000;
}

