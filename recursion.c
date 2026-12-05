/* recursion.c -- recursive factorial on SAP-8.  CMPE-220 Program Layout.
 *
 * C program being simulated (recursive_factorial.c, without the printf):
 *     int factorial(int n) {
 *         if (n <= 1) return 1;
 *         return n * factorial(n - 1);
 *     }
 *     int main(void) { int result = factorial(5); }   // 5! = 120 -> RAM[0x40]
 *
 * Calling convention: argument and return value in R0.  CALL pushes the
 * return address; the recursive case PUSHes the caller's n and POPs it back
 * after the inner call returns.  The four program segments (text, data,
 * heap, stack) are printed at every CALL / RET and at the end of the program.
 */

int printf(const char *fmt, ...);

#define RAM_SIZE 256
extern unsigned char RAM[RAM_SIZE];
extern unsigned char R[4];
extern unsigned char PC;
extern int halted;
void reset(void);
int  step(void);
void print_cpu(void);
void print_ram(int start, int end);
void print_segments(void);

#define OP_CALL 0x0F
#define OP_RET  0x10

/* factorial(5) as SAP-8 machine code:
 *   main:                                               bytes
 *     00: LDI  R0, 5        ; n = 5                      01 00 05
 *     03: CALL factorial    ; R0 = factorial(5)          0F 09
 *     05: STR  R0, 0x40     ; result = R0                03 00 40
 *     08: HLT                                            FF
 *   factorial:              ; n in R0, return in R0
 *     09: MOV  R2, R0       ; R2 = n   (Z=1 if n == 0)   04 20
 *     0B: JZ   base         ; n == 0 -> return 1         0B 11
 *     0D: DEC  R2           ; R2 = n-1 (Z=1 if n == 1)   09 02
 *     0F: JNZ  recurse      ; n > 1  -> recurse          0C 15
 *   base:
 *     11: LDI  R0, 1        ; return 1                   01 00 01
 *     14: RET                                            10
 *   recurse:
 *     15: PUSH R0           ; save n on the stack        0D 00
 *     17: DEC  R0           ; R0 = n - 1                 09 00
 *     19: CALL factorial    ; R0 = factorial(n - 1)      0F 09
 *     1B: POP  R1           ; R1 = saved n               0E 01
 *     1D: MUL  R0, R1       ; R0 = factorial(n-1) * n    07 01
 *     1F: RET                                            10
 */
static const unsigned char PROG[] = {
    0x01, 0x00, 0x05,   /* 00 LDI  R0,5    */
    0x0F, 0x09,         /* 03 CALL 0x09    */
    0x03, 0x00, 0x40,   /* 05 STR  R0,0x40 */
    0xFF,               /* 08 HLT          */
    0x04, 0x20,         /* 09 MOV  R2,R0   */
    0x0B, 0x11,         /* 0B JZ   0x11    */
    0x09, 0x02,         /* 0D DEC  R2      */
    0x0C, 0x15,         /* 0F JNZ  0x15    */
    0x01, 0x00, 0x01,   /* 11 LDI  R0,1    */
    0x10,               /* 14 RET          */
    0x0D, 0x00,         /* 15 PUSH R0      */
    0x09, 0x00,         /* 17 DEC  R0      */
    0x0F, 0x09,         /* 19 CALL 0x09    */
    0x0E, 0x01,         /* 1B POP  R1      */
    0x07, 0x01,         /* 1D MUL  R0,R1   */
    0x10                /* 1F RET          */
};

void load(int addr, const unsigned char *bytes, int n) {
    int i;
    for (i = 0; i < n; i++) RAM[addr + i] = bytes[i];
}

int main(void) {
    int stepno = 0, depth = 0;
    unsigned char pc_before, op;

    reset();
    load(0x00, PROG, sizeof(PROG));

    printf("\n############################################################\n");
    printf("# RECURSIVE FACTORIAL : factorial(%d)\n", PROG[2]);
    printf("# Four segments shown at each CALL / RET and at the end.\n");
    printf("############################################################\n");
    printf("\n== LOADED EXECUTABLE (before the first instruction) ==\n");
    print_cpu();
    print_ram(0x00, 0x1F);
    print_segments();

    while (!halted && stepno < 1000) {
        stepno++;
        pc_before = PC;
        op = RAM[PC];
        step();
        if (op == OP_CALL) {
            depth++;
            printf("\n== step %d : CALL factorial(%d)  [depth %d, from PC=0x%02X] ==\n",
                   stepno, R[0], depth, pc_before);
        } else if (op == OP_RET) {
            printf("\n== step %d : RET  factorial returns %d  [depth %d -> %d, back to 0x%02X] ==\n",
                   stepno, R[0], depth, depth - 1, PC);
            depth--;
        } else {
            continue;
        }
        print_cpu();
        print_segments();
    }

    printf("\n== END OF PROGRAM (HLT at step %d) ==\n", stepno);
    print_cpu();
    print_segments();
    printf("\n>>> factorial(%d) = RAM[0x40] = %d (0x%02X)\n", PROG[2], RAM[0x40], RAM[0x40]);
    return 0;
}
