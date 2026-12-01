# timetemplate.S
# Written 2015 by F Lundevall
# Ported 2024/06 by W Szczerek (from MIPS to RISC-V)
# Copyright abandonded - this file is in the public domain.

#############################################################
# PUSH / POP macros.                                        #
#                                                           #
# RARS and the GNU assembler (used for the DTEK-V board)    #
# use slightly different macro syntax. The file ships with  #
# the RARS-style block active, because Assignments 1-4 are  #
# done in RARS. When you port to the board in Assignment 5, #
# comment out the RARS block below and uncomment the DTEK   #
# block beneath it.                                         #
#############################################################
###################
# Macros for RARS #
###################
#.macro	PUSH (%reg)
#	addi	sp,sp,-4
#	sw	%reg,0(sp)
#.end_macro
#
#.macro	POP (%reg)
#	lw	%reg,0(sp)
#	addi	sp,sp,4
#.end_macro
###################
# Macros for DTEK #
###################
.macro	PUSH reg
	addi sp,sp,-4
	sw \reg,0(sp)
.endm

.macro	POP reg
	lw	\reg,0(sp)
	addi	sp,sp,4
.endm
#############################################################

	.data
	.align 2
mytime:	.word 	0x5957
timstr:	.asciz 	"text more text lots of text\0"
	.text
	# delay is declared global so the auto-grader's test harness (which
	# calls delay directly from a small labmain.S) can resolve the symbol.
	.globl timetemplate, tick, time2string, delay

# Function for displaying a string with a newline at the end	
display_string:	
	li a7,4
	ecall
	li a0, 10
	li a7,11
	ecall
	jr ra
	
timetemplate:
	la	a0, timstr
	jal     display_string
	
	# wait a little
	li	a0, 1000		# ms
	jal	delay
	
	# call tick
	la 	a0, mytime
	jal	tick
	
	# call your function time2string
	la	a0, timstr
	la	t0, mytime
	lw	a1, 0(t0)
	jal	time2string
	
	# go back and do it all again
	j	timetemplate

	
# tick: update time pointed to by $a0
tick:	lw	t0, 0(a0)	# get time
	addi	t0, t0, 1	# increase
	andi	t1, t0, 0xf	# check lowest digit
	sltiu	t2, t1, 0xa	# if digit < a, okay
	bnez	t2, tiend
	addi	t0, t0, 0x6	# adjust lowest digit
	
	andi	t1, t0, 0xf0	# check next digit
	sltiu	t2, t1, 0x60	# if digit < 6, okay
	bnez	t2, tiend
	addi	t0, t0, 0xa0	# adjust digit
	
	li	t3, 0xF
	slli	t3, t3, 0x8
	and	t1, t0, t3	# check minute digit
	addi	t3, x0, 0xA
	slli	t3, t3, 0x8
	slt	t2, t1, t3	# if digit < a, okay
	bnez	t2, tiend
	addi	t0, t0, 0x600	# adjust digit - this one's okay, it's lower than 0x7FF 
	
	li	t3, 0xF
	slli	t3, t3, 0xC
	and	t1, t0, t3	# check last digit
	addi	t3, x0, 0x6
	slli	t3, t3, 0xC
	slt	t2, t1, t3	# if digit < 6, okay
	bnez	t2, tiend
	
	li	t3, 0xA
	slli	t3, t3, 0xC
	add	t0, t0, t3	# adjust last digit
tiend:	sw	t0,0(a0)	# save updated result
	jr	ra		# return

#########################################################
# Place for your functions: time2string, hexasc, delay. #
#########################################################

# hexasc, a0: binary number (applies for least significant 4 bits) -> binary number in ASCII
hexasc:
	andi    a0, a0, 0xF       # Mask out anything beyond 4 bits
	li      t0, 10            # Only add letter offset for letters (>9)
	blt     a0, t0, nr_offset # ^
	addi    a0, a0, 0x7	   # Nudge to turn ASCII '9'+1 into ASCII 'A'
nr_offset:
	addi    a0, a0, 0x30      # Offset from 0 to ASCII '0'
	jr      ra

# time2string, a0: timstr address, a1: current time as NBCD (16 bits total, 4 per digit)
# timstr: [minute tens char][minute ones char][':' char][second tens char][second ones char]['\0' char]
time2string:
	PUSH    ra
	PUSH    s0
	PUSH    s1
	# Save a0 and a1 before calling other routines
	# we can trust sX registers since they're the called routine's responsibility to ensure persist (like we do above)
	addi    s0, a0, 0 # s0 = a0 (address)
	addi    s1, a1, 0 # s1 = 4 LSB of a1
	
	# Minute tens (shift 3 bytes = 12 bits)
	srli    a0, s1, 12
	jal     hexasc
	sb      a0, 0(s0)
	# Minute ones (shift 2 bytes = 8 bits)
	srli    a0, s1, 8
	jal     hexasc
	sb      a0, 1(s0)
	
	addi    a0, zero, 0x3A # ASCII ":"
	sb      a0, 2(s0)  
	
	# Second tens (shift 1 byte  = 4 bits)
	srli    a0, s1, 4
	jal     hexasc
	sb      a0, 3(s0)
	# Second ones (shift 0 bytes = 0 bits)
	srli    a0, s1, 0 
	jal     hexasc
	sb      a0, 4(s0)

	addi    a0, zero, 0x0 # NULL byte (terminate string)
	sb      a0, 5(s0)  
	
	POP     s1
	POP     s0
	POP     ra
	jr      ra
	
# Delay for assignment 4 (remove comment for assignment 4)
# delay, a0: milliseconds
delay:
	# noop delay for assignmet 3 (comment out for assignment 4)
	#jr      ra

	ble     a0, zero, delay_done     # skip loop if ms < 1
delay_ms_loop:                           # while start 
	addi    a0, a0, -1               # ms--
	li      t0, 4711
delay_cyc_loop:                          # for start (reversed since it is cleaner to count down than up)
	addi    t0, t0, -1               # i--
	bne     t0, zero, delay_cyc_loop # for end (loop if i != 0)
	bne     a0, zero, delay_ms_loop  # while end (loop if ms != 0)
delay_done:
	jr      ra
