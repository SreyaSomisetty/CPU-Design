/* recursion.c -- recursive factorial on SAP-8.  CMPE-220 CPU Design.
 *
 * C program being simulated:
 *     int factorial(int n) {
 *         if (n <= 1) return 1;
 *         return n * factorial(n - 1);
 *     }
 *     int main(void) { return factorial(4); }   // 4! = 24, fits in 8 bits
 *
 * Calling convention: argument and return value in R0; a recursive call
 * saves the caller's n on the stack (PUSH) and restores it after (POP).
 * The four program segments are printed at each CALL/RET and at the end so
 * the call stack growing and unwinding is visible.
 */

int printf(const char *fmt, ...);

#define RAM_SIZE 256
extern unsigned char RAM[RAM_SIZE];
extern unsigned char R[4];
extern unsigned char PC, IR, SP, Z;
extern int halted;
void reset(void);
int  step(void);
void print_cpu(void);
void print_ram(int start, int end);
void print_segments(void);

#define OP_CALL 0x0F
#define OP_RET  0x10

/* factorial(4) as SAP-8 machine code:
 *   main:                                            bytes
 *     00: LDI R0, 4         ; n = 4                   01 00 04
 *     03: CALL factorial    ; R0 = factorial(4)       0F 09
 *     05: STR R0, 0x40      ; RAM[0x40] = result      03 00 40
 *     08: HLT                                         FF
 *   factorial:              ; n in R0, result in R0
 *     09: MOV R2, R0        ; R2 = n                  04 20
 *     0B: DEC R2            ; R2 = n - 1 (sets Z)     09 02
 *     0D: JNZ 0x13          ; if n-1 != 0 recurse     0C 13
 *     0F: LDI R0, 1         ; base case: return 1     01 00 01
 *     12: RET                                         10
 *   recurse:
 *     13: PUSH R0           ; save n                  0D 00
 *     15: DEC R0            ; R0 = n - 1              09 00
 *     17: CALL factorial    ; R0 = factorial(n-1)     0F 09
 *     19: POP R1            ; R1 = saved n            0E 01
 *     1B: MUL R0, R1        ; R0 = factorial(n-1)*n   07 01
 *     1D: RET                                         10
 */
static const unsigned char PROG[] = {
    0x01, 0, 4,      /* 00 LDI R0,4   */
    0x0F, 0x09,      /* 03 CALL 0x09  */
    0x03, 0, 0x40,   /* 05 STR R0,0x40*/
    0xFF,            /* 08 HLT        */
    0x04, 0x20,      /* 09 MOV R2,R0  */
    0x09, 2,         /* 0B DEC R2     */
    0x0C, 0x13,      /* 0D JNZ 0x13   */
    0x01, 0, 1,      /* 0F LDI R0,1   */
    0x10,            /* 12 RET        */
    0x0D, 0,         /* 13 PUSH R0    */
    0x09, 0,         /* 15 DEC R0     */
    0x0F, 0x09,      /* 17 CALL 0x09  */
    0x0E, 1,         /* 19 POP R1     */
    0x07, 0x01,      /* 1B MUL R0,R1  */
    0x10             /* 1D RET        */
};

void load(int addr, const unsigned char *bytes, int n) {
    int i;
    for (i = 0; i < n; i++) RAM[addr + i] = bytes[i];
}

int main(void) {
    int stepno = 0;
    unsigned char pc_before, op;

    reset();
    load(0x00, PROG, sizeof(PROG));

    printf("\n############################################################\n");
    printf("# RECURSIVE FACTORIAL : factorial(4) = 24 (0x18)\n");
    printf("# Four segments shown at each CALL / RET and at the end.\n");
    printf("############################################################\n");
    printf("INITIAL STATE (program loaded as binary machine code)\n");
    print_cpu();
    print_ram(0x00, 0x1F);
    print_segments();

    while (!halted && stepno < 1000) {
        stepno++;
        pc_before = PC;
        op = RAM[PC];
        step();
        if (op == OP_CALL || op == OP_RET) {
            printf("\n-- step %d : %s (from PC=0x%02X) --\n",
                   stepno, (op == OP_CALL ? "CALL factorial" : "RET"), pc_before);
            print_cpu();
            print_segments();
        }
    }

    printf("\n-- END OF PROGRAM (step %d) --\n", stepno);
    print_cpu();
    print_segments();
    print_ram(0x40, 0x47);
    printf("\n>>> factorial(4) = RAM[0x40] = %d (0x%02X)\n", RAM[0x40], RAM[0x40]);
    return 0;
}
