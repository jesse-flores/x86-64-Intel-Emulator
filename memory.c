#include <stdlib.h>
#include <assert.h>
#include "memory.h"

struct Memory_T {
    uint8_t *data;
    uint64_t size;
};

Memory_T Memory_new(uint64_t size) {
    assert(size > 0);
    Memory_T mem = malloc(sizeof(struct Memory_T));
    assert(mem != NULL);

    mem->data = calloc(size, sizeof(uint8_t));
    assert(mem->data != NULL);
    mem->size = size;

    return mem;
}

void Memory_free(Memory_T *mem) {
    assert(mem != NULL && *mem != NULL);
    free((*mem)->data);
    free(*mem);
    *mem = NULL;
}

uint8_t Memory_read8(Memory_T mem, uint64_t addr) {
    assert(mem != NULL);
    assert(addr < mem->size); // In a real emulator, this might trigger a segfault interrupt instead
    return mem->data[addr];
}

uint16_t Memory_read16(Memory_T mem, uint64_t addr) {
    assert(mem != NULL);
    assert(addr + 2 <= mem->size);
    uint16_t val = 0;
    for (int i = 0; i < 2; i++) {
        val |= ((uint16_t)mem->data[addr + i]) << (i * 8);
    }
    return val;
}

uint32_t Memory_read32(Memory_T mem, uint64_t addr) {
    assert(mem != NULL);
    assert(addr + 3 < mem->size);
    uint32_t val = 0;
    for (int i = 0; i < 4; i++) {
        val |= ((uint32_t)mem->data[addr + i]) << (i * 8);
    }
    return val;
}

uint64_t Memory_read64(Memory_T mem, uint64_t addr) {
    assert(mem != NULL);
    assert(addr + 7 < mem->size);
    // Little-endian read
    uint64_t val = 0;
    for (int i = 0; i < 8; i++) {
        val |= ((uint64_t)mem->data[addr + i]) << (i * 8);
    }
    return val;
}

void Memory_write8(Memory_T mem, uint64_t addr, uint8_t val) {
    assert(mem != NULL);
    assert(addr < mem->size);
    mem->data[addr] = val;
}

void Memory_write16(Memory_T mem, uint64_t addr, uint16_t val) {
    assert(mem != NULL);
    assert(addr + 1 < mem->size);
    for (int i = 0; i < 2; i++) {
        mem->data[addr + i] = (val >> (i * 8)) & 0xFF;
    }
}

void Memory_write32(Memory_T mem, uint64_t addr, uint32_t val) {
    assert(mem != NULL);
    assert(addr + 3 < mem->size);
    for (int i = 0; i < 4; i++) {
        mem->data[addr + i] = (val >> (i * 8)) & 0xFF;
    }
}

void Memory_write64(Memory_T mem, uint64_t addr, uint64_t val) {
    assert(mem != NULL);
    assert(addr + 7 < mem->size);
    // Little-endian write
    for (int i = 0; i < 8; i++) {
        mem->data[addr + i] = (val >> (i * 8)) & 0xFF;
    }
}