#include "scene_filter.h"

#include "backend.h"
#include "pass.h"
#include "settings.h"
#include "shaders.h"
#include "shader_job.h"
#include "gfx/hud_layout.h"
#include "gfx/post_color.h"
#include "gfx/renderer.h"
#include "core/env.h"
#include "core/runtime.h"
#include "Cafe/HW/Latte/ISA/LatteReg.h"
#include "Cafe/HW/Latte/ISA/RegDefines.h"
#include "gx2/gx2.h"

#include <chrono>
#include <cstring>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <memory>

namespace gfxvk {
namespace {

const char* kVertex = R"glsl(#version 450
layout(location=0) out vec2 uv;
void main() {
 vec2 p=vec2((gl_VertexIndex<<1)&2,gl_VertexIndex&2);
 uv=p;
 gl_Position=vec4(p*2.0-1.0,0.0,1.0);
}
)glsl";

// The same FXAA as the window composite (present.cpp), drawn back into the TV picture.
const char* kFxaa = R"glsl(#version 450
layout(set=0,binding=0) uniform sampler2D image;
layout(location=0) in vec2 uv;
layout(location=0) out vec4 result;
float luma(vec3 c) { return dot(c,vec3(0.299,0.587,0.114)); }
vec3 fxaa(vec2 at) {
 vec2 rcp=1.0/vec2(textureSize(image,0));
 vec3 nw=texture(image,at+vec2(-1,-1)*rcp).rgb, ne=texture(image,at+vec2(1,-1)*rcp).rgb;
 vec3 sw=texture(image,at+vec2(-1,1)*rcp).rgb, se=texture(image,at+vec2(1,1)*rcp).rgb;
 vec3 m=texture(image,at).rgb;
 float lnw=luma(nw),lne=luma(ne),lsw=luma(sw),lse=luma(se),lm=luma(m);
 float lmin=min(lm,min(min(lnw,lne),min(lsw,lse))),lmax=max(lm,max(max(lnw,lne),max(lsw,lse)));
 if(lmax-lmin<max(0.0312,lmax*0.125))return m;
 vec2 dir=vec2(-((lnw+lne)-(lsw+lse)),(lnw+lsw)-(lne+lse));
 float reduce=max((lnw+lne+lsw+lse)*(0.25/8.0),1.0/128.0);
 dir=clamp(dir/(min(abs(dir.x),abs(dir.y))+reduce),vec2(-8.0),vec2(8.0))*rcp;
 vec3 a=0.5*(texture(image,at+dir*(1.0/3.0-0.5)).rgb+texture(image,at+dir*(2.0/3.0-0.5)).rgb);
 vec3 b=a*0.5+0.25*(texture(image,at-dir*0.5).rgb+texture(image,at+dir*0.5).rgb);
 float lb=luma(b);return (lb<lmin||lb>lmax)?a:b;
}
void main() { result=vec4(fxaa(uv), texture(image,uv).a); }
)glsl";

const char* kPost = R"glsl(#version 450
layout(set=0,binding=0) uniform sampler2D image;
layout(push_constant) uniform P { float strength; float saturation; } p;
layout(location=0) in vec2 uv;
layout(location=0) out vec4 result;
#define F3 vec3
)glsl" WWHD_POST_COLOR_CORE R"glsl(
#undef F3
vec3 texel(ivec2 at, ivec2 hi) { return texelFetch(image, clamp(at, ivec2(0), hi), 0).rgb; }
void main() {
 ivec2 at=ivec2(gl_FragCoord.xy), hi=textureSize(image,0)-1;
 vec4 m=texelFetch(image, clamp(at, ivec2(0), hi), 0);
 vec3 c=m.rgb;
 if(p.strength>0.0)
  c=post_sharpen(texel(at+ivec2(-1,-1),hi), texel(at+ivec2(0,-1),hi), texel(at+ivec2(1,-1),hi),
                texel(at+ivec2(-1,0),hi), c, texel(at+ivec2(1,0),hi),
                texel(at+ivec2(-1,1),hi), texel(at+ivec2(0,1),hi), texel(at+ivec2(1,1),hi), p.strength);
 if(p.saturation!=1.0) c=post_vibrance(c, p.saturation);
 result=vec4(c, m.a);
}
)glsl";

