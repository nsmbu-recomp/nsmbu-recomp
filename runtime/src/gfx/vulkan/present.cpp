
#include "present.h"
#include "present_trim.h"
#include "backend.h"
#include "pass.h"
#include "shaders.h"
#include "shader_job.h"
#include "settings.h"
#include "gfx/hdr.h"
#include "scene_filter.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
#include "core/env.h"
namespace gfxvk {
namespace {
const char* vertexSource = R"glsl(#version 450
layout(location=0) out vec2 uv;
void main() {
 vec2 p=vec2((gl_VertexIndex<<1)&2,gl_VertexIndex&2);
 uv=p;
 gl_Position=vec4(p*2.0-1.0,0.0,1.0);
}
)glsl";
const char* fragmentSource = R"glsl(#version 450
layout(set=0,binding=0) uniform sampler2D image;
layout(location=0) in vec2 uv;
layout(location=0) out vec4 result;
layout(push_constant) uniform Params { int aa; int conv; float sharp; float foot; float alpha; float hdrWhite; float hdrPeak; float hdrExposure; float hdrHighlights; int pq; int hdrSdrCurve; int dither; } params;
float luma(vec3 c) { return dot(c,vec3(0.299,0.587,0.114)); }
// TPDF dither of the 8-bit output quantization (#69): the console's soft
// gradients band above 720p because each output level covers more pixels.
float ditherHash(vec2 p) {
 vec3 p3=fract(vec3(p.xyx)*0.1031);
 p3+=dot(p3,p3.yzx+33.33);
 return fract((p3.x+p3.y)*p3.z);
}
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
vec3 toLinear(vec3 c) {
 return mix(pow((c+0.055)/1.055,vec3(2.4)),c/12.92,lessThanEqual(c,vec3(0.04045)));
}
vec3 toSrgb(vec3 c) {
 return mix(1.055*pow(c,vec3(1.0/2.4))-0.055,c*12.92,lessThanEqual(c,vec3(0.0031308)));
}
void main() {
 vec2 size=vec2(textureSize(image,0)),at=uv;
 if(params.sharp>1.0) {
  vec2 t=at*size-0.5,i=floor(t),f=t-i;
  f=clamp((f-0.5)*params.sharp+0.5,0.0,1.0);at=(i+f+0.5)/size;
 }
 vec3 c;
 if(params.aa!=0)c=fxaa(at);
 else if(params.foot>1.25) {
  vec2 d=0.25*min(params.foot,4.0)/size;
  c=0.25*(texture(image,at+vec2(-d.x,-d.y)).rgb+texture(image,at+vec2(d.x,-d.y)).rgb+
          texture(image,at+vec2(-d.x,d.y)).rgb+texture(image,at+vec2(d.x,d.y)).rgb);
 }else c=texture(image,at).rgb;
 if(params.conv==1) {
  if(params.hdrWhite>0.0 && params.hdrSdrCurve!=2)
   c=pow(max(c,vec3(0.0)),vec3(params.hdrSdrCurve==1?2.4:2.2));
  else c=toLinear(clamp(c,0.0,1.0));
 }
 else if(params.conv==2)c=toSrgb(clamp(c,0.0,1.0));
 else if(params.hdrWhite>0.0 && params.hdrSdrCurve!=2) {
  c=pow(max(toSrgb(max(c,vec3(0.0))),vec3(0.0)),vec3(params.hdrSdrCurve==1?2.4:2.2));
 }
 if(params.hdrWhite>0.0) {
  c=max(c,vec3(0.0))*exp2(params.hdrExposure);
  float m=max(c.r,max(c.g,c.b));
  if(m>0.0) {
   float t=clamp((m-0.5)*2.0,0.0,1.0);
   float n=m*params.hdrWhite+(params.hdrPeak-params.hdrWhite)*params.hdrHighlights*t*t*(3.0-2.0*t);
   float knee=min(params.hdrWhite,params.hdrPeak*0.75);
   if(n>knee)n=knee+(params.hdrPeak-knee)*(1.0-exp(-(n-knee)/(params.hdrPeak-knee)));
   c*=n/(m*80.0);
  }
 }
 if(params.pq!=0) {
  const mat3 bt2020=mat3(0.6274040,0.0690970,0.0163916,0.3292820,0.9195400,0.0880132,0.0433136,0.0113612,0.8955950);
  vec3 y=pow(clamp(bt2020*c*(80.0/10000.0),0.0,1.0),vec3(0.1593017578125));
  c=pow((0.8359375+18.8515625*y)/(1.0+18.6875*y),vec3(78.84375));
 }
 if(params.dither!=0 && params.hdrWhite<=0.0 && params.pq==0) {
  float n=(ditherHash(gl_FragCoord.xy)-ditherHash(gl_FragCoord.xy+vec2(19.19,7.77)))*(1.0/255.0);
  if(params.dither==1)c+=vec3(n);
  else { vec3 s=toSrgb(clamp(c,0.0,1.0))+vec3(n); c=toLinear(clamp(s,0.0,1.0)); }
 }
 result=vec4(c,params.alpha);
}
)glsl";

