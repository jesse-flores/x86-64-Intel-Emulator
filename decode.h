/*

Supported Opcodes:
- 0x01: ADD r/m64, r64
- 0x03: ADD r64, r/m64
- 0x09: OR r/m64, r64
- 0x0B: OR r64, r/m64
- 0x21: AND r/m64, r64
- 0x23: AND r64, r/m64
- 0x29: SUB r/m64, r64
- 0x2B: SUB r64, r/m64
- 0x31: XOR r/m64, r64w
- 0x33: XOR r64, r/m64
- 0x39: CMP r/m64, r64
- 0x3B: CMP r64, r/m64
- 0x50-0x57: PUSH r64
- 0x58-0x5F: POP r64
- 0x68: PUSH imm32
- 0x74: JE/JZ rel8
- 0x75: JNE/JNZ rel8
- 0x7C: JL rel8
- 0x7D: JGE rel8
- 0x81: ADD/SUB/XOR/AND/OR r/m64, imm32
- 0x89: MOV r/m64, r64
- 0x8B: MOV r64, r/m64
- 0xB8-0xBF: MOV r64, imm64
- 0xC3: RET
- 0xC7: MOV r/m64, imm32
- 0xE8: CALL rel32
- 0xE9: JMP rel32
- 0xEB: JMP rel8
- 0xF4: HLT
- 0xFF: (ModR/M) CALL r/m64, JMP r/m64

*/

#ifndef DECODE_H
#define DECODE_H

#include <stdint.h>
#include <stdbool.h>
#include "cpu.h"

/* REX prefix structure (0x40-0x4F) */
typedef struct {
        bool present;
        bool w; /* 1 = 64-bit operand size */
        bool r; /* Extension to ModR/M.reg field */
        bool x; /* Extension to SIB index field */
        bool b; /* Extension to ModR/M.r/m field */
} Rex_Prefix;

/* ModR/M byte structure */
typedef struct {
        uint8_t mod;
        uint8_t reg;
        uint8_t rm;
} ModRM;

/* Decoded instruction */
typedef struct {
        Rex_Prefix rex;
        uint8_t opcode;
        bool has_modrm;
        ModRM modrm;

        /* Computed values */
        uint64_t effective_address;
        uint64_t immediate;
        int operand_size; /* 1, 2, 4, or 8 bytes */
} Instruction;

/* Fetch and decode next instruction */
Instruction Decode_fetch(CPU_T cpu);

#endif
