/* Included after ppc.h by the extracted original. Later calls use the harness. */
#pragma once
#include "vm.h"

#undef PPC_ENTER
#define PPC_ENTER(a) ((void)0)

#define ld8 vm_ld8
#define ld16 vm_ld16
#define ld32 vm_ld32
#define ld64 vm_ld64
#define st8 vm_st8
#define st16 vm_st16
#define st32 vm_st32
#define st64 vm_st64
#define ldf32 vm_ldf32
#define ldf64 vm_ldf64
#define stf32 vm_stf32
#define stf64 vm_stf64
#define psq_load vm_psq_load
#define psq_store vm_psq_store
#define ppc_lwarx vm_lwarx
#define ppc_stwcx vm_stwcx
#define ppc_dcbz vm_dcbz
#define ppc_dispatch(c) vm_call((c), (c)->pc)
#define ppc_trap(c, a) vm_call((c), (a))