const char* solidSource = R"glsl(#version 450
layout(location=0) in vec2 uv;
layout(location=0) out vec4 result;
layout(push_constant) uniform Params { vec4 color; } params;
void main() { result=params.color; }
)glsl";
struct PresentRect { float x,y,width,height,scale; };
struct PresentParams {
 int32_t aa,conv; float sharp,foot; float alpha=1;
 float hdrWhite=0,hdrPeak=0,hdrExposure=0,hdrHighlights=0;
 int32_t pq=0,hdrSdrCurve=0,dither=0;
};
static_assert(sizeof(PresentParams)==48);
static_assert(alignof(PresentParams)==4);
static_assert(offsetof(PresentParams,hdrSdrCurve)==40);
static_assert(offsetof(PresentParams,dither)==44);
PresentRect present_rect(VkExtent3D source,VkExtent2D target,int filter) {
 float scale=std::min(float(target.width)/source.width,float(target.height)/source.height);
 if(filter==2&&scale>=1)scale=std::floor(scale+1e-3f);
 const float width=source.width*scale,height=source.height*scale;
 return {(target.width-width)*0.5f,(target.height-height)*0.5f,width,height,scale};
}
PresentParams present_params(bool aa,int filter,float scale,bool sourceLinear,bool targetLinear) {
 return {aa?1:0,sourceLinear==targetLinear?0:targetLinear?1:2,
  filter==0||scale<=1?1:filter==1?scale:1e4f,scale<1?1/scale:1};
}
enum Kind : uint32_t { kImage, kImageBlend, kSolid, kImagePlain };
struct ScreenResources { bool drawable=false,captureTransfer=false; std::vector<VkImageView> views; Surface hdrTarget; };
struct PresentCapture {
 std::string path;
 uint64_t frame=0;
 bool enabled=false,done=false;
 Buffer buffer{};
 VkExtent2D extent{};
 VkFormat format=VK_FORMAT_UNDEFINED;
};
PresentCapture& present_capture() {
 static PresentCapture capture=[] {
  PresentCapture result;
  const char* path=env::PRESENT_CAPTURE_PATH();
  const char* frame=env::PRESENT_CAPTURE_FRAME();
  if(!path||!*path||!frame||!*frame)return result;
  uint64_t value=0;
  for(const char* p=frame;*p;++p) {
   if(*p<'0'||*p>'9')return result;
   const uint64_t digit=uint64_t(*p-'0');
   if(value>(UINT64_MAX-digit)/10)return result;
   value=value*10+digit;
  }
  result.path=path;result.frame=value;result.enabled=true;return result;
 }();
 return capture;
}
struct PresentResources {
 VkDevice device=VK_NULL_HANDLE;
 VkDescriptorSetLayout descriptors=VK_NULL_HANDLE;
 VkPipelineLayout layout=VK_NULL_HANDLE;
 VkSampler linear=VK_NULL_HANDLE,nearest=VK_NULL_HANDLE;
 std::unordered_map<uint64_t,VkPipeline> pipelines;
 std::unordered_map<Screen*,ScreenResources> screens;
};
PresentResources resources;
bool srgb_format(VkFormat format) {
 return format==VK_FORMAT_R8G8B8A8_SRGB || format==VK_FORMAT_B8G8R8A8_SRGB ||
        format==VK_FORMAT_A8B8G8R8_SRGB_PACK32;
}
VkShaderModule module(const char* source,bool vertex) {
 std::string error;auto words=vk::compile_glsl(source,vertex,&error);
 if(words.empty()||!error.empty())throw std::runtime_error("Vulkan presentation shader: "+error);
 VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};ci.codeSize=words.size()*4;ci.pCode=words.data();
 VkShaderModule result;vk_check(vkCreateShaderModule(R.device,&ci,nullptr,&result),"presentation shader");return result;
}
void ensure_resources() {
 if(resources.device && resources.device!=R.device)
  throw std::runtime_error("Vulkan presentation resources must be reset before device replacement");
 resources.device=R.device;
 if(!resources.descriptors) {
  VkDescriptorSetLayoutBinding binding{0,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr};
  VkDescriptorSetLayoutCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};ci.bindingCount=1;ci.pBindings=&binding;
  vk_check(vkCreateDescriptorSetLayout(R.device,&ci,nullptr,&resources.descriptors),"presentation descriptors");
 }
 if(!resources.layout) {
  VkPushConstantRange push{VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(PresentParams)};
  VkPipelineLayoutCreateInfo ci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};ci.setLayoutCount=1;ci.pSetLayouts=&resources.descriptors;ci.pushConstantRangeCount=1;ci.pPushConstantRanges=&push;
  vk_check(vkCreatePipelineLayout(R.device,&ci,nullptr,&resources.layout),"presentation layout");
 }
 for(auto filter:{VK_FILTER_LINEAR,VK_FILTER_NEAREST}) {
  auto& sampler=filter==VK_FILTER_LINEAR?resources.linear:resources.nearest;
  if(sampler)continue;
  VkSamplerCreateInfo ci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};ci.minFilter=ci.magFilter=filter;ci.mipmapMode=VK_SAMPLER_MIPMAP_MODE_NEAREST;
  ci.addressModeU=ci.addressModeV=ci.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;ci.maxLod=0;
  vk_check(vkCreateSampler(R.device,&ci,nullptr,&sampler),"presentation sampler");
 }
}
VkPipeline pipeline(VkFormat format,Kind kind=kImage) {
 ensure_resources();const uint64_t key=uint64_t(format)<<8|kind;
 if(auto it=resources.pipelines.find(key);it!=resources.pipelines.end())return it->second;
 VkShaderModule vs=VK_NULL_HANDLE,fs=VK_NULL_HANDLE;VkPipeline result=VK_NULL_HANDLE;
 try {
  const char* frag = kind == kSolid ? solidSource
      : kind == kImagePlain ? present_trim::plain_fragment_source() : fragmentSource;
  vs=module(vertexSource,true);fs=module(frag,false);
  VkPipelineShaderStageCreateInfo stages[2]{};
  for(int i=0;i<2;++i){stages[i].sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;stages[i].stage=i?VK_SHADER_STAGE_FRAGMENT_BIT:VK_SHADER_STAGE_VERTEX_BIT;stages[i].module=i?fs:vs;stages[i].pName="main";}
  VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};ia.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};vp.viewportCount=vp.scissorCount=1;
  VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};rs.polygonMode=VK_POLYGON_MODE_FILL;rs.cullMode=VK_CULL_MODE_NONE;rs.lineWidth=1;
  VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};ms.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT;
  VkPipelineColorBlendAttachmentState blend{};blend.colorWriteMask=15;
  if(kind==kImageBlend||kind==kSolid) {

   blend.blendEnable=VK_TRUE;blend.colorBlendOp=blend.alphaBlendOp=VK_BLEND_OP_ADD;
   blend.srcColorBlendFactor=blend.srcAlphaBlendFactor=VK_BLEND_FACTOR_SRC_ALPHA;
   blend.dstColorBlendFactor=blend.dstAlphaBlendFactor=VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
  }
  VkPipelineColorBlendStateCreateInfo bs{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};bs.attachmentCount=1;bs.pAttachments=&blend;
  VkDynamicState states[]={VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR};VkPipelineDynamicStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};ds.dynamicStateCount=2;ds.pDynamicStates=states;
  VkPipelineRenderingCreateInfo rendering{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};rendering.colorAttachmentCount=1;rendering.pColorAttachmentFormats=&format;
  VkGraphicsPipelineCreateInfo ci{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};ci.pNext=&rendering;apply_pipeline_pass(ci,rendering);ci.stageCount=2;ci.pStages=stages;ci.pVertexInputState=&vi;ci.pInputAssemblyState=&ia;ci.pViewportState=&vp;ci.pRasterizationState=&rs;ci.pMultisampleState=&ms;ci.pColorBlendState=&bs;ci.pDynamicState=&ds;ci.layout=resources.layout;
  const auto started=std::chrono::steady_clock::now();
  vk_check(vk::create_graphics_pipelines(R.device,R.pipelineCache,1,&ci,nullptr,&result),"presentation pipeline");
  R.pipelineCreateNs+=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-started).count();
  resources.pipelines.emplace(key,result);++R.pipelineCreates;R.pipelineCacheDirty=true;R.pipelineCacheChangedFrame=R.frame;
 }catch(...){if(result)vkDestroyPipeline(R.device,result,nullptr);if(vs)vkDestroyShaderModule(R.device,vs,nullptr);if(fs)vkDestroyShaderModule(R.device,fs,nullptr);throw;}
 vkDestroyShaderModule(R.device,vs,nullptr);vkDestroyShaderModule(R.device,fs,nullptr);return result;
}
}
void reset_present_screen(Screen& screen) {
 auto found=resources.screens.find(&screen);if(found==resources.screens.end())return;
 if(found->second.hdrTarget.image)destroy_surface_image(&found->second.hdrTarget);
 retire_image_views(found->second.views.data(),found->second.views.size());
 for(auto view:found->second.views)vkDestroyImageView(resources.device,view,nullptr);
 resources.screens.erase(found);
}
void prepare_present_screen(Screen& screen,bool colorAttachmentSupported,bool captureTransferSupported) {
 ensure_resources();reset_present_screen(screen);auto& state=resources.screens[&screen];state.drawable=colorAttachmentSupported;state.captureTransfer=captureTransferSupported;

 if(!state.drawable)return;
 state.views.reserve(screen.images.size());
 try {
  for(auto image:screen.images) {
   VkImageViewCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};ci.image=image;ci.viewType=VK_IMAGE_VIEW_TYPE_2D;ci.format=screen.swapFormat;ci.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
   VkImageView view;vk_check(vkCreateImageView(R.device,&ci,nullptr,&view),"presentation image view");state.views.push_back(view);
  }
 }catch(...){reset_present_screen(screen);throw;}
}
void reset_present_resources() {
 if(present_capture().buffer.buffer) { defer_buffer(present_capture().buffer);present_capture().buffer={}; }

 for(auto& [screen,state]:resources.screens){
  if(state.hdrTarget.image)destroy_surface_image(&state.hdrTarget);
  retire_image_views(state.views.data(),state.views.size());
  for(auto view:state.views)vkDestroyImageView(resources.device,view,nullptr);
 }
 for(auto [key,p]:resources.pipelines)vkDestroyPipeline(resources.device,p,nullptr);
 if(resources.linear)vkDestroySampler(resources.device,resources.linear,nullptr);
 if(resources.nearest)vkDestroySampler(resources.device,resources.nearest,nullptr);
 if(resources.layout)vkDestroyPipelineLayout(resources.device,resources.layout,nullptr);
 if(resources.descriptors)vkDestroyDescriptorSetLayout(resources.device,resources.descriptors,nullptr);
 resources={};
 reset_overlay_resources();
}

