/* Guest loads, stores, and calls for the recompiled original.
 * vm_gen.h redirects ppc.h names here. The bytes live at the guest address. */
#pragma once
#include <stdint.h>
#include "ppc.h"

#ifdef __cplusplus
extern "C" {
#endif

uint8_t vm_ld8(uint32_t ea);
uint16_t vm_ld16(uint32_t ea);
uint32_t vm_ld32(uint32_t ea);
uint64_t vm_ld64(uint32_t ea);
void vm_st8(uint32_t ea, uint8_t v);
void vm_st16(uint32_t ea, uint16_t v);
void vm_st32(uint32_t ea, uint32_t v);
void vm_st64(uint32_t ea, uint64_t v);
double vm_ldf32(uint32_t ea);
double vm_ldf64(uint32_t ea);
void vm_stf32(uint32_t ea, double d);
void vm_stf64(uint32_t ea, double d);
void vm_psq_load(Cpu* c, int fd, uint32_t ea, int w, int i);
void vm_psq_store(Cpu* c, int fs, uint32_t ea, int w, int i);
uint32_t vm_lwarx(Cpu* c, uint32_t ea);
void vm_stwcx(Cpu* c, uint32_t ea, uint32_t v);
void vm_dcbz(uint32_t ea);

/* Record the call and return a mock. The callee does not run. */
void vm_call(Cpu* c, uint32_t target);
void vm_import(Cpu* c, const char* name);

#ifdef __cplusplus
}
#endif
