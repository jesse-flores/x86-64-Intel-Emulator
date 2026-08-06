#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include <stddef.h>
#include "cpu.h"
#include "decode.h"
#include "flags.h"

struct CPU_T {
        uint64_t gpr[16]; /* General Purpose Registers (RAX-R15) */
        uint64_t rip; /* Instruction Pointer */
        uint64_t rflags; /* Status/Flags Register */
        Memory_T mem; /* Reference to memory subsystem */
        bool running; /* Execution state */
};

CPU_T CPU_new(Memory_T mem) {
        assert(mem != NULL);
        CPU_T cpu = malloc(sizeof(struct CPU_T));
        assert(cpu != NULL);

        for (int i = 0; i < 16; i++) {
                cpu->gpr[i] = 0;
        }
        cpu->rip = 0;
        cpu->rflags = 0x0200; /* Reserved bits and interrupt enable */
        cpu->mem = mem;
        cpu->running = true;

        return cpu;
}

void CPU_free(CPU_T *cpu) {
        assert(cpu != NULL && *cpu != NULL);
        free(*cpu);
        *cpu = NULL;
}

uint64_t CPU_get_gpr(CPU_T cpu, uint8_t reg) {
        assert(cpu != NULL);
        assert(reg < 16);
        return cpu->gpr[reg];
}

void CPU_set_gpr(CPU_T cpu, uint8_t reg, uint64_t val) {
        assert(cpu != NULL);
        assert(reg < 16);
        cpu->gpr[reg] = val;
}

uint64_t CPU_get_rip(CPU_T cpu) {
        assert(cpu != NULL);
        return cpu->rip;
}

void CPU_set_rip(CPU_T cpu, uint64_t val) {
        assert(cpu != NULL);
        cpu->rip = val;
}

uint64_t CPU_get_rflags(CPU_T cpu) {
        assert(cpu != NULL);
        return cpu->rflags;
}

void CPU_set_rflags(CPU_T cpu, uint64_t val) {
        assert(cpu != NULL);
        cpu->rflags = val;
}

Memory_T CPU_get_mem(CPU_T cpu) {
        assert(cpu != NULL);
        return cpu->mem;
}

bool CPU_is_running(CPU_T cpu) {
        assert(cpu != NULL);
        return cpu->running;
}

void CPU_halt(CPU_T cpu) {
        assert(cpu != NULL);
        cpu->running = false;
}

/* Instruction Fetching */
static uint8_t fetch8(CPU_T cpu) {
        uint8_t val = Memory_read8(cpu->mem, cpu->rip);
        cpu->rip++;
        return val;
}