namespace {
const gfx::PresentPlan* currentPlan=nullptr;
bool linear_filtering(VkFormat format) {
 VkFormatProperties properties;vkGetPhysicalDeviceFormatProperties(R.physicalDevice,format,&properties);
 return properties.optimalTilingFeatures&VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
}
bool sampleable(const Surface& source) {
 VkFormatProperties properties;vkGetPhysicalDeviceFormatProperties(R.physicalDevice,source.fmt.pixel,&properties);
 return (properties.optimalTilingFeatures&VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) && (source.usage&VK_IMAGE_USAGE_SAMPLED_BIT);
}
bool output_dither() {
 const char* e=env::OUTPUT_DITHER();
 return !e||!*e||e[0]!='0';
}

void compose(VkImage image,VkImageView view,VkImageLayout& layout,VkExtent2D extent,VkFormat format,
             const std::vector<ComposeQuad>& quads,VkImageLayout finalLayout,int filter,bool fxaa,ImDrawData* overlay=nullptr,ResourceUse* use=nullptr,
             bool hdrOutput=false,bool pqEncode=false) {
 end_encoder();
 if(overlay)overlay_prepare(overlay);
 for(auto& q:quads)
  if(q.image)transition_image(q.image,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,VK_ACCESS_SHADER_READ_BIT);
 ResourceUse initial;
 if(!use) use=&initial;
 auto dependency=derive_dependency(*use,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                                   VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,layout!=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
 auto cmd=command_buffer();VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};barrier.oldLayout=layout;barrier.newLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
 barrier.srcQueueFamilyIndex=barrier.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;barrier.image=image;barrier.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
 barrier.srcAccessMask=narrow_barriers()?dependency.sourceAccess:VK_ACCESS_MEMORY_READ_BIT|VK_ACCESS_MEMORY_WRITE_BIT;barrier.dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
 vkCmdPipelineBarrier(cmd,narrow_barriers()?dependency.source:VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,0,0,nullptr,0,nullptr,1,&barrier);
 VkRenderingAttachmentInfo attachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};attachment.imageView=view;attachment.imageLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;attachment.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;attachment.storeOp=VK_ATTACHMENT_STORE_OP_STORE;
 attachment.clearValue.color.float32[3]=1;
 present_trim::Rect screen{0, 0, int(extent.width), int(extent.height)};
 std::vector<char> skip(quads.size());
 std::vector<present_trim::Rect> opaque;
 if (present_trim::hidden() || present_trim::clear()) {
  for (size_t i = quads.size(); i-- > 0;) {
   const auto& q = quads[i];
   if (q.box.w <= 0 || q.box.h <= 0 || q.solid || !q.image || !q.image->view || q.alpha < 0.999f) continue;
   const auto px = present_trim::pixels(q.box.x, q.box.y, q.box.w, q.box.h, screen);
   if (present_trim::hidden() && present_trim::covers(opaque, px)) skip[i] = 1;
   else opaque.push_back(px);
  }
  if (present_trim::clear() && present_trim::covers(opaque, extent.width, extent.height))
   attachment.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
 }
 VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};rendering.renderArea.extent=extent;rendering.layerCount=1;rendering.colorAttachmentCount=1;rendering.pColorAttachments=&attachment;
 begin_pass(cmd,rendering,one_color(format));R.rendering=true;R.passTracked=false;
 VkRect2D scissor{{0,0},extent};vkCmdSetScissor(cmd,0,1,&scissor);
 const bool targetLinear=srgb_format(format)||hdrOutput||pqEncode;
 const float whiteScale=hdrOutput?std::min(hdr::menuWhite.load(),hdr::parameters().peak)/80.0f:1.0f;
 for(size_t qi=0; qi<quads.size(); ++qi) {
  auto& q=quads[qi];
  if(q.box.w<=0||q.box.h<=0||skip[qi])continue;
  VkViewport viewport{q.box.x,q.box.y,q.box.w,q.box.h,0,1};vkCmdSetViewport(cmd,0,1,&viewport);
  if(q.solid) {
   vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline(format,kSolid));
   PresentParams params{};float color[4];memcpy(color,q.color,16);
   if(hdrOutput)for(int i=0;i<3;++i)color[i]*=whiteScale;
   memcpy(&params,color,16);
   vkCmdPushConstants(cmd,resources.layout,VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(params),&params);vkCmdDraw(cmd,3,1,0,0);
   continue;
  }
  if(!q.image||!q.image->view)continue;
  const bool blend=q.alpha<0.999f;
  const float scale=std::min(q.box.w/q.image->extent.width,q.box.h/q.image->extent.height);
  const bool sourceLinear=q.sourceLinear||srgb_format(q.image->fmt.pixel);
  const bool linear=linear_filtering(q.image->fmt.pixel);
  auto params=present_params(fxaa&&linear,filter,scale,sourceLinear,targetLinear);params.alpha=q.alpha;
  if(hdrOutput) {
   const auto h=hdr::parameters();params.hdrWhite=h.paper;params.hdrPeak=h.peak;
   params.hdrExposure=h.exposure;params.hdrHighlights=h.highlights;params.hdrSdrCurve=hdr::sdrCurve.load();
  }
  params.pq=pqEncode?1:0;
  if(output_dither() && !hdrOutput && !pqEncode) {
   // dither==1: c is already in the quantized (sRGB) domain; 2: linear, the
   // hardware sRGB-encodes, so perturb through the transfer curve.
   const bool cSrgb=params.conv==2||(params.conv==0&&!sourceLinear);
   params.dither=cSrgb?1:2;
  }
  const bool plain=!blend && present_trim::shader() && present_trim::plain_params(params.aa, params.sharp, params.foot)
      && params.hdrWhite<=0 && params.pq==0;
  vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline(format,blend?kImageBlend:plain?kImagePlain:kImage));
  VkDescriptorSet set;VkDescriptorSetAllocateInfo allocation{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};allocation.descriptorPool=R.descriptorPool;allocation.descriptorSetCount=1;allocation.pSetLayouts=&resources.descriptors;
  vk_check(vkAllocateDescriptorSets(R.device,&allocation,&set),"presentation descriptor set");
  VkDescriptorImageInfo info{linear?resources.linear:resources.nearest,q.image->view,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};write.dstSet=set;write.dstBinding=0;write.descriptorCount=1;write.descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;write.pImageInfo=&info;
  vkUpdateDescriptorSets(R.device,1,&write,0,nullptr);vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,resources.layout,0,1,&set,0,nullptr);
  vkCmdPushConstants(cmd,resources.layout,VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(params),&params);vkCmdDraw(cmd,3,1,0,0);
 }
 if(overlay)overlay_draw(overlay,cmd,format,extent,targetLinear,whiteScale);
 end_pass(cmd);
 barrier.oldLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;barrier.newLayout=finalLayout;barrier.srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;barrier.dstAccessMask=0;
 vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,0,0,nullptr,0,nullptr,1,&barrier);layout=finalLayout;
 R.rendering=false;R.passTracked=false;
}
}

