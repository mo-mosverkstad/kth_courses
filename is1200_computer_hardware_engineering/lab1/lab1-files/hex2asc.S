  # hexmain.S
  # Written 2015-09-04 by F Lundevall
  # Copyright abandonded - this file is in the public domain.

	.text
	# Declare hexasc global too so it can be called from another file
	# (e.g. timetemplate.S, or the auto-grader's test harness).
	.globl hex2asc, hexasc

hex2asc:
	li	a0, 232		# test number (from 0 to 15)
	
	addi    sp,sp,-4
	sw      ra,0(sp)
	
	jal	hexasc		# call hexasc
	
	li	a7, 11	# write a0 to stdout
	ecall

	lw      ra,0(sp)
	addi    sp,sp,4
	jr      ra

  # You can write your own code for hexasc here
  #

hexasc:
	andi a0, a0, 0xF       # Mask out anything beyond 4 bits
	li   t0, 10            # Only add letter offset for letters (>9)
	blt  a0, t0, nr_offset # ^
	addi a0, a0, 0x7	   # Nudge to turn ASCII '9'+1 into ASCII 'A'
nr_offset:
	addi a0, a0, 0x30      # Offset from 0 to ASCII '0'
	jr   ra
