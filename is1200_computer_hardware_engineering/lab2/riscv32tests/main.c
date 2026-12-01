/* main.c

   This file written 2015 by F Lundevall, David Broman and Artur Podobas

   Latest update 2024-07-27 by Artur Podobas

   For copyright and licensing, see file COPYING */

extern void print(const char*);
extern void print_dec(unsigned int);
extern void print_hex32 ( unsigned int x);

void handle_interrupt(void) {}

void print_word (const char *str, void *ptr)
{
  print(str);
  print(" : address=");
  print_hex32((unsigned int) ptr);
  print(" : value=");
  print_dec(*((unsigned int*)ptr));
  print("\n");
}

void print_byte (const char *str, char *ptr)
{
  print(str);
  print(" : address=");
  print_hex32((unsigned int) ptr);
  print(" : value=");
  print_dec(*((unsigned char*)ptr));
  print("\n");
}


/*
================================================
===== RISC-V Boot-Up Process Now Complete ======
================================================
AM1:  gv    : address=0x00000AA8 : value=4
AM2:  in    : address=0x00000AA4 : value=3
AM3:  fun   : address=0x00000174 : value=4261478675
AM4:  main  : address=0x000002D4 : value=4227924243
AM5:  p     : address=0x00100BF0 : value=1051628
AM6:  m     : address=0x00100BEC : value=7
AM7:  p     : address=0x00100BF0 : value=1051628
AM8:  m     : address=0x00100BEC : value=8
AM9:  p     : address=0x00100BF0 : value=1051640
AM10: cs[0] : address=0x00100BF8 : value=66
AM11: cs[1] : address=0x00100BF9 : value=111
AM12: cs[2] : address=0x00100BFA : value=110
AM13: cs[3] : address=0x00100BFB : value=106
AM14: cs[0] : address=0x00100BF8 : value=205
AM15: cs[1] : address=0x00100BF9 : value=171
AM16: cs[2] : address=0x00100BFA : value=52
AM17: cs[3] : address=0x00100BFB : value=18
AF1:  param : address=0x00100BF4 : value=9
AM18: m     : address=0x00100BEC : value=8
AM19: gv    : address=0x00000AA8 : value=9
*/

/*
Q: Why does gv increment but not m?
A: C functions are pass by value. 
  Changing `param` does not change the value passed in. 
  `gv` was accessed explicitly from the global scope

Q: What is the size of the character pointer `cp`?
A: A pointer is always 32 bits on 32-bit RISC-V 

Q: Explain how a C string is laid out in memory. Why does `cs` have 9 bytes?
A: C strings are a continous array of character values ending with a NULL.
  'B', 'o', 'n', 'j', 'o', 'u', 'r', '!', NULL
  is 9 bytes.

Q: What addresses are `fun` and `main` at? Which sections are they in? What kind of memory are they stored in? What is the meaning of the data that these symbols point to?
A: `fun` has the address `0x00000174`.
  `main` has the address `0x000002D4`.
  They are in the text section, where code is located.
  On the DTEK-V board this is read-only (ish) memory.
  The function values corespond to the encoding of their first instruction.

Q: Which addresses are the variables `in` and `gv` located at?
A: `in` at `0x00000AA8` and `gv` at `0x00000AA4`

Q: Where are the local variables `p` and `m` allocated? Which memory section? Why are the address numbers so much larger than for `in` and `gv`?
A: They are stored on the stack.
  Addresses are high since the stack starts far up in memory and grows downwards,
  while globals like `in` and `gv` are stored in the data section which is near the bottom.

Q: At AM5 and at AM7: What is the address and value of pointer `p`, and what value does it point to?
A: AM5: The address of `p` is `0x00100BF0`. Its value is the address of `m` (`0x00100BEC`), which itself has the value: 7
   AM7: The address of `p` is `0x00100BF0`. Its value is the address of `m` (`0x00100BEC`), which itself has the value: 8

Q: is the riSC-V processor big- or little-endian based on AM14 and AM17?
A: Little-endian. 
  After writing 32-bit 0x1234abcd, the first index of `cs`, which has the lowet address, has the largest value (`0xcd`)
*/

int gv; /* Global variable. */
int in = 3; /* Global variable, initialized to 3. */

void fun(int param)
{
  param++;
  print_word( "AF1: param", &param );
  gv = param; /* Change the value of a global variable. */
}

/* This is the main function */
int main()
{
  /* Local variables. */
  int m;
  int * p; /* Declare p as pointer, so that p can hold an address. */
  char cs[ 9 ] = "Bonjour!";
  char * cp = cs; /* Declare cp as pointer, initialise cp to point to cs */
                                                                                                                                                                                             
  /* Do some calculation. */                                                                                                                                                                
  gv = 4;                                                                                                                                                                                    
  m = gv + in;
  
  /* Check the addresses and values of some variables and stuff */                                                                                                                           
  print_word( "AM1: gv", &gv );                                                                                                                                                                
  print_word( "AM2: in", &in );
  print_word( "AM3: fun", &fun );
  print_word( "AM4: main", &main );

  p = &m;

  /* Check p and m */
  print_word( "AM5: p", &p );
  print_word( "AM6: m", &m );

  /* Change *p */

  *p = *p + 1;

  /* Check p and m */
  print_word( "AM7: p", &p );
  print_word( "AM8: m", &m );

  p = (int*)cp;   /* Casting a char pointer to an integer pointer */

  print_word( "AM9: p", &p );

  print_byte( "AM10: cs[0]", &cs[0] );
  print_byte( "AM11: cs[1]", &cs[1] );
  print_byte( "AM12: cs[2]", &cs[2] );
  print_byte( "AM13: cs[3]", &cs[3] );

  *p = 0x1234abcd; /* It starts to get interesting... */

  print_byte( "AM14: cs[0]", &cs[0] );
  print_byte( "AM15: cs[1]", &cs[1] ); 
  print_byte( "AM16: cs[2]", &cs[2] );
  print_byte( "AM17: cs[3]", &cs[3] );

  fun(m);

  /* Re-check the addresses and values of m and gv */
  print_word( "AM18: m", &m );
  print_word( "AM19: gv", &gv );

}
