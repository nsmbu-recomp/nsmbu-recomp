#pragma once
#include <vulkan/vulkan.h>

#include "core/env.h"

namespace gfxvk {

struct ResourceUse {
    VkPipelineStageFlags writeStage = 0, readStages = 0;
    VkAccessFlags writeAccess = 0;
    VkPipelineStageFlags visibleStages = 0;
    VkAccessFlags visibleAccess = 0;
};
struct Dependency {
    bool needed = false;
    VkPipelineStageFlags source = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    VkPipelineStageFlags destination = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
    VkAccessFlags sourceAccess = 0, destinationAccess = 0;
};
constexpr VkAccessFlags resourceWrites = VK_ACCESS_SHADER_WRITE_BIT |
    VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT |
    VK_ACCESS_TRANSFER_WRITE_BIT | VK_ACCESS_HOST_WRITE_BIT | VK_ACCESS_MEMORY_WRITE_BIT;

bool odin_take_derive_dependency(const ResourceUse& use, VkPipelineStageFlags stage, VkAccessFlags access,
                                 bool layoutChange, Dependency* dep, ResourceUse* next);
void odin_compare_derive_dependency(const ResourceUse& before, VkPipelineStageFlags stage, VkAccessFlags access,
                                    bool layoutChange, const Dependency& cxx, const ResourceUse& after);

inline Dependency derive_dependency_cxx(ResourceUse& use, VkPipelineStageFlags stage, VkAccessFlags access,
                                        bool layoutChange = false) {
    const auto writes = access & resourceWrites;
    const bool covered = (use.visibleStages & stage) == stage && use.visibleAccess == access;
    Dependency d;
    d.needed = layoutChange || (writes && (use.writeStage || use.readStages)) || (use.writeStage && !covered);
    d.source = use.writeStage | ((writes || layoutChange) ? use.readStages : 0);
    if (!d.source) d.source = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    d.destination = stage ? stage : VkPipelineStageFlags(VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
    d.sourceAccess = use.writeAccess;
    d.destinationAccess = access;
    if (layoutChange) {
        use.readStages = 0;
        use.writeStage |= d.destination;
        use.visibleStages = stage;
        use.visibleAccess = access;
    }
    if (writes) {
        use.writeStage = stage;
        use.writeAccess = writes;
        use.readStages = 0;
        use.visibleStages = 0;
        use.visibleAccess = 0;
    } else {
        use.readStages |= stage;
        if (d.needed) {
            if (use.visibleAccess != access) use.visibleStages = 0;
            use.visibleStages |= stage;
            use.visibleAccess = access;
        }
    }
    return d;
}

inline Dependency derive_dependency(ResourceUse& use, VkPipelineStageFlags stage, VkAccessFlags access,
                                    bool layoutChange = false) {
    const ResourceUse before = use;
    NSMBU_IF_ODIN(env::odin_bodies_on()) {
        Dependency dep{};
        ResourceUse next{};
        if (odin_take_derive_dependency(before, stage, access, layoutChange, &dep, &next)) {
            use = next;
            return dep;
        }
    }
    env::odin_only_note_fallback();
    const Dependency cxx = derive_dependency_cxx(use, stage, access, layoutChange);
    NSMBU_IF_ODIN(env::odin_compare_on())
        odin_compare_derive_dependency(before, stage, access, layoutChange, cxx, use);
    return cxx;
}
}