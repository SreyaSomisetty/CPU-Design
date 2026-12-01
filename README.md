# SAP-8 — Simple 8-bit CPU Simulator (CMPE-220 CPU Design Project)

**Team:** Sreya · Lavya · Manasa

A software simulator of a CPU of our own design, written in **C**. No library
functions are used except `printf` for output. Instructions and data are loaded
manually into RAM, then executed through a Fetch-Decode-Execute cycle. After
every instruction the full CPU state (SPR, GPR, ALU) and the RAM block are
printed in binary, hex and ASCII.

---

## Build

Requires a C compiler (`cc` / `gcc` / `clang`). No third-party libraries needed.

```sh
cc -std=c99 -Wall -Wextra -o sap8 sap8.c main.c
```

## Run

```sh
./sap8
```

Output order:
1. Instruction-encoding table (mnemonic, binary opcode, hex opcode, bytes, operation).
2. **Program 1 – Add two numbers** (`7 + 5 = 12`), CPU + RAM shown after every instruction.
3. **Program 2 – Multiply two numbers** (`6 * 7 = 42`), shown the same way.
4. **Program 3 – Exponent** (`2^4 = 16`), written first in C then hand-translated to SAP-8 assembly.

To see just the final results without the full trace:

```sh
./sap8 | grep "^>>>"
```

Expected output:

```
>>> result RAM[0x40] = 12
>>> result RAM[0x41] = 42
>>> result RAM[0x42] = 16
```

---

## Files

| File | Owner | Description |
|------|-------|-------------|
| `sap8.c` | Sreya (Part A) | CPU: registers, RAM, ALU, FDE cycle, ISA table, trace/print logic |
| `main.c` | Sreya / Manasa | Loads and runs all three programs; Program 3 added by Manasa (Part C) |
| `prog2_power.c` | Manasa (Part C) | `2^4 = 16` written in C (the original C source for Program 3) |
| `program1_factorial.asm` | Lavya (Part B) | `5! = 120` written directly in SAP-8 assembly |
| `recursive_factorial.c` | Lavya (Part B) | Recursive factorial in C |
| `program_layout_execution.md` | Lavya (Part B) | Program layout, stack trace and execution walkthrough |
| `cpu_diagram.svg` / `.png` | Sreya (Part A) | CPU block diagram |
| `CPU-Design.pdf` | Lavya (Part B) | Handwritten CPU design diagram |
| `TASKS.md` | team | Task division |
| `README.md` | team | This file |

---

## CPU model

| Property | Value |
|----------|-------|
| Data path | 8-bit (arithmetic wraps mod 256) |
| RAM | 256 bytes, `0x00`–`0xFF` (code `0x00`–`0x3F`, data `0x40`–`0xFF`) |
| GPR | `R0 R1 R2 R3` (general purpose, 8-bit each) |
| SPR | `PC` (program counter), `IR` (instruction register), `Z` (zero flag) |
| ALU | displays last operation, operands and result |
| Instruction format | 1–3 bytes: opcode, then register / immediate / address bytes |

## Instruction set

| Mnemonic | Opcode | Bytes | Operation |
|----------|--------|-------|-----------|
| `NOP` | `0x00` | 1 | no operation |
| `LDI Rd, i` | `0x01` | 3 | `Rd <- immediate` |
| `LDR Rd, a` | `0x02` | 3 | `Rd <- RAM[addr]` |
| `STR Rd, a` | `0x03` | 3 | `RAM[addr] <- Rd` |
| `MOV Rd, Rs` | `0x04` | 2 | `Rd <- Rs` |
| `ADD Rd, Rs` | `0x05` | 2 | `Rd <- Rd + Rs` |
| `SUB Rd, Rs` | `0x06` | 2 | `Rd <- Rd - Rs` |
| `MUL Rd, Rs` | `0x07` | 2 | `Rd <- Rd * Rs` |
| `INC Rd` | `0x08` | 2 | `Rd <- Rd + 1` |
| `DEC Rd` | `0x09` | 2 | `Rd <- Rd - 1` |
| `JMP a` | `0x0A` | 2 | `PC <- addr` |
| `JZ a` | `0x0B` | 2 | if `Z==1`: `PC <- addr` |
| `JNZ a` | `0x0C` | 2 | if `Z==0`: `PC <- addr` |
| `HLT` | `0xFF` | 1 | halt |

Register-pair operand byte = `(Rd << 4) | Rs`. Registers are numbered 0–3.

---

## Programs

### Program 1 — Add (direct assembly)
```
LDI R0, 7   ; R0 = 7
LDI R1, 5   ; R1 = 5
ADD R0, R1  ; R0 = 7 + 5 = 12
STR R0,0x40 ; RAM[0x40] = 12
HLT
```

### Program 2 — Multiply (direct assembly)
```
LDI R0, 6   ; R0 = 6
LDI R1, 7   ; R1 = 7
MUL R0, R1  ; R0 = 6 * 7 = 42
STR R0,0x41 ; RAM[0x41] = 42
HLT
```

### Program 3 — Exponent 2^4 (C translated to SAP-8 assembly)

C source (`prog2_power.c`):
```c
unsigned char base = 2, expo = 4, result = 1;
while (expo != 0) {
    result = result * base;
    expo   = expo - 1;
}
// result stored at RAM[0x42]
```

Hand translation to SAP-8:
```
00: LDI R0, 1      ; result = 1
03: LDI R1, 2      ; base   = 2
06: LDI R2, 4      ; expo   = 4
09: JZ  0x11       ; while (expo != 0) — exit when Z==1
0B: MUL R0, R1     ; result = result * base
0D: DEC R2         ; expo = expo - 1  (sets Z)
0F: JMP 0x09       ; loop back to test
11: STR R0, 0x42   ; RAM[0x42] = result
14: HLT
```
Result: `RAM[0x42] = 16 (0x10)` after 22 steps.

---

## Reading the output

- **CPU STATE** shows `SPR` (PC, IR, Z), `GPR` (R0–R3) and `ALU` (last operation + operands + result).
- Each value is printed in binary (`0001 0000`) and hex (`0x10`).
- **RAM** rows are 8 bytes wide: hex, then binary, then ASCII.
- `PC` shown is the value *after* the fetch (i.e. the next byte to fetch).

---

## Team contributions

| Member | Part | Contribution |
|--------|------|-------------|
| Sreya | A | CPU design: ISA, simulator (`sap8.c`), block diagram, Programs 1 & 2 in `main.c` |
| Lavya | B | Program 1 factorial in assembly, recursive factorial in C, program layout doc, handwritten diagram |
| Manasa | C | Program 3: `2^4` in C (`prog2_power.c`) and its hand-translation to SAP-8 (`main.c`) |
