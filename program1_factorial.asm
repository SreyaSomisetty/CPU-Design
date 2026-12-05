; Program 3: 5! = 120  -- written in SAP-8 assembly (final R0-R3 ISA)
; R0 = n, R1 = result.  Result stored at RAM[0x42].
;
; addr  bytes      assembly           meaning
  00:   01 00 05   LDI  R0, 5        ; n = 5
  03:   01 01 01   LDI  R1, 1        ; result = 1
loop:
  06:   07 10      MUL  R1, R0       ; result = result * n
  08:   09 00      DEC  R0           ; n = n - 1   (sets Z)
  0A:   0C 06      JNZ  loop         ; repeat while n != 0
  0C:   03 01 42   STR  R1, 0x42     ; RAM[0x42] = result
  0F:   FF         HLT               ; stop: RAM[0x42] = 120 (0x78)
