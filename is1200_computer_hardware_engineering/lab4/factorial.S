addi t0, zero, 3
addi t2, zero, 1

outer_loop:
addi t1, zero, 1
beq t0, t1, done # t0 == 1 -> done
beq t0, zero, done # t0 == 0 -> done

addi t1, zero, 0 # t1 = 0

inner_loop:
beq t2, zero, inner_done # t2 == 0 -> inner_done
add t1, t1, t0 # t1 = t1 + t0
addi t2, t2, -1 # t2 = t2 - 1
beq zero, zero, inner_loop

inner_done:
add t2, zero, t1
addi t0, t0, -1
beq zero, zero, outer_loop

done:
beq zero, zero, done
