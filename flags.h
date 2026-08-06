#ifndef FLAGS_H
#define FLAGS_H

#include <stdint.h>
#include <stdbool.h>

/* RFLAGS Bit Masks */
#define FLAG_CF (1ULL << 0) // Carry Flag
#define FLAG_PF (1ULL << 2) // Parity Flag
#define FLAG_AF (1ULL << 4) // Auxiliary Carry Flag
#define FLAG_ZF (1ULL << 6) // Zero Flag
#define FLAG_SF (1ULL << 7) // Sign Flag
#define FLAG_OF (1ULL << 11) // Overflow Flag

typedef struct CPU_T *CPU_T;

void Flags_update_add(CPU_T cpu, uint64_t op1, uint64_t op2, uint64_t result, int size_bytes);
void Flags_update_sub(CPU_T cpu, uint64_t op1, uint64_t op2, uint64_t result, int size_bytes);
void Flags_update_and(CPU_T cpu, uint64_t result, int size_bytes);

/* Query flags */
bool Flags_get_ZF(CPU_T cpu);
bool Flags_get_CF(CPU_T cpu);
bool Flags_get_SF(CPU_T cpu);
bool Flags_get_OF(CPU_T cpu);

#endif