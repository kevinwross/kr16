; A framed function that divides by zero: the CPU takes vector 2, no handler is
; installed, and the VM stops with the fault report. `f` establishes a frame, so
; the report walks R4 to _start.
.text
.global _start
_start:
  CALL f
  MOV R0, #0
  HLT
f:
  PUSH R4
  MOV R4, SP
  MOV R0, #1
  MOV R1, #0
  DIV R0, R1
  MOV SP, R4
  POP R4
  RET