void set_present_plan(const gfx::PresentPlan* plan) { currentPlan=plan; }
namespace { ImDrawData* overlayDraw=nullptr; }
void set_overlay_draw(ImDrawData* draw) { overlayDraw=draw; }

std::vector<ComposeQuad> screen_quads(Screen& screen,VkExtent2D target,int& filter) {
 std::vector<ComposeQuad> quads;
 filter=scale_filter();
 if(!screen.scan||!screen.scan->image)return quads;
 if(currentPlan) {

  filter=currentPlan->filter;
  if(&screen==&R.drc) {
   ComposeQuad q;q.image=R.drc.scan.get();q.sourceLinear=R.drc.srgb.load();
   q.box=gfx::display_layout(float(target.width),float(target.height),float(q.image->extent.width),float(q.image->extent.height));
   quads.push_back(q);return quads;
  }
  gfx::PresentPlan p=*currentPlan;
  Surface* drc=R.drc.scan&&R.drc.scan->image?R.drc.scan.get():nullptr;
  if(p.dw!=float(target.width)||p.dh!=float(target.height))
   p=gfx::display_plan_for(p,float(target.width),float(target.height),float(screen.scan->extent.width),float(screen.scan->extent.height),
                          drc?float(drc->extent.width):0,drc?float(drc->extent.height):0);
  ComposeQuad tv;tv.image=screen.scan.get();tv.sourceLinear=screen.srgb.load();tv.box=p.tv;quads.push_back(tv);
  if(p.pip_on&&drc) {
   const float op=p.pip_opacity,bw=std::max(1.0f,std::round(p.pip.w/200.0f));
   ComposeQuad frame;frame.solid=true;frame.color[3]=0.6f*op;
   frame.box={p.pip.x-bw,p.pip.y-bw,p.pip.w+2*bw,p.pip.h+2*bw};quads.push_back(frame);
   ComposeQuad pip;pip.image=drc;pip.sourceLinear=R.drc.srgb.load();pip.box=p.pip;pip.alpha=op;quads.push_back(pip);
  }
  if(p.button.w>0) {

   const gfx::Box& t=p.button;
   ComposeQuad b;b.solid=true;b.color[3]=0.45f;b.box={t.x,t.y,t.w,t.h};quads.push_back(b);
   for(int i=0;i<2;i++) {
    ComposeQuad s;s.solid=true;s.color[0]=s.color[1]=s.color[2]=0.9f;s.color[3]=0.8f;
    s.box={t.x+t.w*(i?0.45f:0.15f),t.y+t.h*(i?0.45f:0.2f),t.w*0.4f,t.h*0.32f};quads.push_back(s);
   }
   if(p.button_dot) {
    const bool on=p.button_dot==1;
    ComposeQuad d;d.solid=true;d.color[0]=on?0.2f:0.95f;d.color[1]=on?0.85f:0.8f;d.color[2]=on?0.3f:0.15f;d.color[3]=0.95f;
    d.box={t.x+t.w*0.72f,t.y+t.h*0.06f,t.w*0.22f,t.h*0.22f};quads.push_back(d);
   }
  }
  return quads;
 }

 const auto rect=present_rect(screen.scan->extent,target,filter);
 ComposeQuad q;q.image=screen.scan.get();q.sourceLinear=screen.srgb.load();q.box={rect.x,rect.y,rect.width,rect.height};quads.push_back(q);
 return quads;
}

