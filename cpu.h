#ifndef CPU_H
#define CPU_H

#include <stdint.h>
#include <stdbool.h>
#include "memory.h"

typedef struct CPU_T *CPU_T;

/* General Registers */
typedef enum {
        REG_RAX = 0, REG_RCX, REG_RDX, REG_RBX,
        REG_RSP, REG_RBP, REG_RSI, REG_RDI,
        REG_R8, REG_R9, REG_R10, REG_R11,
        REG_R12, REG_R13, REG_R14, REG_R15
} Register_T;

/* CPU things */
CPU_T CPU_new(Memory_T mem);
void CPU_free(CPU_T *cpu);

/* Register Handling */
uint64_t CPU_get_gpr(CPU_T cpu, uint8_t reg); // General
void CPU_set_gpr(CPU_T cpu, uint8_t reg, uint64_t val); // General
uint64_t CPU_get_rip(CPU_T cpu); // RIP
void CPU_set_rip(CPU_T cpu, uint64_t val); // RIP
uint64_t CPU_get_rflags(CPU_T cpu); // Flags
void CPU_set_rflags(CPU_T cpu, uint64_t val); // Flags

/* Memory Accessing */
Memory_T CPU_get_mem(CPU_T cpu);

/* Instruction Handling */
void CPU_step(CPU_T cpu);
void CPU_run(CPU_T cpu);

void CPU_dump_state(CPU_T cpu);
bool CPU_is_running(CPU_T cpu);
void CPU_halt(CPU_T cpu);

#endif
