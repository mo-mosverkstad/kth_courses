#include "sevenseg.h"
#include <stdint.h>

#define SEVENSEG ((volatile uint8_t *)SEVENSEG_BASE)

#define DISPLAY_COUNT 6
#define DISPLAY_STRIDE 0x10

// Written by: Philip and Mo
uint8_t sevenseg_char2mask(char ch) {
    if (ch >= '0' && ch <= '9')
        return SEVENSEG_HEX_DIGITS[ch - '0'];
    if (ch >= 'a' && ch <= 'z')
        return SEVENSEG_ALPHABET[ch - 'a'];
    if (ch >= 'A' && ch <= 'Z')
        return SEVENSEG_ALPHABET[ch - 'A'];
    return SEVSEG_BLANK;
}

// Written by: Philip and Mo
void sevenseg_set(uint8_t i, uint8_t mask) {
    SEVENSEG[i * DISPLAY_STRIDE] = ~mask;
}

// Written by: Philip
void sevenseg_clear(void) {
    for (int32_t i = 0; i < DISPLAY_COUNT; i++)
        sevenseg_set(i, SEVSEG_BLANK);
}

// Written by: Philip and Mo
void sevenseg_dec(uint32_t value) {
    for (int32_t i = 0; i < DISPLAY_COUNT; i++) {
        uint32_t digit = value % 10;
        value /= 10;
        if (value == 0 && digit == 0 && i != 0) {
            sevenseg_set(i, SEVSEG_BLANK);
        } else {
            sevenseg_set(i, SEVENSEG_HEX_DIGITS[digit]);
        }
    }
}

// Written by: Philip and Mo
void sevenseg_hex(uint32_t value) {
    uint8_t blank = 1;

    for (int32_t i = DISPLAY_COUNT - 1; i >= 0; i--) {
        uint8_t digit = (value >> (i * 4)) & 0x0F;
        uint32_t offset = i;

        if (blank && digit == 0 && i != 0) {
            sevenseg_set(offset, SEVSEG_BLANK);
        } else {
            sevenseg_set(offset, SEVENSEG_HEX_DIGITS[digit]);
            blank = 0;
        }
    }
}

// Written by: Philip and Mo
void sevenseg_str(char *string) {
    for (int32_t i = DISPLAY_COUNT - 1; i >= 0; i--) {
        if (*string != '\0') {
            sevenseg_set(i, sevenseg_char2mask(*string));
            string++;
        } else {
            sevenseg_set(i, SEVSEG_BLANK);
        }
    }
}