bool present_fxaa(const Screen& screen) { return fxaa_enabled() && !(&screen == &R.tv && tv_scene_smoothed()); }

bool draw_present_screen(Screen& screen,uint32_t imageIndex) {
 auto found=resources.screens.find(&screen);
 if(found==resources.screens.end()||!found->second.drawable) {
  if(screen.hdrOutput){hdr::fall_back_to_sdr();screen.resize=true;}
  screen.hdrCompositionReady=false;
  if(&screen==&R.tv) {
   set_graphics_feature_available(GraphicsFeature::FXAA,false);
   set_graphics_feature_available(GraphicsFeature::ScaleFilter,false);
  }
  if(fxaa_enabled())throw std::runtime_error("FXAA requires color-attachment presentation support");
  if(scale_filter()!=0)throw std::runtime_error("Sharp/integer filtering requires shader presentation support");
  return false;
 }
 auto& source=*screen.scan;
 if(!sampleable(source)) {
  if(&screen==&R.tv) {
   set_graphics_feature_available(GraphicsFeature::FXAA,false);
   set_graphics_feature_available(GraphicsFeature::ScaleFilter,false);
  }
  throw std::runtime_error("Scan-buffer format cannot be sampled for shader presentation");
 }
 const bool linear=linear_filtering(source.fmt.pixel);
 if(&screen==&R.tv) {
  set_graphics_feature_available(GraphicsFeature::FXAA,linear);
  set_graphics_feature_available(GraphicsFeature::ScaleFilter,linear);
 }
 if(fxaa_enabled()&&!linear)throw std::runtime_error("FXAA requires linear scan-buffer filtering");
 int filter=0;auto quads=screen_quads(screen,screen.swapExtent,filter);
 screen.hdrScanBounded=std::all_of(quads.begin(),quads.end(),[](const ComposeQuad& q) {
  return q.solid || !q.image || q.box.w<=0 || q.box.h<=0 || bounded_color_format(q.image->fmt.pixel);
 });
 screen.hdrCompositionReady=true;
 auto* overlay=&screen==&R.tv?overlayDraw:nullptr;
 if(screen.hdrPq) {
  auto& linear=found->second.hdrTarget;
  const auto extent=screen.swapExtent;
  if(linear.image&&(linear.width!=extent.width||linear.height!=extent.height))destroy_surface_image(&linear);
  if(!linear.image) {
   linear.width=linear.pitch=extent.width;linear.height=extent.height;linear.slices=linear.mips=1;linear.dim=1;
   linear.format=0x820;linear.fmt=format_info(0x820,false);
   create_surface_image(&linear,true,VkExtent3D{extent.width,extent.height,1});
  }
  compose(linear.image,linear.view,linear.layout,extent,linear.fmt.pixel,quads,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
          filter,present_fxaa(screen),overlay,&linear.use,true);
  ComposeQuad q;q.image=&linear;q.sourceLinear=true;q.box={0,0,float(extent.width),float(extent.height)};
  compose(screen.images.at(imageIndex),found->second.views.at(imageIndex),screen.layouts.at(imageIndex),extent,screen.swapFormat,
          {q},VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,0,false,nullptr,&screen.imageUses.at(imageIndex),false,true);
  return true;
 }
 compose(screen.images.at(imageIndex),found->second.views.at(imageIndex),screen.layouts.at(imageIndex),screen.swapExtent,screen.swapFormat,
         quads,VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,filter,present_fxaa(screen),overlay,&screen.imageUses.at(imageIndex),screen.hdrOutput);
 return true;
}

