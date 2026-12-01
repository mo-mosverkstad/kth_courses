#ifndef I2C_H
#define I2C_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t scl_pin;
    uint8_t sda_pin;
} i2c_bus_s;

// Initializes the GPIO lines used for I2C
bool i2c_init(const i2c_bus_s *bus);
// Sends a START condition
bool i2c_start(const i2c_bus_s *bus);
// Sends a STOP condition
bool i2c_stop(const i2c_bus_s *bus);
// Sends an 8-bit byte and returns recieved ACK
bool i2c_write_byte(const i2c_bus_s *bus, uint8_t byte);
// Recieves an 8-bit byte and responds ACK
uint8_t i2c_read_byte(const i2c_bus_s *bus, bool ack);

#endif
