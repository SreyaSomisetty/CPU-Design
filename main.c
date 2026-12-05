/* main.c -- SAP-8 demo driver.  CMPE-220 CPU Design.
 *
 * Loads two sample programs into RAM as raw bytes and runs each through the
 * fetch-decode-execute cycle, printing CPU state and RAM after every step.
 * Each program is written in C (shown in the comments) then hand-translated
 * to SAP-8 machine code (the byte arrays below).
 */

int printf(const char *fmt, ...);

#define RAM_SIZE 256
extern unsigned char RAM[RAM_SIZE];
void reset(void);
void print_isa(void);
void run_trace(const char *title, int win_start, int win_end);

#define OP_LDI 0x01
#define OP_STR 0x03
#define OP_MUL 0x07
#define OP_DEC 0x09
#define OP_JMP 0x0A
#define OP_JZ  0x0B
#define OP_JNZ 0x0C
#define OP_HLT 0xFF

#define PAIR(rd, rs) (unsigned char)(((rd) << 4) | (rs))

void load(int addr, const unsigned char *bytes, int n) {
    int i;
    for (i = 0; i < n; i++) RAM[addr + i] = bytes[i];
}

/* PROGRAM 1 : factorial, iterative.  R0 = n, R1 = result.
 *     unsigned char n = 5, result = 1;
 *     while (n != 0) { result *= n; n--; }   // 5! = 120
 */
void run_factorial(void) {
    unsigned char prog[] = {
        OP_LDI, 0, 5,          /* 00 LDI R0,5    n = 5        */
        OP_LDI, 1, 1,          /* 03 LDI R1,1    result = 1   */
        OP_MUL, PAIR(1, 0),    /* 06 MUL R1,R0   result *= n  */
        OP_DEC, 0,             /* 08 DEC R0      n--          */
        OP_JNZ, 0x06,          /* 0A JNZ 0x06    loop         */
        OP_STR, 1, 0x40,       /* 0C STR R1,0x40 store result */
        OP_HLT                 /* 0F HLT                      */
    };
    reset();
    load(0x00, prog, sizeof(prog));
    run_trace("PROGRAM 1 : FACTORIAL 5! = 120 (result at RAM[0x40])", 0x00, 0x47);
    printf(">>> result RAM[0x40] = %d\n", RAM[0x40]);
}

/* PROGRAM 2 : exponent (C translated to assembly).
 *     unsigned char base = 2, expo = 4, result = 1;
 *     while (expo != 0) { result *= base; expo--; }   // 2^4 = 16
 * Registers: R0 = result, R1 = base, R2 = expo.
 */
void run_pow(void) {
    unsigned char prog[] = {
        OP_LDI, 0, 1,          /* 00 LDI R0,1    result = 1   */
        OP_LDI, 1, 2,          /* 03 LDI R1,2    base = 2     */
        OP_LDI, 2, 4,          /* 06 LDI R2,4    expo = 4     */
        OP_JZ,  0x11,          /* 09 JZ  0x11    exit if 0    */
        OP_MUL, PAIR(0, 1),    /* 0B MUL R0,R1   result *= base */
        OP_DEC, 2,             /* 0D DEC R2      expo--       */
        OP_JMP, 0x09,          /* 0F JMP 0x09    loop         */
        OP_STR, 0, 0x42,       /* 11 STR R0,0x42 store result */
        OP_HLT                 /* 14 HLT                      */
    };
    reset();
    load(0x00, prog, sizeof(prog));
    run_trace("PROGRAM 2 : EXPONENT 2^4 = 16 (result at RAM[0x42])", 0x00, 0x47);
    printf(">>> result RAM[0x42] = %d\n", RAM[0x42]);
}

int main(void) {
    print_isa();
    run_factorial();
    run_pow();
    return 0;
}
