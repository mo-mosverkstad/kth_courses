/* main.c

   This file written 2024 by Artur Podobas and Pedro Antunes

   For copyright and licensing, see file COPYING */


/* Below functions are external and found in other files. */
extern void print(const char*);
extern void print_dec(unsigned int);
extern void display_string(char*);
extern void time2string(char*,int);
extern void tick(int*);
extern void delay(int);
extern int nextprime( int );

static const unsigned char SEVENSEG_DIGITS[16] = {
  0b11000000u, 0b11111001u, 0b10100100u, 0b10110000u,
  0b10011001u, 0b10010010u, 0b10000010u, 0b11111000u,
  0b10000000u, 0b10010000u, 0b10001000u, 0b10000011u,
  0b11000110u, 0b10100001u, 0b10000110u, 0b10001110u
};

int mytime = 0x5957;
char textstring[] = "text, more text, and even more text!";

void set_leds(int led_mask) {
  volatile int *ptr = (volatile int*)0x04000000;
  *ptr = led_mask;
}

void set_displays(int display_number, int value) {
  volatile unsigned char *ptr = (volatile unsigned char*)0x04000050;
  ptr += 0x10 * display_number;
  *ptr = SEVENSEG_DIGITS[value & 0xf];
}

int get_sw() {
  volatile int *ptr = (volatile int*)0x04000010;
  return *ptr & 0b1111111111;
}

int get_btn() {
  volatile int *ptr = (volatile int*)0x040000d0;
  return *ptr & 0b1;
}

/* Below is the function that will be called when an interrupt is triggered. */
void handle_interrupt(unsigned cause) 
{}

/* Your code goes into main as well as any needed functions. */
int main() {
  // Clear everything
  set_leds(0);
  for (int dig = 0; dig < 6; dig++)
    set_displays(dig, 0);

  // Start sequence
  for (int led_mask = 0; led_mask <= 0b1111; led_mask++) {
    delay( 1000 );
    set_leds(led_mask);
    set_displays(0, led_mask % 10);
    set_displays(1, led_mask / 10);
  }

  // Enter a forever loop
  while (1) {
    // Hours are displayed wrongly as hex, but that is the fault of the provided `tick()` function and not our problem
    for (int dig = 0; dig < 6; dig++) {
      set_displays(dig, (mytime >> 4*dig) & 0xf);
    }

    time2string( textstring, mytime ); // Converts mytime to string
    display_string( textstring );      // Print out the string 'textstring'
    delay( 1000 );                     // Delays 1 sec (adjust this value)
    tick( &mytime );                   // Ticks the clock once

    int btn_pressed = get_btn();
    int switch_values = get_sw();

    int exit_bits = btn_pressed ? (switch_values >> 6 & 0b11) : 0; // either switch 7 and 8
    if (exit_bits != 0b00) return 0;

    int control_bits = btn_pressed ? (switch_values >> 8 & 0b11) : 0;
    if (control_bits == 0b00) continue;

    int value = switch_values & 0x3f; // 6 rightmost
    int ones = value % 10;
    int tens = value / 10;
    switch (control_bits) {
      case 0b01: { // Modify seconds
        if (value >= 60){
          tens = 5;
          ones = 9;
        }
        mytime &= 0xffff00;
        mytime |= ((tens) << 4) | (ones % 10);
      } break;
      case 0b10: { // Modify minutes
        if (value >= 60){
          tens = 5;
          ones = 9;
        }
        mytime &= 0xff00ff;
        mytime |= ((tens) << 12) | ((ones % 10) << 8);
      } break;
      case 0b11: { // Modify hours
        if (value >= 24){
          tens = 2;
          ones = 3;
        }
        mytime &= 0x00ffff;
        mytime |= ((tens) << 20) | ((ones % 10) << 16);
      } break;
    }
  }
}
