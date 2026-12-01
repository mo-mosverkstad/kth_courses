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
extern int nextprime(int);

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

typedef struct {
  volatile unsigned int status;
  volatile unsigned int control;
  volatile unsigned int period_l;
  volatile unsigned int period_h;
  volatile unsigned int snap_l;
  volatile unsigned int snap_h;
} timer_t;
volatile timer_t *timer = (timer_t *)0x04000020;

#define CT_TO    0b01   // Timeout bit set to 1 when timer reaches 0
#define CT_RUN   0b10   // 1 when the timer is running, 0 if not (readonly)

#define CT_ITO   0b0001 // if we should interupt when timed out
#define CT_CONT  0b0010 // continuous
#define CT_START 0b0100 // starts the timer
#define CT_STOP  0b1000 // stops the timer

int timeoutcount = 0;

void labinit(void)
{
    // 30 MHz clock = trigger every 3M cycles
    // actual period is one cycle more than the value stored because the counter is 0 for a cycle
    unsigned int period = 3000000u - 1u;
    timeoutcount = 0;

    // Clear to default
    timer->control = CT_STOP; // Stop timer first
    timer->status  = 0;       // Clear any timeout event

    // Set timer period
    timer->period_l = period & 0xffffu;
    timer->period_h = (period >> 16) & 0xffffu;
    //              continous|start timer
    timer->control = CT_CONT | CT_START;
}

void display_time(int *mytime) {
  for (int dig = 0; dig < 6; dig++) {
    set_displays(dig, (*mytime >> 4*dig) & 0xf);
  }
}

/* Your code goes into main as well as any needed functions. */
int main() {
  labinit();

  // Enter a forever loop
  while (1) {
    if (timer->status & CT_TO) {
      timer->status = 0; // Reset
      timeoutcount++;    
      if (timeoutcount >= 10) {
        timeoutcount = 0;
        display_time(&mytime);
        time2string( textstring, mytime ); // Converts mytime to string
        display_string( textstring );      // Print out the string 'textstring'
        //delay( 1000 );                     // Delays 1 sec (adjust this value)
        tick( &mytime );                   // Ticks the clock once
      }
    }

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
    display_time(&mytime);
  }
}
