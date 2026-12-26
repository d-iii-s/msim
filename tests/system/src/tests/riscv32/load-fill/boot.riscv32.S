# Print 7 in a loop. The code differs from program2 only in the second
# instruction, which computes 6 + 1.
_start:
    li a0, 6
    addi a0, a0, 1
    addi a0, a0, 48
    li s2, 0x20000000
    sw a0, 0(s2)
    j _start