void test_hdr_presentation() {
 Surface source,target,pqTarget,linearTarget,sdrTarget;Buffer readback;
 const int savedCurve=hdr::sdrCurve.load();
 auto init=[](Surface& s,uint32_t f) {
  s.width=s.height=s.pitch=4;s.slices=s.mips=1;s.dim=1;s.format=f;s.fmt=format_info(f,false);
  create_surface_image(&s,true,VkExtent3D{4,4,1});
 };
 try {
  init(source,0x823);init(target,0x823);init(pqTarget,0x823);init(linearTarget,0x820);init(sdrTarget,0x41a);
  readback=create_readback_buffer(4*4*16);
  const auto hp=hdr::parameters();
  for(auto c:{std::array<float,3>{0,0,0},{.05f,.05f,.05f},{.5f,.5f,.5f},{1,1,1},{.05f,.4f,1}}) {
   std::array<uint8_t,64> baseline{};
   for(int curve=0;curve<3;++curve) {
    hdr::sdrCurve=curve;
    transition_image(&source,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT);
    VkClearColorValue value{{c[0],c[1],c[2],1}};VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
    vkCmdClearColorImage(command_buffer(),source.image,source.layout,&value,1,&range);
    mark_gpu_written(&source);
    ComposeQuad q;q.image=&source;q.sourceLinear=false;q.box={0,0,4,4};
    compose(sdrTarget.image,sdrTarget.view,sdrTarget.layout,{4,4},sdrTarget.fmt.pixel,{q},VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,0,false,nullptr,&sdrTarget.use);
    transition_image(&sdrTarget,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_READ_BIT);
    transition_buffer(readback,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT);
    VkBufferImageCopy copy{};copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};copy.imageExtent={4,4,1};
    vkCmdCopyImageToBuffer(command_buffer(),sdrTarget.image,sdrTarget.layout,readback.buffer,1,&copy);
    transition_buffer(readback,VK_PIPELINE_STAGE_HOST_BIT,VK_ACCESS_HOST_READ_BIT);flush();
    const auto* pixels=static_cast<const uint8_t*>(readback.mapped);
    for(size_t i=0;i<baseline.size();++i) {
     if(curve==0)baseline[i]=pixels[i];
     else if(pixels[i]!=baseline[i])throw std::runtime_error("HDR curve changed SDR sRGB output bytes");
     if(i%4<3 && std::abs(int(pixels[i])-int(std::lround(c[i%4]*255)))>1)
      throw std::runtime_error("SDR sRGB presentation did not preserve encoded input");
    }
   }
  }
  for(bool sourceLinear:{false,true})for(int curve=0;curve<3;++curve)for(bool pq:{false,true})
  for(auto c:{std::array<float,3>{0,0,0},{0.05f,0.05f,0.05f},{0.5f,0.5f,0.5f},{1,1,1},{0.05f,0.4f,1},{1.2f,0.4f,0.05f}}) {
   if(sourceLinear && c[0]>1)continue;
   hdr::sdrCurve=curve;
   transition_image(&source,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT);
   const auto sampled=sourceLinear?hdr::decode(c,hdr::SdrCurve::Srgb):c;
   VkClearColorValue value{{sampled[0],sampled[1],sampled[2],1}};VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
   vkCmdClearColorImage(command_buffer(),source.image,source.layout,&value,1,&range);
   mark_gpu_written(&source);
   ComposeQuad q;q.image=&source;q.sourceLinear=sourceLinear;q.box={0,0,4,4};
   auto& mapped=pq?linearTarget:target;
   compose(mapped.image,mapped.view,mapped.layout,{4,4},mapped.fmt.pixel,{q},VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,0,false,nullptr,&mapped.use,true);
   Surface* output=&mapped;
   if(pq) {
    ComposeQuad encoded;encoded.image=&mapped;encoded.sourceLinear=true;encoded.box={0,0,4,4};
    compose(pqTarget.image,pqTarget.view,pqTarget.layout,{4,4},pqTarget.fmt.pixel,{encoded},VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,0,false,nullptr,&pqTarget.use,false,true);
    output=&pqTarget;
   }
   transition_image(output,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_READ_BIT);
   transition_buffer(readback,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT);
   VkBufferImageCopy copy{};copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};copy.imageExtent={4,4,1};
   vkCmdCopyImageToBuffer(command_buffer(),output->image,output->layout,readback.buffer,1,&copy);
   transition_buffer(readback,VK_PIPELINE_STAGE_HOST_BIT,VK_ACCESS_HOST_READ_BIT);flush();
   auto expected=hdr::map(hdr::decode(c,static_cast<hdr::SdrCurve>(curve)),hp);
   if(pq)expected=hdr::encode_pq(expected);
   auto* pixels=static_cast<const float*>(readback.mapped);
   const auto metadata=hdr::metadata(hp,hdr::menuWhite.load(),bounded_color_format(source.fmt.pixel));
   for(int i=0;i<16;++i)for(int k=0;k<3;++k) {
    if(!std::isfinite(pixels[i*4+k]) || std::abs(pixels[i*4+k]-expected[k])>(pq?0.0002f:0.00002f))
     throw std::runtime_error("HDR shader readback differs from calibrated scRGB mapping");
    if(!pq && pixels[i*4+k]*80>metadata.maxCll+0.01f)
     throw std::runtime_error("HDR float scan exceeds advertised Max CLL");
   }
  }
  for(auto c:{std::array<float,3>{0,0,0},{1,1,1},{12.5f,12.5f,12.5f},{200,200,200},{0.05f,0.4f,1}}) {
   transition_image(&source,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT);
   VkClearColorValue value{{c[0],c[1],c[2],1}};VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
   vkCmdClearColorImage(command_buffer(),source.image,source.layout,&value,1,&range);
   mark_gpu_written(&source);
   ComposeQuad q;q.image=&source;q.sourceLinear=true;q.box={0,0,4,4};
   compose(target.image,target.view,target.layout,{4,4},target.fmt.pixel,{q},VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,0,false,nullptr,&target.use,false,true);
   transition_image(&target,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_READ_BIT);
   transition_buffer(readback,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT);
   VkBufferImageCopy copy{};copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};copy.imageExtent={4,4,1};
   vkCmdCopyImageToBuffer(command_buffer(),target.image,target.layout,readback.buffer,1,&copy);
   transition_buffer(readback,VK_PIPELINE_STAGE_HOST_BIT,VK_ACCESS_HOST_READ_BIT);flush();
   auto expected=hdr::encode_pq(c);auto* pixels=static_cast<const float*>(readback.mapped);
   for(int i=0;i<16;++i)for(int k=0;k<3;++k)
    if(!std::isfinite(pixels[i*4+k]) || std::abs(pixels[i*4+k]-expected[k])>0.002f)
     throw std::runtime_error("HDR10 shader readback differs from the PQ encoding");
  }
  fprintf(stderr,"[renderer smoke] HDR three SDR curves: black/near-black/grey/white/hue through scRGB and two-pass HDR10 PQ readback passed\n");
 } catch(...) {
  hdr::sdrCurve=savedCurve;
  if(pqTarget.image)destroy_surface_image(&pqTarget);
  if(linearTarget.image)destroy_surface_image(&linearTarget);
  if(sdrTarget.image)destroy_surface_image(&sdrTarget);
  if(readback.buffer)defer_buffer(readback);
  if(source.image)destroy_surface_image(&source);if(target.image)destroy_surface_image(&target);throw;
 }
 hdr::sdrCurve=savedCurve;
 defer_buffer(readback);destroy_surface_image(&source);destroy_surface_image(&target);
 destroy_surface_image(&pqTarget);destroy_surface_image(&linearTarget);destroy_surface_image(&sdrTarget);
}

std::vector<uint8_t> compose_offscreen(Screen& screen,uint32_t width,uint32_t height,bool srgb) {
 if(!width||!height)return {};
 Surface target;target.width=width;target.height=height;target.format=srgb?0x41a:0x1a;target.fmt=format_info(target.format,false);
 create_surface_image(&target,true,VkExtent3D{width,height,1});
 std::vector<uint8_t> rgba;
 try {
  int filter=0;auto quads=screen_quads(screen,VkExtent2D{width,height},filter);
  compose(target.image,target.view,target.layout,VkExtent2D{width,height},target.fmt.pixel,quads,
          VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,filter,present_fxaa(screen),&screen==&R.tv?overlayDraw:nullptr,&target.use);
  rgba=read_surface_rgba(target,false);
 }catch(...){destroy_surface_image(&target);throw;}
 destroy_surface_image(&target);
 return rgba;
}

