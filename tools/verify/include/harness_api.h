#pragma once
#include <stdint.h>
#include "ppc.h"

#ifdef __cplusplus
extern "C" {
#endif

void vm_bind(Cpu* cpu);
Cpu* vm_cpu(void);
uint32_t vm_guest_gpr(int index);
void vm_note_call(uint32_t target);
uint32_t vm_mock_u32(void);
float vm_mock_f32(void);
void verify_bind_game_singletons(void* course_info, void* course_data, void* course_task,
                                 void* scroll_mgr);

struct VerifyRow {
    uint32_t addr;
    const char* name;
    void (*orig)(Cpu*);
    void (*cand)(Cpu*);
    int ret_bits; /* 0 void, 8/16/32 integer width, -2 float */
    uint32_t mask[8]; /* low bits kept in r3..r10; 0 leaves the register */
};

extern VerifyRow g_verify_rows[];
extern int g_verify_row_count;

#ifdef __cplusplus
}
#endif
