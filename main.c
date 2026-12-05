/* main.c -- SAP-8 demo driver.  CMPE-220 CPU Design.
 *
 * Each sample program is written in C (shown in the comment above it), then
 * hand-translated to SAP-8 assembly and machine code (the byte array).  The
 * bytes are loaded into RAM manually and run through the fetch-decode-execute
 * cycle; the CPU (SPR, GPR, ALU) and RAM are printed after every instruction.
 */

int printf(const char *fmt, ...);

#define RAM_SIZE 256
extern unsigned char RAM[RAM_SIZE];
void reset(void);
void print_isa(void);
void run_trace(const char *title, int win_start, int win_end);

#define OP_LDI 0x01
#define OP_STR 0x03
#define OP_ADD 0x05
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

/* PROGRAM 1 : add two numbers.  R0 = a, R1 = b.
 *     unsigned char a = 7, b = 5, sum;
 *     sum = a + b;                        // 12, stored at RAM[0x40]
 */
void run_add(void) {
    unsigned char prog[] = {
        OP_LDI, 0, 7,          /* 00 LDI R0,7    a = 7        */
        OP_LDI, 1, 5,          /* 03 LDI R1,5    b = 5        */
        OP_ADD, PAIR(0, 1),    /* 06 ADD R0,R1   a + b        */
        OP_STR, 0, 0x40,       /* 08 STR R0,0x40 sum = ...    */
        OP_HLT                 /* 0B HLT                      */
    };
    reset();
    load(0x00, prog, sizeof(prog));
    run_trace("PROGRAM 1 : ADD 7 + 5 = 12 (result at RAM[0x40])", 0x00, 0x47);
    printf(">>> result RAM[0x40] = %d\n", RAM[0x40]);
}

/* PROGRAM 2 : multiply two numbers.  R0 = a, R1 = b.
 *     unsigned char a = 6, b = 7, product;
 *     product = a * b;                    // 42, stored at RAM[0x41]
 */
void run_mul(void) {
    unsigned char prog[] = {
        OP_LDI, 0, 6,          /* 00 LDI R0,6    a = 6        */
        OP_LDI, 1, 7,          /* 03 LDI R1,7    b = 7        */
        OP_MUL, PAIR(0, 1),    /* 06 MUL R0,R1   a * b        */
        OP_STR, 0, 0x41,       /* 08 STR R0,0x41 product = .. */
        OP_HLT                 /* 0B HLT                      */
    };
    reset();
    load(0x00, prog, sizeof(prog));
    run_trace("PROGRAM 2 : MULTIPLY 6 * 7 = 42 (result at RAM[0x41])", 0x00, 0x47);
    printf(">>> result RAM[0x41] = %d\n", RAM[0x41]);
}

/* PROGRAM 3 : factorial, iterative.  R0 = n, R1 = result.
 *     unsigned char n = 5, result = 1;
 *     do { result *= n; n--; } while (n != 0);   // 5! = 120 at RAM[0x42]
 */
void run_factorial(void) {
    unsigned char prog[] = {
        OP_LDI, 0, 5,          /* 00 LDI R0,5    n = 5        */
        OP_LDI, 1, 1,          /* 03 LDI R1,1    result = 1   */
        OP_MUL, PAIR(1, 0),    /* 06 MUL R1,R0   result *= n  */
        OP_DEC, 0,             /* 08 DEC R0      n--          */
        OP_JNZ, 0x06,          /* 0A JNZ 0x06    loop         */
        OP_STR, 1, 0x42,       /* 0C STR R1,0x42 store result */
        OP_HLT                 /* 0F HLT                      */
    };
    reset();
    load(0x00, prog, sizeof(prog));
    run_trace("PROGRAM 3 : FACTORIAL 5! = 120 (result at RAM[0x42])", 0x00, 0x47);
    printf(">>> result RAM[0x42] = %d\n", RAM[0x42]);
}

/* PROGRAM 4 : exponent.  R0 = result, R1 = base, R2 = expo.
 *     unsigned char base = 2, expo = 4, result = 1;
 *     while (expo != 0) { result *= base; expo--; }   // 2^4 = 16 at RAM[0x43]
 */
void run_pow(void) {
    unsigned char prog[] = {
        OP_LDI, 0, 1,          /* 00 LDI R0,1    result = 1   */
        OP_LDI, 1, 2,          /* 03 LDI R1,2    base = 2     */
        OP_LDI, 2, 4,          /* 06 LDI R2,4    expo = 4 (sets Z) */
        OP_JZ,  0x11,          /* 09 JZ  0x11    exit if expo == 0 */
        OP_MUL, PAIR(0, 1),    /* 0B MUL R0,R1   result *= base */
        OP_DEC, 2,             /* 0D DEC R2      expo--       */
        OP_JMP, 0x09,          /* 0F JMP 0x09    loop         */
        OP_STR, 0, 0x43,       /* 11 STR R0,0x43 store result */
        OP_HLT                 /* 14 HLT                      */
    };
    reset();
    load(0x00, prog, sizeof(prog));
    run_trace("PROGRAM 4 : EXPONENT 2^4 = 16 (result at RAM[0x43])", 0x00, 0x47);
    printf(">>> result RAM[0x43] = %d\n", RAM[0x43]);
}

int main(void) {
    print_isa();
    run_add();
    run_mul();
    run_factorial();
    run_pow();
    return 0;
}
