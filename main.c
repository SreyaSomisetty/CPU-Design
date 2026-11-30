/* ============================================================================
 * main.c  --  SAP-8 demo driver                             CMPE-220 CPU Design
 * ----------------------------------------------------------------------------
 * Loads two sample programs MANUALLY into RAM (as raw opcode/operand bytes)
 * and runs each through the Fetch-Decode-Execute cycle, printing the full
 * CPU state and RAM contents after every instruction.
 *
 * Each program is first written in plain C (shown in the comment block), then
 * hand-translated into SAP-8 machine code (the byte arrays below). The binary
 * form of every byte is visible in the RAM dump when the program runs.
 * ========================================================================== */

int printf(const char *fmt, ...);

/* ---- state & functions defined in sap8.c -------------------------------- */
#define RAM_SIZE 256
extern unsigned char RAM[RAM_SIZE];
extern unsigned char R[4];
void  reset(void);
void  print_isa(void);
void  run_trace(const char *title, int win_start, int win_end);

/* Opcodes (kept in sync with sap8.c) */
#define OP_LDI 0x01
#define OP_STR 0x03
#define OP_ADD 0x05
#define OP_MUL 0x07
#define OP_HLT 0xFF

/* Helper: load an array of bytes into RAM starting at a given address. */
void load(int addr, const unsigned char *bytes, int n) {
    int i;
    for (i = 0; i < n; i++) RAM[addr + i] = bytes[i];
}

/* Helper: pack a register pair operand byte (Rd<<4 | Rs). */
#define PAIR(rd, rs) (unsigned char)(((rd) << 4) | (rs))

/* ==========================================================================
 * PROGRAM 1 : ADD TWO NUMBERS
 * --------------------------------------------------------------------------
 *   C source:
 *       unsigned char a = 7;        // first number
 *       unsigned char b = 5;        // second number
 *       unsigned char sum = a + b;  // 7 + 5 = 12
 *       // store sum at data address 0x40
 *
 *   Hand translation to SAP-8 (registers: R0=a, R1=b):
 *       LDI R0, 7        ; R0 <- 7
 *       LDI R1, 5        ; R1 <- 5
 *       ADD R0, R1       ; R0 <- R0 + R1  (=12)
 *       STR R0, 0x40     ; RAM[0x40] <- R0
 *       HLT
 * ========================================================================== */
void run_add(void) {
    unsigned char prog[] = {
        OP_LDI, 0, 7,              /* LDI R0, 7                     */
        OP_LDI, 1, 5,              /* LDI R1, 5                     */
        OP_ADD, PAIR(0, 1),        /* ADD R0, R1   -> R0 = 12       */
        OP_STR, 0, 0x40,           /* STR R0, 0x40 -> RAM[0x40]=12  */
        OP_HLT                     /* HLT                           */
    };
    reset();
    load(0x00, prog, sizeof(prog));
    run_trace("PROGRAM 1 : ADD  7 + 5 = 12 (result at RAM[0x40])", 0x00, 0x47);
    printf(">>> result RAM[0x40] = %d\n", RAM[0x40]);
}

/* ==========================================================================
 * PROGRAM 2 : MULTIPLY TWO NUMBERS
 * --------------------------------------------------------------------------
 *   C source:
 *       unsigned char a = 6;            // first number
 *       unsigned char b = 7;            // second number
 *       unsigned char prod = a * b;     // 6 * 7 = 42
 *       // store product at data address 0x41
 *
 *   Hand translation to SAP-8 (registers: R0=a, R1=b):
 *       LDI R0, 6        ; R0 <- 6
 *       LDI R1, 7        ; R1 <- 7
 *       MUL R0, R1       ; R0 <- R0 * R1  (=42)
 *       STR R0, 0x41     ; RAM[0x41] <- R0
 *       HLT
 * ========================================================================== */
void run_mul(void) {
    unsigned char prog[] = {
        OP_LDI, 0, 6,              /* LDI R0, 6                     */
        OP_LDI, 1, 7,              /* LDI R1, 7                     */
        OP_MUL, PAIR(0, 1),        /* MUL R0, R1   -> R0 = 42       */
        OP_STR, 0, 0x41,           /* STR R0, 0x41 -> RAM[0x41]=42  */
        OP_HLT                     /* HLT                           */
    };
    reset();
    load(0x00, prog, sizeof(prog));
    run_trace("PROGRAM 2 : MULTIPLY  6 * 7 = 42 (result at RAM[0x41])", 0x00, 0x47);
    printf(">>> result RAM[0x41] = %d\n", RAM[0x41]);
}

int main(void) {
    print_isa();      /* instruction-encoding table (with binary opcodes) */
    run_add();        /* sample program 1: add two numbers                */
    run_mul();        /* sample program 2: multiply two numbers           */
    return 0;
}