enum Kind { kFxaaPass, kPostPass };

struct Resources {
    VkDevice device = VK_NULL_HANDLE;
    VkDescriptorSetLayout descriptors = VK_NULL_HANDLE;
    VkPipelineLayout fxaaLayout = VK_NULL_HANDLE;
    VkPipelineLayout postLayout = VK_NULL_HANDLE;
    VkSampler linear = VK_NULL_HANDLE;
    VkSampler nearest = VK_NULL_HANDLE;
    std::unordered_map<uint64_t, VkPipeline> pipelines;
    std::unique_ptr<Surface> side;
};
Resources g;

bool fxaa_over_hud() {
    static const bool on = env::FXAA_HUD.on();
    return on;
}

bool linear_sampling(VkFormat format) {
    VkFormatProperties properties{};
    vkGetPhysicalDeviceFormatProperties(R.physicalDevice, format, &properties);
    return properties.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
}

VkShaderModule module(const char* source, bool vertex) {
    std::string error;
    auto words = vk::compile_glsl(source, vertex, &error);
    if (words.empty() || !error.empty()) throw std::runtime_error(std::string("scene filter shader: ") + error);
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = words.size() * 4;
    ci.pCode = words.data();
    VkShaderModule result = VK_NULL_HANDLE;
    vk_check(vkCreateShaderModule(R.device, &ci, nullptr, &result), "scene filter shader");
    return result;
}