void CPU_step(CPU_T cpu) {
        if (!cpu->running) return;

        /* Fetch and decode instruction */
        Instruction inst = Decode_fetch(cpu);

        /* Execute based on opcode */
        switch (inst.opcode) {
        
                /* MOV r/m64, r64 */
                case 0x89:
                {
                        assert(inst.has_modrm);
                        uint8_t src_reg = inst.modrm.reg | (inst.rex.r ? 0x08 : 0x00);
                        uint64_t src_val = CPU_get_gpr(cpu, src_reg);

                        if (inst.modrm.mod == 3) {
                                /* Register to Register */
                                uint8_t dst_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                CPU_set_gpr(cpu, dst_reg, src_val);
                        } else {
                                /* Register to Memory */
                                if (inst.operand_size == 8) {
                                        Memory_write64(cpu->mem, inst.effective_address, src_val);
                                } else if (inst.operand_size == 4) {
                                        Memory_write32(cpu->mem, inst.effective_address, (uint32_t)src_val);
                                }
                        }
                        break;
                }

                /* MOV r64, r/m64 */
                case 0x8B: 
                {
                        assert(inst.has_modrm);
                        uint8_t dst_reg = inst.modrm.reg | (inst.rex.r ? 0x08 : 0x00);
                        uint64_t src_val = 0;

                        if (inst.modrm.mod == 3) {
                                /* Register to Register */
                                uint8_t src_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                src_val = CPU_get_gpr(cpu, src_reg);
                        } else {
                        /* Memory to Register */
                        if (inst.operand_size == 8) {
                                src_val = Memory_read64(cpu->mem, inst.effective_address);
                        } else if (inst.operand_size == 4) {
                                src_val = Memory_read32(cpu->mem, inst.effective_address);
                        }
                        }
                        CPU_set_gpr(cpu, dst_reg, src_val);
                        break;
                }

                /* MOV r/m64, imm32 (sign-extended) */
                case 0xC7:
                        {
                        assert(inst.has_modrm);
                        assert(inst.modrm.reg == 0); /* Only /0 variant */
                        int32_t imm = (int32_t)inst.immediate;

                        if (inst.modrm.mod == 3) {
                                uint8_t dst_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                CPU_set_gpr(cpu, dst_reg, (uint64_t)imm);
                        } else {
                                Memory_write64(cpu->mem, inst.effective_address, (uint64_t)imm);
                        }
                        break;
                }

                /* MOV r64, imm64 */
                case 0xB8: case 0xB9: case 0xBA: case 0xBB:
                case 0xBC: case 0xBD: case 0xBE: case 0xBF:
                {
                        uint8_t reg = (inst.opcode - 0xB8) | (inst.rex.b ? 0x08 : 0x00);
                        uint64_t imm64 = 0;
                        for (int i = 0; i < 8; i++) {
                                imm64 |= ((uint64_t)fetch8(cpu)) << (i * 8);
                        }
                        CPU_set_gpr(cpu, reg, imm64);
                        break;
                }
        
                /* Arithmetic */
                /* ADD r/m64, r64 */
                case 0x01:
                {
                        assert(inst.has_modrm);
                        uint8_t src_reg = inst.modrm.reg | (inst.rex.r ? 0x08 : 0x00);
                        uint64_t src_val = CPU_get_gpr(cpu, src_reg);
                        if (inst.modrm.mod == 3) {
                                uint8_t dst_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                uint64_t dst_val = CPU_get_gpr(cpu, dst_reg);
                                uint64_t result = dst_val + src_val;
                                CPU_set_gpr(cpu, dst_reg, result);
                                Flags_update_add(cpu, dst_val, src_val, result, inst.operand_size);
                        } else {
                                uint64_t dst_val = Memory_read64(cpu->mem, inst.effective_address);
                                uint64_t result = dst_val + src_val;
                                Memory_write64(cpu->mem, inst.effective_address, result);
                                Flags_update_add(cpu, dst_val, src_val, result, inst.operand_size);
                        }
                        break;
                }
        
                /* SUB r/m64, r64 */
                case 0x29:
                {
                        assert(inst.has_modrm);
                        uint8_t src_reg = inst.modrm.reg | (inst.rex.r ? 0x08 : 0x00);
                        uint64_t src_val = CPU_get_gpr(cpu, src_reg);
            
                        if (inst.modrm.mod == 3) {
                                uint8_t dst_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                uint64_t dst_val = CPU_get_gpr(cpu, dst_reg);
                                uint64_t result = dst_val - src_val;
                                CPU_set_gpr(cpu, dst_reg, result);
                                Flags_update_sub(cpu, dst_val, src_val, result, inst.operand_size);
                        } else {
                                uint64_t dst_val = Memory_read64(cpu->mem, inst.effective_address);
                                uint64_t result = dst_val - src_val;
                                Memory_write64(cpu->mem, inst.effective_address, result);
                                Flags_update_sub(cpu, dst_val, src_val, result, inst.operand_size);
                        }
                        
                        break;
                }

                /* ADD r64, r/m64 */
                case 0x03:
                {
                        assert(inst.has_modrm);
                        uint8_t dst_reg = inst.modrm.reg | (inst.rex.r ? 0x08 : 0x00);
                        uint64_t dst_val = CPU_get_gpr(cpu, dst_reg);
                        uint64_t src_val = 0;

                        if (inst.modrm.mod == 3) {
                                uint8_t src_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                src_val = CPU_get_gpr(cpu, src_reg);
                        } else {
                                src_val = Memory_read64(cpu->mem, inst.effective_address);
                        }

                        uint64_t result = dst_val + src_val;
                        CPU_set_gpr(cpu, dst_reg, result);
                        Flags_update_add(cpu, dst_val, src_val, result, inst.operand_size);
                        break;
                }

                /* SUB r64, r/m64 */
                case 0x2B:
                {
                        assert(inst.has_modrm);
                        uint8_t dst_reg = inst.modrm.reg | (inst.rex.r ? 0x08 : 0x00);
                        uint64_t dst_val = CPU_get_gpr(cpu, dst_reg);
                        uint64_t src_val = 0;

                        if (inst.modrm.mod == 3) {
                                uint8_t src_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                src_val = CPU_get_gpr(cpu, src_reg);
                        } else {
                                src_val = Memory_read64(cpu->mem, inst.effective_address);
                        }

                        uint64_t result = dst_val - src_val;
                        CPU_set_gpr(cpu, dst_reg, result);
                        Flags_update_sub(cpu, dst_val, src_val, result, inst.operand_size);
                        break;
                }

                /* ADD/SUB/XOR/AND/OR r/m64, imm32 (with ModR/M.reg) */
                case 0x81:
                {
                        assert(inst.has_modrm);
                        int32_t imm = (int32_t)inst.immediate;

                        switch (inst.modrm.reg) {
                                /* ADD */
                                case 0:
                                {
                                        if (inst.modrm.mod == 3) {
                                                uint8_t dst_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                                uint64_t dst_val = CPU_get_gpr(cpu, dst_reg);
                                                uint64_t result = dst_val + imm;
                                                CPU_set_gpr(cpu, dst_reg, result);
                                                Flags_update_add(cpu, dst_val, imm, result, inst.operand_size);
                                        }
                                        break;
                                }
                                /* SUB */
                                case 5:
                                {
                                        if (inst.modrm.mod == 3) {
                                                uint8_t dst_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                                uint64_t dst_val = CPU_get_gpr(cpu, dst_reg);
                                                uint64_t result = dst_val - imm;
                                                CPU_set_gpr(cpu, dst_reg, result);
                                                Flags_update_sub(cpu, dst_val, imm, result, inst.operand_size);
                                        }

                                        break;
                                }
                        }

                        break;
                }

                /* CALL/JMP/PUSH (with ModR/M) */
                case 0xFF:
                {
                        assert(inst.has_modrm);

                             /* CALL r/m64 */
                        if (inst.modrm.reg == 2) {
                                uint64_t target = 0;
                                if (inst.modrm.mod == 3) {
                                        uint8_t reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                        target = CPU_get_gpr(cpu, reg);
                                } else {
                                        target = Memory_read64(cpu->mem, inst.effective_address);
                                }

                                /* Push return address */
                                uint64_t rsp = CPU_get_gpr(cpu, REG_RSP);
                                rsp -= 8;
                                Memory_write64(cpu->mem, rsp, cpu->rip);
                                CPU_set_gpr(cpu, REG_RSP, rsp);
                                cpu->rip = target;
                        } else if (inst.modrm.reg == 4) { /* JMP r/m64 */
                                uint64_t target = 0;
                                if (inst.modrm.mod == 3) {
                                        uint8_t reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                        target = CPU_get_gpr(cpu, reg);
                                } else {
                                        target = Memory_read64(cpu->mem, inst.effective_address);
                                }
                                cpu->rip = target;
                        }
                        break;
                }
        
                /* JMP */
                /* JMP rel32 */
                case 0xE9:
                {
                        int32_t offset = (int32_t)inst.immediate;
                        cpu->rip += offset;
                        break;
                }

                /* JMP rel8 */
                case 0xEB:
                {
                        int8_t offset = (int8_t)inst.immediate;
                        cpu->rip += offset;
                        break;
                }

                /* JE/JZ rel8 */
                case 0x74:
                {
                        int8_t offset = (int8_t)inst.immediate;
                        if (Flags_get_ZF(cpu)) {
                                cpu->rip += offset;
                        }
                        break;
                }

                /* JNE/JNZ rel8 */
                case 0x75:
                {
                        int8_t offset = (int8_t)inst.immediate;
                        if (!Flags_get_ZF(cpu)) {
                                cpu->rip += offset;
                        }
                        break;
                }

                /* JL rel8 */
                case 0x7C:
                {
                        int8_t offset = (int8_t)inst.immediate;
                        bool sf = Flags_get_SF(cpu);
                        bool of = Flags_get_OF(cpu);
                        if (sf != of) { /* SF XOR OF */
                                cpu->rip += offset;
                        }
                        break;
                }

                /* JGE rel8 */
                case 0x7D:
                {
                        int8_t offset = (int8_t)inst.immediate;
                        bool sf = Flags_get_SF(cpu);
                        bool of = Flags_get_OF(cpu);
                        if (sf == of) { /* NOT (SF XOR OF) */
                                cpu->rip += offset;
                        }
                        break;
                }

                /* Comparisons */
                /* CMP r/m64, r64 */
                case 0x39:
                {
                        assert(inst.has_modrm);
                        uint8_t cmp_reg = inst.modrm.reg | (inst.rex.r ? 0x08 : 0x00);
                        uint64_t cmp_val = CPU_get_gpr(cpu, cmp_reg);
                        uint64_t dst_val = 0;

                        if (inst.modrm.mod == 3) {
                                uint8_t dst_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                dst_val = CPU_get_gpr(cpu, dst_reg);
                        } else {
                                dst_val = Memory_read64(cpu->mem, inst.effective_address);
                        }

                        uint64_t result = dst_val - cmp_val;
                        Flags_update_sub(cpu, dst_val, cmp_val, result, inst.operand_size);
                        break;
                }

                /* CMP r64, r/m64 */
                case 0x3B:
                {
                        assert(inst.has_modrm);
                        uint8_t dst_reg = inst.modrm.reg | (inst.rex.r ? 0x08 : 0x00);
                        uint64_t dst_val = CPU_get_gpr(cpu, dst_reg);
                        uint64_t cmp_val = 0;

                        if (inst.modrm.mod == 3) {
                                uint8_t cmp_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                cmp_val = CPU_get_gpr(cpu, cmp_reg);
                        } else {
                                cmp_val = Memory_read64(cpu->mem, inst.effective_address);
                        }

                        uint64_t result = dst_val - cmp_val;
                        Flags_update_sub(cpu, dst_val, cmp_val, result, inst.operand_size);
                        break;
                }

                /* Logic operations */
                /* AND r/m64, r64 */
                case 0x21:
                {
                        assert(inst.has_modrm);
                        uint8_t src_reg = inst.modrm.reg | (inst.rex.r ? 0x08 : 0x00);
                        uint64_t src_val = CPU_get_gpr(cpu, src_reg);

                        if (inst.modrm.mod == 3) {
                                uint8_t dst_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                uint64_t dst_val = CPU_get_gpr(cpu, dst_reg);
                                uint64_t result = dst_val & src_val;
                                CPU_set_gpr(cpu, dst_reg, result);
                                Flags_update_and(cpu, result, inst.operand_size);
                        }
                        break;
                }

                /* AND r64, r/m64 */
                case 0x23:
                {
                        assert(inst.has_modrm);
                        uint8_t dst_reg = inst.modrm.reg | (inst.rex.r ? 0x08 : 0x00);
                        uint64_t dst_val = CPU_get_gpr(cpu, dst_reg);
                        uint64_t src_val = 0;

                        if (inst.modrm.mod == 3) {
                                uint8_t src_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                src_val = CPU_get_gpr(cpu, src_reg);
                        } else {
                                src_val = Memory_read64(cpu->mem, inst.effective_address);
                        }

                        uint64_t result = dst_val & src_val;
                        CPU_set_gpr(cpu, dst_reg, result);
                        Flags_update_and(cpu, result, inst.operand_size);
                        break;
                }

                /* OR r/m64, r64 */
                case 0x09:
                {
                        assert(inst.has_modrm);
                        uint8_t src_reg = inst.modrm.reg | (inst.rex.r ? 0x08 : 0x00);
                        uint64_t src_val = CPU_get_gpr(cpu, src_reg);

                        if (inst.modrm.mod == 3) {
                                uint8_t dst_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                uint64_t dst_val = CPU_get_gpr(cpu, dst_reg);
                                uint64_t result = dst_val | src_val;
                                CPU_set_gpr(cpu, dst_reg, result);
                                Flags_update_and(cpu, result, inst.operand_size);
                        }
                        break;
                }

                /* OR r64, r/m64 */
                case 0x0B:
                {
                        assert(inst.has_modrm);
                        uint8_t dst_reg = inst.modrm.reg | (inst.rex.r ? 0x08 : 0x00);
                        uint64_t dst_val = CPU_get_gpr(cpu, dst_reg);
                        uint64_t src_val = 0;

                        if (inst.modrm.mod == 3) {
                                uint8_t src_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                src_val = CPU_get_gpr(cpu, src_reg);
                        } else {
                                src_val = Memory_read64(cpu->mem, inst.effective_address);
                        }

                        uint64_t result = dst_val | src_val;
                        CPU_set_gpr(cpu, dst_reg, result);
                        Flags_update_and(cpu, result, inst.operand_size);
                        break;
                }

                /* XOR r/m64, r64 */
                case 0x31:
                {
                        assert(inst.has_modrm);
                        uint8_t src_reg = inst.modrm.reg | (inst.rex.r ? 0x08 : 0x00);
                        uint64_t src_val = CPU_get_gpr(cpu, src_reg);

                        if (inst.modrm.mod == 3) {
                                uint8_t dst_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                uint64_t dst_val = CPU_get_gpr(cpu, dst_reg);
                                uint64_t result = dst_val ^ src_val;
                                CPU_set_gpr(cpu, dst_reg, result);
                                Flags_update_and(cpu, result, inst.operand_size);
                        }
                        break;
                }

                /* XOR r64, r/m64 */
                case 0x33:
                {
                        assert(inst.has_modrm);
                        uint8_t dst_reg = inst.modrm.reg | (inst.rex.r ? 0x08 : 0x00);
                        uint64_t dst_val = CPU_get_gpr(cpu, dst_reg);
                        uint64_t src_val = 0;

                        if (inst.modrm.mod == 3) {
                                uint8_t src_reg = inst.modrm.rm | (inst.rex.b ? 0x08 : 0x00);
                                src_val = CPU_get_gpr(cpu, src_reg);
                        } else {
                                src_val = Memory_read64(cpu->mem, inst.effective_address);
                        }

                        uint64_t result = dst_val ^ src_val;
                        CPU_set_gpr(cpu, dst_reg, result);
                        Flags_update_and(cpu, result, inst.operand_size);
                        break;
                }

                /* Stack Operations */
                /* PUSH r64 */
                case 0x50: case 0x51: case 0x52: case 0x53:
                case 0x54: case 0x55: case 0x56: case 0x57:
                {
                        uint8_t reg = (inst.opcode - 0x50) | (inst.rex.b ? 0x08 : 0x00);
                        uint64_t val = CPU_get_gpr(cpu, reg);
                        uint64_t rsp = CPU_get_gpr(cpu, REG_RSP);
                        rsp -= 8;
                        Memory_write64(cpu->mem, rsp, val);
                        CPU_set_gpr(cpu, REG_RSP, rsp);
                        break;
                }

                /* POP r64 */
                case 0x58: case 0x59: case 0x5A: case 0x5B:
                case 0x5C: case 0x5D: case 0x5E: case 0x5F:
                {
                        uint8_t reg = (inst.opcode - 0x58) | (inst.rex.b ? 0x08 : 0x00);
                        uint64_t rsp = CPU_get_gpr(cpu, REG_RSP);
                        uint64_t val = Memory_read64(cpu->mem, rsp);
                        CPU_set_gpr(cpu, reg, val);
                        CPU_set_gpr(cpu, REG_RSP, rsp + 8);
                        break;
                }

                /* PUSH imm32 */
                case 0x68:
                {
                        int32_t imm = (int32_t)inst.immediate;
                        uint64_t rsp = CPU_get_gpr(cpu, REG_RSP);
                        rsp -= 8;
                        Memory_write64(cpu->mem, rsp, (uint64_t)imm);
                        CPU_set_gpr(cpu, REG_RSP, rsp);
                        break;
                }

                /* RET */
                case 0xC3:
                {
                        uint64_t rsp = CPU_get_gpr(cpu, REG_RSP);
                        uint64_t ret_addr = Memory_read64(cpu->mem, rsp);
                        CPU_set_gpr(cpu, REG_RSP, rsp + 8);
                        cpu->rip = ret_addr;
                        break;
                }

                /* CALL rel32 */
                case 0xE8:
                {
                        int32_t offset = (int32_t)inst.immediate;
                        uint64_t ret_addr = cpu->rip;
                        uint64_t rsp = CPU_get_gpr(cpu, REG_RSP);
                        rsp -= 8;
                        Memory_write64(cpu->mem, rsp, ret_addr);
                        CPU_set_gpr(cpu, REG_RSP, rsp);
                        cpu->rip += offset;
                        break;
                }

                /* Halt */
                case 0xF4:
                {
                        cpu->running = false;
                        break;
                }

                /* NOP */
                case 0x90:
                {
                        break;
                }

        default:
                {
                        /* Opcode doesn't exist... */
                        fprintf(stderr, "ERROR: Unimplemented opcode 0x%02X at RIP 0x%016lX\n", inst.opcode, cpu->rip - 1);
                        cpu->running = false;
                        break;
                }
        }
}