bool record_screenshot(Screen& screen,Buffer& buffer,uint32_t& width,uint32_t& height,bool& bgra) {
 if(!screen.scan||!screen.scan->image||!sampleable(*screen.scan))return false;
 width=screen.scan->extent.width;height=screen.scan->extent.height;
 if(!width||!height)return false;
 const bool srgb=screen.srgb.load();
 Surface target;target.width=width;target.height=height;target.format=srgb?0x41a:0x1a;target.fmt=format_info(target.format,false);

 const VkFormat sf=R.tv.swapchain?R.tv.swapFormat:VK_FORMAT_UNDEFINED;
 if(sf==VK_FORMAT_B8G8R8A8_UNORM||sf==VK_FORMAT_B8G8R8A8_SRGB||sf==VK_FORMAT_R8G8B8A8_UNORM||sf==VK_FORMAT_R8G8B8A8_SRGB)
  target.fmt.pixel=sf;
 bgra=target.fmt.pixel==VK_FORMAT_B8G8R8A8_UNORM||target.fmt.pixel==VK_FORMAT_B8G8R8A8_SRGB;
 create_surface_image(&target,true,VkExtent3D{width,height,1});
 try {
  ComposeQuad q;q.image=screen.scan.get();q.sourceLinear=screen.srgb.load();q.box={0,0,float(width),float(height)};
  compose(target.image,target.view,target.layout,VkExtent2D{width,height},target.fmt.pixel,{q},
          VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,0,present_fxaa(screen),nullptr,&target.use);
  buffer=create_readback_buffer(VkDeviceSize(width)*height*4);
  transition_image(&target,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_READ_BIT);
  auto cmd=command_buffer();
  VkBufferImageCopy region{};region.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};region.imageExtent={width,height,1};
  vkCmdCopyImageToBuffer(cmd,target.image,target.layout,buffer.buffer,1,&region);
  derive_dependency(buffer.use,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT);
  transition_buffer(buffer,VK_PIPELINE_STAGE_HOST_BIT,VK_ACCESS_HOST_READ_BIT);
 }catch(...){destroy_surface_image(&target);if(buffer.buffer){defer_buffer(buffer);buffer={};}throw;}
 destroy_surface_image(&target);
 return true;
}

namespace {
struct Signature {
 VkImage mip=VK_NULL_HANDLE,signatureImage=VK_NULL_HANDLE;VkDeviceMemory mipMemory=VK_NULL_HANDLE,smallMemory=VK_NULL_HANDLE;
 uint32_t width=0,height=0,levels=0;Buffer buffer{};bool pending=false,linear=false;
};
Signature signatures[2];
void make_image(VkImage& image,VkDeviceMemory& memory,uint32_t w,uint32_t h,uint32_t levels) {
 VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};ci.imageType=VK_IMAGE_TYPE_2D;ci.format=VK_FORMAT_R8G8B8A8_UNORM;ci.extent={w,h,1};ci.mipLevels=levels;ci.arrayLayers=1;
 ci.samples=VK_SAMPLE_COUNT_1_BIT;ci.tiling=VK_IMAGE_TILING_OPTIMAL;ci.usage=VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT;ci.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED;
 vk_check(vkCreateImage(R.device,&ci,nullptr,&image),"signature image");
 VkMemoryRequirements req;vkGetImageMemoryRequirements(R.device,image,&req);
 VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};ai.allocationSize=req.size;ai.memoryTypeIndex=memory_type(req.memoryTypeBits,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
 vk_check(vkAllocateMemory(R.device,&ai,nullptr,&memory),"signature memory");vk_check(vkBindImageMemory(R.device,image,memory,0),"signature bind");
}
void level_barrier(VkCommandBuffer cmd,VkImage image,uint32_t level,VkImageLayout from,VkImageLayout to,VkAccessFlags src,VkAccessFlags dst) {
 VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};b.oldLayout=from;b.newLayout=to;b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
 b.image=image;b.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,level,1,0,1};b.srcAccessMask=src;b.dstAccessMask=dst;
 vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT|VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&b);
}
}

bool record_signature(int slot,Surface& source,bool sourceLinear) {
 VkFormatProperties properties;vkGetPhysicalDeviceFormatProperties(R.physicalDevice,source.fmt.pixel,&properties);
 if(!(properties.optimalTilingFeatures&VK_FORMAT_FEATURE_BLIT_SRC_BIT)||source.fmt.kind!=FormatInfo::FLOAT)return false;
 auto& g=signatures[slot];
 const uint32_t w=source.extent.width,h=source.extent.height;
 if(g.width!=w||g.height!=h||!g.mip) {
  if(g.mip){vkDestroyImage(R.device,g.mip,nullptr);vkFreeMemory(R.device,g.mipMemory,nullptr);g.mip=VK_NULL_HANDLE;}
  uint32_t levels=1;while((w>>levels)>=uint32_t(gfx::kSignatureW)&&(h>>levels)>=1)levels++;
  make_image(g.mip,g.mipMemory,w,h,levels);g.width=w;g.height=h;g.levels=levels;
 }
 if(!g.signatureImage) {
  make_image(g.signatureImage,g.smallMemory,gfx::kSignatureW,gfx::kSignatureH,1);
  g.buffer=create_readback_buffer(gfx::kSignatureW*gfx::kSignatureH*4);
 }
 transition_image(&source,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_READ_BIT);
 auto cmd=command_buffer();
 const VkAccessFlags W=VK_ACCESS_TRANSFER_WRITE_BIT,Rd=VK_ACCESS_TRANSFER_READ_BIT;
 level_barrier(cmd,g.mip,0,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,0,W);
 VkImageBlit blit{};blit.srcSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};blit.dstSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
 blit.srcOffsets[1]={int(w),int(h),1};blit.dstOffsets[1]={int(w),int(h),1};
 vkCmdBlitImage(cmd,source.image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,g.mip,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&blit,VK_FILTER_NEAREST);
 for(uint32_t l=1;l<g.levels;l++) {
  level_barrier(cmd,g.mip,l-1,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,W,Rd);
  level_barrier(cmd,g.mip,l,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,0,W);
  VkImageBlit b{};b.srcSubresource={VK_IMAGE_ASPECT_COLOR_BIT,l-1,0,1};b.dstSubresource={VK_IMAGE_ASPECT_COLOR_BIT,l,0,1};
  b.srcOffsets[1]={int(std::max(w>>(l-1),1u)),int(std::max(h>>(l-1),1u)),1};b.dstOffsets[1]={int(std::max(w>>l,1u)),int(std::max(h>>l,1u)),1};
  vkCmdBlitImage(cmd,g.mip,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,g.mip,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&b,VK_FILTER_LINEAR);
 }
 const uint32_t last=g.levels-1;
 level_barrier(cmd,g.mip,last,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,W,Rd);
 level_barrier(cmd,g.signatureImage,0,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,0,W);
 VkImageBlit b{};b.srcSubresource={VK_IMAGE_ASPECT_COLOR_BIT,last,0,1};b.dstSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
 b.srcOffsets[1]={int(std::max(w>>last,1u)),int(std::max(h>>last,1u)),1};b.dstOffsets[1]={int(gfx::kSignatureW),int(gfx::kSignatureH),1};
 vkCmdBlitImage(cmd,g.mip,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,g.signatureImage,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&b,VK_FILTER_LINEAR);
 level_barrier(cmd,g.signatureImage,0,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,W,Rd);
 VkBufferImageCopy copy{};copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};copy.imageExtent={gfx::kSignatureW,gfx::kSignatureH,1};
 vkCmdCopyImageToBuffer(cmd,g.signatureImage,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,g.buffer.buffer,1,&copy);
 derive_dependency(g.buffer.use,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT);
 transition_buffer(g.buffer,VK_PIPELINE_STAGE_HOST_BIT,VK_ACCESS_HOST_READ_BIT);

 g.linear=sourceLinear||srgb_format(source.fmt.pixel);g.pending=true;
 return true;
}

