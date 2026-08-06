#include <stdlib.h>
#include <assert.h>
#include "decode.h"
#include "memory.h"

static uint8_t fetch_byte(CPU_T cpu) {
        uint64_t rip = CPU_get_rip(cpu);
        uint8_t byte = Memory_read8(CPU_get_mem(cpu), rip);
        CPU_set_rip(cpu, rip + 1);
        return byte;
}

static uint32_t fetch_imm32(CPU_T cpu) {
        uint32_t val = 0;
        for (int i = 0; i < 4; i++) {
                val |= ((uint32_t)fetch_byte(cpu)) << (i * 8);
        }
        return val;
}

static int32_t fetch_imm32_signed(CPU_T cpu) {
        return (int32_t)fetch_imm32(cpu);
}

static bool requires_modrm(uint8_t opcode) {
        switch (opcode) {
                /* Arithmetic */
                case 0x00: case 0x01: case 0x02: case 0x03: case 0x08: case 0x09:
                case 0x0A: case 0x0B: case 0x10: case 0x11: case 0x12: case 0x13:
                case 0x18: case 0x19: case 0x1A: case 0x1B: case 0x20: case 0x21:
                case 0x22: case 0x23: case 0x28: case 0x29: case 0x2A: case 0x2B:
                case 0x30: case 0x31: case 0x32: case 0x33: case 0x38: case 0x39:
                case 0x3A: case 0x3B:
                /* MOV */
                case 0x88: case 0x89: case 0x8A: case 0x8B: case 0x8C: case 0x8D:
                case 0x8E:
                /* Other */
                case 0x84: case 0x85: case 0x86: case 0x87: case 0xC7: case 0x81:
                case 0x83: case 0xFF: case 0xD3: case 0xC1: case 0xD1:
                        return true;
                default:
                        return false;
        }
        return false;
}

Instruction Decode_fetch(CPU_T cpu) {
        Instruction inst = {0};
        inst.operand_size = 4; /* Default */
        inst.immediate = 0;
        inst.effective_address = 0;

        uint8_t b = fetch_byte(cpu);

        /* REX Prefix (0x40-0x4F) */
        if (b >= 0x40 && b <= 0x4F) {
                inst.rex.present = true;
                inst.rex.w = (b & 0x08) != 0;
                inst.rex.r = (b & 0x04) != 0;
                inst.rex.x = (b & 0x02) != 0;
                inst.rex.b = (b & 0x01) != 0;

                if (inst.rex.w) {
                        inst.operand_size = 8;
                }
                b = fetch_byte(cpu); /* Fetch actual opcode */
        }

        inst.opcode = b;

        /* Check if ModR/M byte exists */
        if (requires_modrm(inst.opcode)) {
                inst.has_modrm = true;
                uint8_t modrm_byte = fetch_byte(cpu);
                inst.modrm.mod = (modrm_byte >> 6) & 0x03;
                inst.modrm.reg = (modrm_byte >> 3) & 0x07;
                inst.modrm.rm = modrm_byte & 0x07;

                /* Calculate Effective Address for Memory Operations */
                if (inst.modrm.mod != 3) {
                        /* Memory addressing mode */
                        uint8_t base_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);

                        /* Check for SIB byte (Scale-Index-Base) when rm == 4 */
                        if (inst.modrm.rm == 4) {
                                uint8_t sib = fetch_byte(cpu);
                                uint8_t scale = (sib >> 6) & 0x03;
                                uint8_t index = ((sib >> 3) & 0x07) | (inst.rex.x ? 0x08 : 0x00);
                                uint8_t base = (sib & 0x07) | (inst.rex.b ? 0x08 : 0x00);

                                uint64_t base_val = 0;
                                if (base != 5 || inst.modrm.mod != 0) {
                                        base_val = CPU_get_gpr(cpu, base);
                                }

                                uint64_t index_val = 0;
                                if (index != 4) {
                                        index_val = CPU_get_gpr(cpu, index);
                                }
                                
                                inst.effective_address = base_val + (index_val << scale);
                        } else {
                                /* No SIB byte - direct register addressing */
                                inst.effective_address = CPU_get_gpr(cpu, base_reg);
                        }

                        /* Handle Displacement */
                        if (inst.modrm.mod == 1) {
                                int8_t disp8 = (int8_t)fetch_byte(cpu);
                                inst.effective_address += disp8;
                        } else if (inst.modrm.mod == 2) {
                                int32_t disp32 = fetch_imm32_signed(cpu);
                                inst.effective_address += disp32;
                        }
                }

                /* Fetch Immediate if Needed */
                switch (inst.opcode) {
                        case 0xC7:  /* MOV r/m64, imm32 */
                                inst.immediate = fetch_imm32(cpu);
                                break;
                        case 0x81:  /* ADD/SUB/XOR/etc r/m64, imm32 */
                                inst.immediate = fetch_imm32(cpu);
                                break;
                        case 0x83:  /* ADD/SUB/XOR/etc r/m64, imm8 */
                                inst.immediate = (uint8_t)fetch_byte(cpu);
                                break;
                        default:
                                break;
                        }
                } else {
                        /* Opcodes Without ModR/M: Check for Immediate Values */
                        switch (inst.opcode) {
                                case 0xB8: case 0xB9: case 0xBA: case 0xBB:
                                case 0xBC: case 0xBD: case 0xBE: case 0xBF:
                                        /* MOV r64, imm64 - fetched in execution */
                                        break;
                                case 0x68:  /* PUSH imm32 */
                                        inst.immediate = fetch_imm32(cpu);
                                        break;
                                case 0x6A:  /* PUSH imm8 */
                                        inst.immediate = (uint8_t)fetch_byte(cpu);
                                        break;
                                case 0xE9:  /* JMP rel32 */
                                        inst.immediate = fetch_imm32_signed(cpu);
                                        break;
                                case 0xE8:  /* CALL rel32 */
                                        inst.immediate = fetch_imm32_signed(cpu);
                                        break;
                                case 0xEB:  /* JMP rel8 */
                                        inst.immediate = (int8_t)fetch_byte(cpu);
                                        break;
                                case 0x74: case 0x75:  /* JE/JZ, JNE/JNZ */
                                case 0x7C: case 0x7D:  /* JL, JGE */
                                case 0x7E: case 0x7F:  /* JLE, JG */
                                case 0x70: case 0x71:  /* JO, JNO */
                                case 0x72: case 0x73:  /* JB/JC, JAE/JNC */
                                case 0x76: case 0x77:  /* JBE, JA */
                                case 0x78: case 0x79:  /* JS, JNS */
                                case 0x7A: case 0x7B:  /* JP/JPE, JNP/JPO */
                                        inst.immediate = (int8_t)fetch_byte(cpu);
                                        break;
                                default:
                                        break;
                                }
                        }
                return inst;
}