void CPU_run(CPU_T cpu) {
        assert(cpu != NULL);
        while (cpu->running) {
                CPU_step(cpu);
        }
}

void CPU_dump_state(CPU_T cpu) {
        assert(cpu != NULL);
        printf("========== CPU STATE ==========\n");
        printf("RIP: 0x%016lX RFLAGS: 0x%016lX\n\n", cpu->rip, cpu->rflags);

        printf("General Purpose Registers:\n");
        printf("RAX: 0x%016lX RBX: 0x%016lX\n", cpu->gpr[REG_RAX], cpu->gpr[REG_RBX]);
        printf("RCX: 0x%016lX RDX: 0x%016lX\n", cpu->gpr[REG_RCX], cpu->gpr[REG_RDX]);
        printf("RSI: 0x%016lX RDI: 0x%016lX\n", cpu->gpr[REG_RSI], cpu->gpr[REG_RDI]);
        printf("RSP: 0x%016lX RBP: 0x%016lX\n", cpu->gpr[REG_RSP], cpu->gpr[REG_RBP]);
        printf("R8: 0x%016lX R9: 0x%016lX\n", cpu->gpr[REG_R8], cpu->gpr[REG_R9]);
        printf("R10: 0x%016lX R11: 0x%016lX\n", cpu->gpr[REG_R10], cpu->gpr[REG_R11]);
        printf("R12: 0x%016lX R13: 0x%016lX\n", cpu->gpr[REG_R12], cpu->gpr[REG_R13]);
        printf("R14: 0x%016lX R15: 0x%016lX\n", cpu->gpr[REG_R14], cpu->gpr[REG_R15]);

        printf("\nStatus Flags:\n");
        printf("CF: %d PF: %d AF: %d ZF: %d SF: %d OF: %d\n",
                (int)Flags_get_CF(cpu), (int)((cpu->rflags >> 2) & 1),
                (int)((cpu->rflags >> 4) & 1), (int)Flags_get_ZF(cpu),
                (int)Flags_get_SF(cpu), (int)Flags_get_OF(cpu));
        printf("===========================\n\n");
}