std::vector<float> read_signature(int slot) {
 auto& g=signatures[slot];
 if(!g.pending)return {};
 g.pending=false;
 const auto* px=static_cast<const uint8_t*>(g.buffer.mapped);
 std::vector<float> v(gfx::kSignatureW*gfx::kSignatureH);
 auto enc=[&](uint8_t c) {
  float x=c/255.0f;
  if(g.linear)x=x<=0.0031308f?x*12.92f:1.055f*std::pow(x,1/2.4f)-0.055f;
  return x;
 };
 for(size_t i=0;i<v.size();i++)v[i]=0.299f*enc(px[i*4])+0.587f*enc(px[i*4+1])+0.114f*enc(px[i*4+2]);
 return v;
}
void reset_signatures() {
 for(auto& g:signatures) {
  if(g.mip){vkDestroyImage(R.device,g.mip,nullptr);vkFreeMemory(R.device,g.mipMemory,nullptr);}
  if(g.signatureImage){vkDestroyImage(R.device,g.signatureImage,nullptr);vkFreeMemory(R.device,g.smallMemory,nullptr);}
  if(g.buffer.buffer)defer_buffer(g.buffer);
  g=Signature{};
 }
}

bool present_capture_requested() { return present_capture().enabled; }
void record_present_capture(Screen& screen,uint32_t imageIndex) {
 auto& capture=present_capture();
 if(!capture.enabled||capture.done||&screen!=&R.tv||R.frame<capture.frame)return;
 capture.done=true;
 auto found=resources.screens.find(&screen);
 if(found==resources.screens.end()||!found->second.captureTransfer) {
  std::fprintf(stderr,"[vulkan present] capture unavailable: swapchain lacks transfer-source support\n");return;
 }
 if(screen.swapFormat!=VK_FORMAT_R8G8B8A8_UNORM && screen.swapFormat!=VK_FORMAT_R8G8B8A8_SRGB &&
    screen.swapFormat!=VK_FORMAT_B8G8R8A8_UNORM && screen.swapFormat!=VK_FORMAT_B8G8R8A8_SRGB) {
  std::fprintf(stderr,"[vulkan present] capture unsupported swap format %d\n",int(screen.swapFormat));return;
 }
 try {
  const size_t width=screen.swapExtent.width,height=screen.swapExtent.height;
  if(!width||!height||width>std::numeric_limits<size_t>::max()/height/4)
   throw std::runtime_error("invalid swap-image capture dimensions");
  capture.buffer=create_readback_buffer(width*height*4);
  capture.extent=screen.swapExtent;capture.format=screen.swapFormat;
  auto cmd=command_buffer();VkImageMemoryBarrier image{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
  image.oldLayout=screen.layouts.at(imageIndex);image.newLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
  image.srcQueueFamilyIndex=image.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
  image.image=screen.images.at(imageIndex);image.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
  auto dependency=derive_dependency(screen.imageUses.at(imageIndex),VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_READ_BIT,true);
  image.srcAccessMask=narrow_barriers()?dependency.sourceAccess:VK_ACCESS_MEMORY_WRITE_BIT;image.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT;
  vkCmdPipelineBarrier(cmd,narrow_barriers()?dependency.source:VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&image);
  VkBufferImageCopy copy{};copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};copy.imageExtent={uint32_t(width),uint32_t(height),1};
  vkCmdCopyImageToBuffer(cmd,image.image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,capture.buffer.buffer,1,&copy);
  derive_dependency(capture.buffer.use,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT);
  transition_buffer(capture.buffer,VK_PIPELINE_STAGE_HOST_BIT,VK_ACCESS_HOST_READ_BIT);
  image.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;image.newLayout=VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
  image.srcAccessMask=VK_ACCESS_TRANSFER_READ_BIT;image.dstAccessMask=0;
  vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,0,0,nullptr,0,nullptr,1,&image);
  screen.layouts[imageIndex]=image.newLayout;
 }catch(const std::exception& error) {
  if(capture.buffer.buffer){defer_buffer(capture.buffer);capture.buffer={};}
  std::fprintf(stderr,"[vulkan present] capture failed: %s\n",error.what());
 }
}
void finish_present_capture(Screen& screen) {
 auto& capture=present_capture();if(&screen!=&R.tv||!capture.buffer.buffer)return;

 try {
  const size_t count=size_t(capture.extent.width)*capture.extent.height;
  const auto* raw=static_cast<const uint8_t*>(capture.buffer.mapped);std::vector<uint8_t> rgba(count*4);
  const bool bgra=capture.format==VK_FORMAT_B8G8R8A8_UNORM||capture.format==VK_FORMAT_B8G8R8A8_SRGB;
  for(size_t i=0;i<count;++i){rgba[4*i]=raw[4*i+(bgra?2:0)];rgba[4*i+1]=raw[4*i+1];rgba[4*i+2]=raw[4*i+(bgra?0:2)];rgba[4*i+3]=255;}

  write_rgba_png(capture.path,capture.extent.width,capture.extent.height,rgba);
  std::fprintf(stderr,"[vulkan present] wrote actual swap image %s (%ux%u, frame %llu, FXAA %d, filter %d)\n",
      capture.path.c_str(),capture.extent.width,capture.extent.height,(unsigned long long)R.frame,int(fxaa_enabled()),scale_filter());
 }catch(const std::exception& error){std::fprintf(stderr,"[vulkan present] capture failed: %s\n",error.what());}
 defer_buffer(capture.buffer);capture.buffer={};
}

}
