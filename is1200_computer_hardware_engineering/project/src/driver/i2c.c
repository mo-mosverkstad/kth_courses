/*
 * Custom software implementation of the I2C protocol.
 * For protocol information, see: https://www.nxp.com/docs/en/user-guide/UM10204.pdf
 */

#include "i2c.h"

#include "cpu.h"
#include "dtekv-lib.h"
#include "gpio.h"
#include <stdbool.h>
#include <stdint.h>

#define I2C_DELAY_US 5
#define I2C_TIMEOUT_CYCLES 3000000 // 100 ms @ 30 MHz

// GPIO wrapper functions
// Written by: Philip
static inline bool scl_release(const i2c_bus_s *bus) {
    // Release control
    gpio_set_dir(bus->scl_pin, GPIO_DIR_INPUT);
    // Accommodate clock stretching. Wait until SCL actually goes release.
    // For more information, see https://www.i2c-bus.org/clock-stretching/
    // We eventually time out, since otherwise we get stuck if the device is disconnected
#ifndef I2C_NO_STRETCH_TIMEOUT
    uint32_t start = cpu_get_cycle();
#endif
    while (!gpio_read(bus->scl_pin)) {
#ifndef I2C_NO_STRETCH_TIMEOUT
        if (cpu_get_cycle() - start > I2C_TIMEOUT_CYCLES) {
    #ifndef I2C_MUTE_STRETCH_TIMEOUT
            print("i2c SCL timeout (never went high)\n");
    #endif
            return false;
        }
#endif
    }
    return true;
}
// Written by: Philip
static inline void scl_low(const i2c_bus_s *bus) {
    // Push low
    gpio_write(bus->scl_pin, 0);
    // Take control
    gpio_set_dir(bus->scl_pin, GPIO_DIR_OUTPUT);
}
// Written by: Philip
static inline void sda_release(const i2c_bus_s *bus) {
    gpio_set_dir(bus->sda_pin, GPIO_DIR_INPUT);
}
// Written by: Philip
static inline void sda_low(const i2c_bus_s *bus) {
    gpio_write(bus->sda_pin, 0);
    gpio_set_dir(bus->sda_pin, GPIO_DIR_OUTPUT);
}
// Written by: Philip
static inline bool sda_read(const i2c_bus_s *bus) {
    return gpio_read(bus->sda_pin);
}

// Written by: Philip
bool i2c_init(const i2c_bus_s *bus) {
    sda_release(bus);
    return scl_release(bus);
}

// Written by: Philip
bool i2c_start(const i2c_bus_s *bus) {
    // A HIGH to LOW transition on the SDA line while SCL is HIGH defines a START condition
    // SCL must be high for the duration of the start condition
    if (!scl_release(bus))
        return false;
    // Ensure start high
    sda_release(bus);
    cpu_delay_us(I2C_DELAY_US); // Let it settle
    // high -> low while SCL high
    sda_low(bus);
    cpu_delay_us(I2C_DELAY_US); // Let it settle
    // SCL will be kept low now that we have established control over it
    scl_low(bus);
    cpu_delay_us(I2C_DELAY_US); // Let it settle
    return true;
}

// Written by: Philip
bool i2c_stop(const i2c_bus_s *bus) {
    // A LOW to HIGH transition on the SDA line while SCL is HIGH defines a STOP condition
    sda_low(bus);
    cpu_delay_us(I2C_DELAY_US);
    // Let go of SCL. We keep it released since we no longer control it
    if (!scl_release(bus))
        return false;
    cpu_delay_us(I2C_DELAY_US);
    // high -> low while SCL high
    sda_release(bus);
    cpu_delay_us(I2C_DELAY_US);
    return true;
}

// Written by: Philip
bool i2c_write_byte(const i2c_bus_s *bus, uint8_t byte) {
    for (int32_t i = 7; i >= 0; i--) {
        if ((byte >> i) & 1)
            sda_release(bus); // high = 1
        else
            sda_low(bus); // low = 0
        cpu_delay_us(I2C_DELAY_US);
        scl_release(bus);
        cpu_delay_us(I2C_DELAY_US);
        scl_low(bus);
    }
    sda_release(bus); // Release SDA in wait of ACK
    // Pulse SCL
    cpu_delay_us(I2C_DELAY_US);
    scl_release(bus);
    cpu_delay_us(I2C_DELAY_US);
    // Reciever should have decided ACK (low) or NACK (high) by now
    bool ack = !sda_read(bus);
    scl_low(bus);
    cpu_delay_us(I2C_DELAY_US);
    return ack;
}

// Written by: Philip
uint8_t i2c_read_byte(const i2c_bus_s *bus, bool ack) {
    uint8_t byte = 0;
    sda_release(bus);
    for (int32_t i = 7; i >= 0; i--) {
        cpu_delay_us(I2C_DELAY_US);
        scl_release(bus);
        cpu_delay_us(I2C_DELAY_US);
        if (sda_read(bus))
            byte |= (1 << i);
        scl_low(bus);
    }
    // Send ACK/NACK
    if (ack)
        sda_low(bus);
    else
        sda_release(bus);

    cpu_delay_us(I2C_DELAY_US);
    scl_release(bus);
    cpu_delay_us(I2C_DELAY_US);
    scl_low(bus);
    sda_release(bus);
    cpu_delay_us(I2C_DELAY_US);

    return byte;
}
