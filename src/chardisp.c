#include "chardisp.h"

#include "hardware/spi.h"
#include "pico/stdlib.h"

// SPI pins for character display (Proton board lab kit configuration)
const int SPI_DISP_SCK = 18;
const int SPI_DISP_TX  = 19;
const int SPI_DISP_CSn = 17;

void init_chardisp_pins() {
    spi_inst_t *spi = spi0;
    
    gpio_set_function(SPI_DISP_SCK, GPIO_FUNC_SPI);
    gpio_set_function(SPI_DISP_TX,  GPIO_FUNC_SPI);
    gpio_set_function(SPI_DISP_CSn, GPIO_FUNC_SPI);
    
    spi_init(spi, 10000);  // Slow clock for character display
    spi_set_format(spi, 9, 0, 0, SPI_MSB_FIRST);  // 9-bit frames
}

static void send_cmd(uint8_t value) {
    spi_inst_t *spi = spi0;
    uint16_t frame = (0 << 8) | value;  // Command bit = 0
    spi_write16_blocking(spi, &frame, 1);
    sleep_us(40);  // LCD command delay
}

static void send_data(uint8_t value) {
    spi_inst_t *spi = spi0;
    uint16_t frame = (1 << 8) | value;  // Data bit = 1
    spi_write16_blocking(spi, &frame, 1);
    sleep_us(40);  // LCD data delay
}

void cd_init() {
    sleep_ms(20);  // Initial delay for LCD power stabilization
    
    send_cmd(0x38);  // Function set: 8-bit, 2-line, 5x8 font
    send_cmd(0x0C);  // Display control: display on, cursor off, blink off
    send_cmd(0x01);  // Clear display
    sleep_ms(2);     // Clear command delay
    send_cmd(0x06);  // Entry mode: increment cursor, no shift
}

void cd_display1(const char *s) {
    send_cmd(0x80);  // Move cursor to first line (DDRAM address 0x00)
    for (int i = 0; i < 16 && s[i]; i++) {
        send_data(s[i]);
    }
}

void cd_display2(const char *s) {
    send_cmd(0xC0);  // Move cursor to second line (DDRAM address 0x40)
    for (int i = 0; i < 16 && s[i]; i++) {
        send_data(s[i]);
    }
}