void ensure_layouts() {
    if (g.device && g.device != R.device) throw std::runtime_error("scene filter resources belong to a replaced device");
    g.device = R.device;
    if (!g.descriptors) {
        VkDescriptorSetLayoutBinding binding{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
        VkDescriptorSetLayoutCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        ci.bindingCount = 1;
        ci.pBindings = &binding;
        vk_check(vkCreateDescriptorSetLayout(R.device, &ci, nullptr, &g.descriptors), "scene filter descriptors");
    }
    auto layout = [](VkPipelineLayout& out, uint32_t pushBytes) {
        if (out) return;
        VkPushConstantRange push{VK_SHADER_STAGE_FRAGMENT_BIT, 0, pushBytes};
        VkPipelineLayoutCreateInfo ci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        ci.setLayoutCount = 1;
        ci.pSetLayouts = &g.descriptors;
        if (pushBytes) {
            ci.pushConstantRangeCount = 1;
            ci.pPushConstantRanges = &push;
        }
        vk_check(vkCreatePipelineLayout(R.device, &ci, nullptr, &out), "scene filter layout");
    };
    layout(g.fxaaLayout, 0);
    layout(g.postLayout, sizeof(float) * 2);
    auto sampler = [](VkSampler& out, VkFilter filter) {
        if (out) return;
        VkSamplerCreateInfo ci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        ci.magFilter = ci.minFilter = filter;
        ci.addressModeU = ci.addressModeV = ci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        vk_check(vkCreateSampler(R.device, &ci, nullptr, &out), "scene filter sampler");
    };
    sampler(g.linear, VK_FILTER_LINEAR);
    sampler(g.nearest, VK_FILTER_NEAREST);
}

VkPipeline pipeline_for(Kind kind, VkFormat format) {
    ensure_layouts();
    const uint64_t key = (uint64_t(format) << 8) | uint64_t(kind);
    auto found = g.pipelines.find(key);
    if (found != g.pipelines.end()) return found->second;
    VkShaderModule vs = VK_NULL_HANDLE, fs = VK_NULL_HANDLE;
    VkPipeline result = VK_NULL_HANDLE;
    try {
        vs = module(kVertex, true);
        fs = module(kind == kFxaaPass ? kFxaa : kPost, false);
        VkPipelineShaderStageCreateInfo stages[2]{};
        for (int i = 0; i < 2; i++) {
            stages[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            stages[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT;
            stages[i].module = i ? fs : vs;
            stages[i].pName = "main";
        }
        VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
        ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        rs.polygonMode = VK_POLYGON_MODE_FILL;
        rs.cullMode = VK_CULL_MODE_NONE;
        rs.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineColorBlendAttachmentState blend{};
        blend.colorWriteMask = 15;
        VkPipelineColorBlendStateCreateInfo bs{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        bs.attachmentCount = 1;
        bs.pAttachments = &blend;
        VkDynamicState states[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
        ds.dynamicStateCount = 2;
        ds.pDynamicStates = states;
        VkPipelineRenderingCreateInfo rendering{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachmentFormats = &format;
        VkGraphicsPipelineCreateInfo ci{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        ci.pNext = &rendering;
        apply_pipeline_pass(ci, rendering);
        ci.stageCount = 2;
        ci.pStages = stages;
        ci.pVertexInputState = &vi;
        ci.pInputAssemblyState = &ia;
        ci.pViewportState = &vp;
        ci.pRasterizationState = &rs;
        ci.pMultisampleState = &ms;
        ci.pColorBlendState = &bs;
        ci.pDynamicState = &ds;
        ci.layout = kind == kFxaaPass ? g.fxaaLayout : g.postLayout;
        const auto started = std::chrono::steady_clock::now();
        vk_check(vk::create_graphics_pipelines(R.device, R.pipelineCache, 1, &ci, nullptr, &result), "scene filter pipeline");
        R.pipelineCreateNs += std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - started).count();
        ++R.pipelineCreates;
        R.pipelineCacheDirty = true;
        R.pipelineCacheChangedFrame = R.frame;
    } catch (...) {
        if (result) vkDestroyPipeline(R.device, result, nullptr);
        if (vs) vkDestroyShaderModule(R.device, vs, nullptr);
        if (fs) vkDestroyShaderModule(R.device, fs, nullptr);
        throw;
    }
    vkDestroyShaderModule(R.device, vs, nullptr);
    vkDestroyShaderModule(R.device, fs, nullptr);
    g.pipelines.emplace(key, result);
    return result;
}

bool ensure_side(Surface* color) {
    Surface* side = g.side.get();
    if (side && side->image && side->fmt.pixel == color->fmt.pixel && side->extent.width == color->extent.width &&
        side->extent.height == color->extent.height)
        return true;
    if (side && side->image) destroy_surface_image(side);
    g.side = std::make_unique<Surface>();
    side = g.side.get();
    side->width = color->extent.width;
    side->height = color->extent.height;
    side->pitch = side->width;
    side->slices = side->mips = 1;
    side->dim = 1;
    side->format = color->format;
    side->fmt = color->fmt;
    create_surface_image(side, false, color->extent);
    return side->image != VK_NULL_HANDLE;
}

struct PostPush {
    float strength;
    float saturation;
};

bool filter_in_place(Surface* color, uint32_t slice, Kind kind, bool linear, const PostPush* push) {
    if (!color || !color->image || !color->view || color->isDepth || color->fmt.depth || color->fmt.kind != FormatInfo::FLOAT)
        return false;
    if (color->imageType != VK_IMAGE_TYPE_2D || !(color->usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)) return false;
    if (slice >= color->arrayLayers) return false;
    if (linear && !linear_sampling(color->fmt.pixel)) return false;
    if (!ensure_side(color)) return false;
    const VkPipeline pipe = pipeline_for(kind, color->fmt.pixel);
    if (!pipe) return false;
    end_encoder();
    transition_image(color, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT);
    transition_image(g.side.get(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
    VkImageCopy region{};
    region.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, slice, 1};
    region.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    region.extent = {color->extent.width, color->extent.height, 1};
    vkCmdCopyImage(command_buffer(), color->image, color->layout, g.side->image, g.side->layout, 1, &region);
    mark_gpu_written(g.side.get());
    transition_image(g.side.get(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT);
    transition_image(color, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                     VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT);
    VkRenderingAttachmentInfo attachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    attachment.imageView = layer_view(color, slice);
    attachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    attachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea.extent = {color->extent.width, color->extent.height};
    rendering.layerCount = 1;
    rendering.colorAttachmentCount = 1;
    rendering.pColorAttachments = &attachment;
    auto cmd = command_buffer();
    begin_pass(cmd, rendering, one_color(color->fmt.pixel));
    R.rendering = true;
    R.passTracked = false;
    VkViewport viewport{0, 0, float(color->extent.width), float(color->extent.height), 0, 1};
    VkRect2D scissor{{0, 0}, {color->extent.width, color->extent.height}};
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    vkCmdSetScissor(cmd, 0, 1, &scissor);
    const VkPipelineLayout layout = kind == kFxaaPass ? g.fxaaLayout : g.postLayout;
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
    VkDescriptorSet set = VK_NULL_HANDLE;
    VkDescriptorSetAllocateInfo allocation{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    allocation.descriptorPool = R.descriptorPool;
    allocation.descriptorSetCount = 1;
    allocation.pSetLayouts = &g.descriptors;
    vk_check(vkAllocateDescriptorSets(R.device, &allocation, &set), "scene filter descriptor set");
    VkDescriptorImageInfo info{linear ? g.linear : g.nearest, g.side->view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    write.dstSet = set;
    write.dstBinding = 0;
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &info;
    vkUpdateDescriptorSets(R.device, 1, &write, 0, nullptr);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &set, 0, nullptr);
    if (push) vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(*push), push);
    vkCmdDraw(cmd, 3, 1, 0, 0);
    end_pass(cmd);
    R.rendering = false;
    R.passTracked = false;
    mark_gpu_written(color);
    return true;
}

bool fxaa_before_hud() { return fxaa_enabled() && !fxaa_over_hud(); }

bool post_active() {
    return post_color::sharpen_on(render::sharpen()) || post_color::vibrance_on(render::vibrance());
}

}  // namespace

bool tv_scene_smoothed() { return R.tvSmoothedFrame == R.frame; }

void on_layout_root(const uint32_t* regs, uint32_t pane) {
    static uint64_t seen = ~0ull;
    if (!regs || seen == R.frame) return;
    const uint32_t width = regs[mmCB_COLOR0_TILE] & 0xFFFF;
    const uint32_t height = regs[mmCB_COLOR0_FRAG];
    if (!hud_layout::tv_picture(width, height)) return;
    uint32_t slice = 0;
    Surface* color = color_target(regs, 0, &slice);
    if (!color || !color->image || color->isDepth || color->fmt.depth || color->fmt.kind != FormatInfo::FLOAT) return;
    seen = R.frame;
    static int named = 0;
    if (named < 2) {
        named++;
        LOG("[gfx] first TV layout root: pane %08X color %08X guest %ux%u image %ux%u", pane, color->addr, width, height,
            color->extent.width, color->extent.height);
    }
    if (fxaa_before_hud()) {
        if (filter_in_place(color, slice, kFxaaPass, true, nullptr)) {
            R.tvSmoothedFrame = R.frame;
            static int logged = 0;
            if (logged < 2) {
                logged++;
                LOG("[gfx] FXAA before the HUD: %08X %ux%u", color->addr, color->extent.width, color->extent.height);
            }
        } else {
            static int failed = 0;
            if (failed < 2) {
                failed++;
                LOG("[gfx] FXAA before the HUD skipped: %08X %ux%u", color->addr, color->extent.width, color->extent.height);
            }
        }
    } else if (fxaa_enabled() && fxaa_over_hud()) {
        static int logged = 0;
        if (logged < 1) {
            logged++;
            LOG("[gfx] NSMBU_FXAA_HUD=1: FXAA smooths the whole picture");
        }
    }
    if (!post_active()) return;
    PostPush push;
    const float sharp = render::sharpen();
    const float vivid = render::vibrance();
    push.strength = post_color::sharpen_on(sharp) ? sharp : 0.0f;
    push.saturation = post_color::vibrance_on(vivid) ? vivid : 1.0f;
    if (!filter_in_place(color, slice, kPostPass, false, &push)) {
        static int failed = 0;
        if (failed < 2) {
            failed++;
            LOG("[gfx] sharpening and colour not applied: %08X %ux%u", color->addr, color->extent.width, color->extent.height);
        }
        return;
    }
    static int logged = 0;
    static float last[2] = {-1.0f, -1.0f};
    if (logged < 2 || push.strength != last[0] || push.saturation != last[1]) {
        logged++;
        last[0] = push.strength;
        last[1] = push.saturation;
        LOG("[gfx] sharpening %.0f%%, colour %.0f%%, before the HUD: %08X %ux%u", push.strength * 100.0f, push.saturation * 100.0f,
            color->addr, color->extent.width, color->extent.height);
    }
}

}  // namespace gfxvk
