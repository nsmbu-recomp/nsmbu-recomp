#include "core/odin_log.h"
#include "gfx/vulkan/barrier_state.h"

#include <cstdint>

void log_msg(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

#if NSMBU_HAS_ODIN
extern "C" void gfx_derive_dependency(uint32_t writeStage, uint32_t readStages, uint32_t writeAccess,
                                      uint32_t visibleStages, uint32_t visibleAccess, uint32_t stage, uint32_t access,
                                      bool layoutChange, bool* needed, uint32_t* source, uint32_t* destination,
                                      uint32_t* sourceAccess, uint32_t* destinationAccess, uint32_t* outWriteStage,
                                      uint32_t* outReadStages, uint32_t* outWriteAccess, uint32_t* outVisibleStages,
                                      uint32_t* outVisibleAccess);
#endif

bool gfxvk::odin_take_derive_dependency(const ResourceUse& use, VkPipelineStageFlags stage, VkAccessFlags access,
                                        bool layoutChange, Dependency* dep, ResourceUse* next) {
#if NSMBU_HAS_ODIN
    if (!dep || !next)
        return false;
    odin_only_log("derive_dependency");
    bool needed = false;
    uint32_t source = 0;
    uint32_t destination = 0;
    uint32_t sourceAccess = 0;
    uint32_t destinationAccess = 0;
    uint32_t outWriteStage = 0;
    uint32_t outReadStages = 0;
    uint32_t outWriteAccess = 0;
    uint32_t outVisibleStages = 0;
    uint32_t outVisibleAccess = 0;
    gfx_derive_dependency(use.writeStage, use.readStages, use.writeAccess, use.visibleStages, use.visibleAccess, stage,
                          access, layoutChange, &needed, &source, &destination, &sourceAccess, &destinationAccess,
                          &outWriteStage, &outReadStages, &outWriteAccess, &outVisibleStages, &outVisibleAccess);
    dep->needed = needed;
    dep->source = source;
    dep->destination = destination;
    dep->sourceAccess = sourceAccess;
    dep->destinationAccess = destinationAccess;
    next->writeStage = outWriteStage;
    next->readStages = outReadStages;
    next->writeAccess = outWriteAccess;
    next->visibleStages = outVisibleStages;
    next->visibleAccess = outVisibleAccess;
    return true;
#else
    (void)use;
    (void)stage;
    (void)access;
    (void)layoutChange;
    (void)dep;
    (void)next;
    return false;
#endif
}

void gfxvk::odin_compare_derive_dependency(const ResourceUse& before, VkPipelineStageFlags stage, VkAccessFlags access,
                                           bool layoutChange, const Dependency& cxx, const ResourceUse& after) {
#if NSMBU_HAS_ODIN
    bool needed = false;
    uint32_t source = 0;
    uint32_t destination = 0;
    uint32_t sourceAccess = 0;
    uint32_t destinationAccess = 0;
    uint32_t outWriteStage = 0;
    uint32_t outReadStages = 0;
    uint32_t outWriteAccess = 0;
    uint32_t outVisibleStages = 0;
    uint32_t outVisibleAccess = 0;
    gfx_derive_dependency(before.writeStage, before.readStages, before.writeAccess, before.visibleStages,
                          before.visibleAccess, stage, access, layoutChange, &needed, &source, &destination,
                          &sourceAccess, &destinationAccess, &outWriteStage, &outReadStages, &outWriteAccess,
                          &outVisibleStages, &outVisibleAccess);
    if (cxx.needed != needed) {
        log_msg("[odin] DIFFER derive_dependency field=%s cpp=%08x odin=%08x", "needed", cxx.needed ? 1 : 0,
                needed ? 1 : 0);
        return;
    }
    if (cxx.source != source) {
        log_msg("[odin] DIFFER derive_dependency field=%s cpp=%08x odin=%08x", "source", cxx.source, source);
        return;
    }
    if (cxx.destination != destination) {
        log_msg("[odin] DIFFER derive_dependency field=%s cpp=%08x odin=%08x", "destination", cxx.destination,
                destination);
        return;
    }
    if (cxx.sourceAccess != sourceAccess) {
        log_msg("[odin] DIFFER derive_dependency field=%s cpp=%08x odin=%08x", "sourceAccess", cxx.sourceAccess,
                sourceAccess);
        return;
    }
    if (cxx.destinationAccess != destinationAccess) {
        log_msg("[odin] DIFFER derive_dependency field=%s cpp=%08x odin=%08x", "destinationAccess",
                cxx.destinationAccess, destinationAccess);
        return;
    }
    if (after.writeStage != outWriteStage) {
        log_msg("[odin] DIFFER derive_dependency field=%s cpp=%08x odin=%08x", "writeStage", after.writeStage,
                outWriteStage);
        return;
    }
    if (after.readStages != outReadStages) {
        log_msg("[odin] DIFFER derive_dependency field=%s cpp=%08x odin=%08x", "readStages", after.readStages,
                outReadStages);
        return;
    }
    if (after.writeAccess != outWriteAccess) {
        log_msg("[odin] DIFFER derive_dependency field=%s cpp=%08x odin=%08x", "writeAccess", after.writeAccess,
                outWriteAccess);
        return;
    }
    if (after.visibleStages != outVisibleStages) {
        log_msg("[odin] DIFFER derive_dependency field=%s cpp=%08x odin=%08x", "visibleStages", after.visibleStages,
                outVisibleStages);
        return;
    }
    if (after.visibleAccess != outVisibleAccess) {
        log_msg("[odin] DIFFER derive_dependency field=%s cpp=%08x odin=%08x", "visibleAccess", after.visibleAccess,
                outVisibleAccess);
        return;
    }
#else
    (void)before;
    (void)stage;
    (void)access;
    (void)layoutChange;
    (void)cxx;
    (void)after;
#endif
}