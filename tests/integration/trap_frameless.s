; A frame-less helper that divides by zero. With no PUSH R4 / MOV R4, SP there is
; no frame chain; the report scans above the interrupted SP and finds the return
; address CALL left behind.
.text
.global _start
_start:
  CALL g
  MOV R0, #0
  HLT
g:
  MOV R0, #1
  MOV R1, #0
  DIV R0, R1
  RET
