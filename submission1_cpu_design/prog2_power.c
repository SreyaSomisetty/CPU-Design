/* prog2_power.c -- PROGRAM 4 source (Part C, Manasa)
 * Computes 2^4 = 16 by repeated multiplication.
 * Hand-translated to SAP-8 machine code in main.c (run_pow, Program 4).
 *
 * Host check:  gcc -Wall prog2_power.c -o power && ./power     (prints 16)
 */
#include <stdio.h>

int base   = 2;                  /* R1 = base, R2 = expo, R0 = result         */
int expo   = 4;
int result = 1;

int main(void) {
    while (expo != 0) {          /* 09: JZ  0x11  (Z set by LDI/DEC of expo)   */
        result = result * base;  /* 0B: MUL R0,R1                              */
        expo   = expo - 1;       /* 0D: DEC R2                                 */
    }                            /* 0F: JMP 0x09                               */
    printf("%d\n", result);      /* host check only (not translated)           */
    return 0;                    /* 11: STR R0,0x43 / 14: HLT                  */
}
