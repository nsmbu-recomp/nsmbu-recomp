#include "present_trim.h"
#include "rendering_path.h"
#include "core/env.h"
#include "core/runtime.h"
#include <cstdlib>

namespace gfxvk::present_trim {
namespace {
const char* kPlain = R"glsl(#version 450
layout(set=0,binding=0) uniform sampler2D image;
layout(location=0) in vec2 uv;
layout(location=0) out vec4 result;
layout(push_constant) uniform Params { int aa; int conv; float sharp; float foot; float alpha; float hdrWhite; float hdrPeak; float hdrExposure; float hdrHighlights; int pq; int hdrSdrCurve; int dither; } params;
vec3 toLinear(vec3 c) {
 return mix(pow((c+0.055)/1.055,vec3(2.4)),c/12.92,lessThanEqual(c,vec3(0.04045)));
}
vec3 toSrgb(vec3 c) {
 return mix(1.055*pow(c,vec3(1.0/2.4))-0.055,c*12.92,lessThanEqual(c,vec3(0.0031308)));
}
// TPDF dither of the 8-bit output quantization (#69).
float ditherHash(vec2 p) {
 vec3 p3=fract(vec3(p.xyx)*0.1031);
 p3+=dot(p3,p3.yzx+33.33);
 return fract((p3.x+p3.y)*p3.z);
}
void main() {
 vec3 c=texture(image,uv).rgb;
 if(params.conv==1)c=toLinear(clamp(c,0.0,1.0));
 else if(params.conv==2)c=toSrgb(clamp(c,0.0,1.0));
 if(params.dither!=0) {
  float n=(ditherHash(gl_FragCoord.xy)-ditherHash(gl_FragCoord.xy+vec2(19.19,7.77)))*(1.0/255.0);
  if(params.dither==1)c+=vec3(n);
  else { vec3 s=toSrgb(clamp(c,0.0,1.0))+vec3(n); c=toLinear(clamp(s,0.0,1.0)); }
 }
 result=vec4(c,params.alpha);
}
)glsl";
}  // namespace

uint32_t mask() {
    const char* e = env::VK_PRESENT_TRIM();
    if (e && *e) {
        static const uint32_t v = [&] {
            const uint32_t all = kShader | kClear | kHidden;
            const uint32_t m = uint32_t(std::max(0, std::atoi(e))) & all;
            if (m == 0) LOG("[present trim] off (NSMBU_VK_PRESENT_TRIM=0)");
            return m;
        }();
        return v;
    }
    if (intel_classic_active()) {
        static const bool once = (LOG("[present trim] off (Intel Windows render passes; "
                                       "NSMBU_VK_PRESENT_TRIM=13 turns it on)"),
                                   true);
        (void)once;
        return 0;
    }
    return default_mask(false);
}
const char* plain_fragment_source() { return kPlain; }
}  // namespace gfxvk::present_trim
