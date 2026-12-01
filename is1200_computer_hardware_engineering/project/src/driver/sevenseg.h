#ifndef SEVENSEG_H
#define SEVENSEG_H
#include <stdint.h>

#define SEVENSEG_BASE 0x04000050u

// Individual segments
#define SEVSEG_BAR0 (uint8_t)(1u << 0)
#define SEVSEG_BAR1 (uint8_t)(1u << 1)
#define SEVSEG_BAR2 (uint8_t)(1u << 2)
#define SEVSEG_BAR3 (uint8_t)(1u << 3)
#define SEVSEG_BAR4 (uint8_t)(1u << 4)
#define SEVSEG_BAR5 (uint8_t)(1u << 5)
#define SEVSEG_BAR6 (uint8_t)(1u << 6)
#define SEVSEG_DOT (uint8_t)(1u << 7)

#define SEVSEG_BLANK (uint8_t)0b00000000u

#define SEVSEG_C0 (uint8_t)0b00111111u
#define SEVSEG_C1 (uint8_t)0b00000110u
#define SEVSEG_C2 (uint8_t)0b01011011u
#define SEVSEG_C3 (uint8_t)0b01001111u
#define SEVSEG_C4 (uint8_t)0b01100110u
#define SEVSEG_C5 (uint8_t)0b01101101u
#define SEVSEG_C6 (uint8_t)0b01111101u
#define SEVSEG_C7 (uint8_t)0b00000111u
#define SEVSEG_C8 (uint8_t)0b01111111u
#define SEVSEG_C9 (uint8_t)0b01101111u
#define SEVSEG_CA (uint8_t)0b01110111u
#define SEVSEG_CB (uint8_t)0b01111100u
#define SEVSEG_CC (uint8_t)0b00111001u
#define SEVSEG_CD (uint8_t)0b01011110u
#define SEVSEG_CE (uint8_t)0b01111001u
#define SEVSEG_CF (uint8_t)0b01110001u

#define SEVSEG_CG (uint8_t)0b01101111u
#define SEVSEG_CH (uint8_t)0b01110110u
#define SEVSEG_CI (uint8_t)0b00000110u
#define SEVSEG_CJ (uint8_t)0b00001110u
#define SEVSEG_CK (uint8_t)0b01110000u
#define SEVSEG_CL (uint8_t)0b00111000u
#define SEVSEG_CM (uint8_t)0b00010101u
#define SEVSEG_CN (uint8_t)0b00110111u
#define SEVSEG_CO (uint8_t)0b00111111u
#define SEVSEG_CP (uint8_t)0b01110011u
#define SEVSEG_CQ (uint8_t)0b01100111u
#define SEVSEG_CR (uint8_t)0b00110001u
#define SEVSEG_CS (uint8_t)0b01101101u
#define SEVSEG_CT (uint8_t)0b01111000u
#define SEVSEG_CU (uint8_t)0b00111110u
#define SEVSEG_CV (uint8_t)0b00011100u
#define SEVSEG_CW (uint8_t)0b00101010u
#define SEVSEG_CX (uint8_t)0b01110110u
#define SEVSEG_CY (uint8_t)0b01101110u
#define SEVSEG_CZ (uint8_t)0b01011011u

// map index to hexadecimal character representation
static const uint8_t SEVENSEG_HEX_DIGITS[16] = {
    SEVSEG_C0, SEVSEG_C1, SEVSEG_C2, SEVSEG_C3, SEVSEG_C4, SEVSEG_C5,
    SEVSEG_C6, SEVSEG_C7, SEVSEG_C8, SEVSEG_C9, SEVSEG_CA, SEVSEG_CB,
    SEVSEG_CC, SEVSEG_CD, SEVSEG_CE, SEVSEG_CF
};
static const uint8_t SEVENSEG_ALPHABET[] = {
    SEVSEG_CA, SEVSEG_CB, SEVSEG_CC, SEVSEG_CD, SEVSEG_CE, SEVSEG_CF, SEVSEG_CG,
    SEVSEG_CH, SEVSEG_CI, SEVSEG_CJ, SEVSEG_CK, SEVSEG_CL, SEVSEG_CM, SEVSEG_CN,
    SEVSEG_CO, SEVSEG_CP, SEVSEG_CQ, SEVSEG_CR, SEVSEG_CS, SEVSEG_CT, SEVSEG_CU,
    SEVSEG_CV, SEVSEG_CW, SEVSEG_CX, SEVSEG_CY, SEVSEG_CZ
};

uint8_t sevenseg_char2mask(char ch);
void sevenseg_set(uint8_t i, uint8_t mask);
void sevenseg_clear(void);

void sevenseg_dec(uint32_t value);
void sevenseg_hex(uint32_t value);
void sevenseg_str(char *string);

#endif
