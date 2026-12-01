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
extern void enable_interrupt(void);

static const unsigned char SEVENSEG_DIGITS[16] = {
  0b11000000u, 0b11111001u, 0b10100100u, 0b10110000u,
  0b10011001u, 0b10010010u, 0b10000010u, 0b11111000u,
  0b10000000u, 0b10010000u, 0b10001000u, 0b10000011u,
  0b11000110u, 0b10100001u, 0b10000110u, 0b10001110u
};

int prime = 1234567;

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
    //              interrupt|continous|start timer
    timer->control = CT_ITO  | CT_CONT | CT_START;
    // Enable timer IRQ interrupts
    enable_interrupt();
}

/* Below is the function that will be called when an interrupt is triggered. */
void handle_interrupt(unsigned cause) {
  switch (cause) {
    case 16: { // 16 = timer
      timer->status = 0; // clear TO bit, which drops the interrupt request
      timeoutcount++;
      if (timeoutcount >= 10){
        timeoutcount = 0;
        for (int dig = 0; dig < 6; dig++) {
          set_displays(dig, (mytime >> 4*dig) & 0xf);
        }
        tick(&mytime);
      }
    } break;
    default: {
    } break;
  }
}

int main() {
  labinit();
  while (1) {
    print("Prime: ");
    prime = nextprime(prime);
    print_dec(prime);
    print("\n");
  }
}
