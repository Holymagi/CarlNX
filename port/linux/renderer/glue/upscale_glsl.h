// CarlNX v0.9.1: the shaders of the Debug Menu's upscaler (rwmbr_gl.cpp's PortRendererSceneEnd), for GL ES 3.1. Each
// is a draw over the whole target, from u_image into the pixel at gl_FragCoord. u_image is clamped at its edges
#pragma once

#define UPSCALE_VERTEX_GLSL \
    "#version 310 es\n" \
    "layout(location = 0) in vec2 a_position;\n" \
    "void main()\n" \
    "{\n" \
    "    gl_Position = vec4(a_position, 0.0, 1.0);\n" \
    "}\n"

// u_texel, u_target: the size of a pixel of u_image and of the target, where the whole picture is 1 x 1
#define UPSCALE_HEADER_GLSL \
    "#version 310 es\n" \
    "precision highp float;\n" \
    "precision highp int;\n" \
    "uniform highp sampler2D u_image;\n" \
    "uniform vec2 u_texel;\n" \
    "uniform vec2 u_target;\n" \
    "layout(location = 0) out vec4 o_colour;\n"

// AMD FidelityFX CAS 1.20190610 (ffx_cas.h of GPUOpen-Effects/FidelityFX-CAS at 9fabcc9a), its filter without scaling
// in the default settings: five taps, green's weight for all three channels. The game's picture isn't linear, so the
// taps are squared and the result's root taken, the header's own way for such a picture. Its approximate reciprocals
// and roots are the GPU's own here, kept from a division by zero. Sharpness 0.5 of 0 to 1
//
// Copyright (c) 2017-2019 Advanced Micro Devices, Inc. All rights reserved.
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
// documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
// rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to
// permit persons to whom the Software is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all copies or substantial portions of
// the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
// WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL THE AUTHORS
// OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
// OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
#define UPSCALE_CAS_GLSL \
    UPSCALE_HEADER_GLSL \
    "void main()\n" \
    "{\n" \
    "    vec2 uv = gl_FragCoord.xy * u_texel;\n" \
    "    vec3 b = textureLodOffset(u_image, uv, 0.0, ivec2(0, -1)).rgb;\n" \
    "    vec3 d = textureLodOffset(u_image, uv, 0.0, ivec2(-1, 0)).rgb;\n" \
    "    vec3 e = textureLod(u_image, uv, 0.0).rgb;\n" \
    "    vec3 f = textureLodOffset(u_image, uv, 0.0, ivec2(1, 0)).rgb;\n" \
    "    vec3 h = textureLodOffset(u_image, uv, 0.0, ivec2(0, 1)).rgb;\n" \
    "    b *= b;\n" \
    "    d *= d;\n" \
    "    e *= e;\n" \
    "    f *= f;\n" \
    "    h *= h;\n" \
    "    float low = min(min(min(d.g, e.g), f.g), min(b.g, h.g));\n" \
    "    float high = max(max(max(d.g, e.g), f.g), max(b.g, h.g));\n" \
    "    float amount = sqrt(clamp(min(low, 1.0 - high) / max(high, 1.0e-5), 0.0, 1.0));\n" \
    "    float w = amount * (-1.0 / mix(8.0, 5.0, 0.5));\n" \
    "    vec3 c = clamp(((b + d + f + h) * w + e) / (1.0 + 4.0 * w), 0.0, 1.0);\n" \
    "    o_colour = vec4(sqrt(c), 1.0);\n" \
    "}\n"

// Snapdragon Game Super Resolution 1 (sgsr1_shader_mobile.frag of SnapdragonGameStudios/snapdragon-gsr at d926f074),
// in its RGBA mode: green stands for the picture's brightness, a pixel off any edge is the bilinear one, and one on an
// edge has a 12-tap Lanczos-like filter's change of green added to all three channels
//
// Copyright (c) 2025, Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//
// Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
// following conditions are met:
//
// 1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
//    disclaimer.
//
// 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the
//    following disclaimer in the documentation and/or other materials provided with the distribution.
//
// 3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote
//    products derived from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
// INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
// DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
// SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
// WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
#define UPSCALE_SGSR_GLSL \
    UPSCALE_HEADER_GLSL \
    "vec2 Weight(float dx, float dy, float c, float scale)\n" \
    "{\n" \
    "    float x = (dx * dx + dy * dy) * 0.55 + clamp(abs(c) * scale, 0.0, 1.0);\n" \
    "    float a = x - 4.0;\n" \
    "    float b = x * a - a;\n" \
    "    float w = b * a * a;\n" \
    "    return vec2(w, w * c);\n" \
    "}\n" \
    "void main()\n" \
    "{\n" \
    "    vec2 uv = gl_FragCoord.xy * u_target;\n" \
    "    vec3 c = textureLod(u_image, uv, 0.0).rgb;\n" \
    "    vec2 position = uv / u_texel + vec2(-0.5, 0.5);\n" \
    "    vec2 whole = floor(position);\n" \
    "    vec2 p = position - whole;\n" \
    "    vec2 at = whole * u_texel;\n" \
    "    vec4 left = textureGather(u_image, at, 1);\n" \
    "    if (abs(left.z - left.y) + abs(c.g - left.y) + abs(c.g - left.z) > 8.0 / 255.0) {\n" \
    "        at.x += u_texel.x;\n" \
    "        vec4 right = textureGather(u_image, at + vec2(u_texel.x, 0.0), 1);\n" \
    "        vec4 upDown;\n" \
    "        upDown.xy = textureGather(u_image, at + vec2(0.0, -u_texel.y), 1).wz;\n" \
    "        upDown.zw = textureGather(u_image, at + vec2(0.0, u_texel.y), 1).yx;\n" \
    "        float mean = (left.y + left.z + right.x + right.w) * 0.25;\n" \
    "        left -= mean;\n" \
    "        right -= mean;\n" \
    "        upDown -= mean;\n" \
    "        float s = 2.181818 / max(dot(abs(left) + abs(right) + abs(upDown), vec4(1.0)), 1.0e-5);\n" \
    "        vec2 sum = Weight(p.x, p.y + 1.0, upDown.x, s);\n" \
    "        sum += Weight(p.x - 1.0, p.y + 1.0, upDown.y, s);\n" \
    "        sum += Weight(p.x - 1.0, p.y - 2.0, upDown.z, s);\n" \
    "        sum += Weight(p.x, p.y - 2.0, upDown.w, s);\n" \
    "        sum += Weight(p.x + 1.0, p.y - 1.0, left.x, s);\n" \
    "        sum += Weight(p.x, p.y - 1.0, left.y, s);\n" \
    "        sum += Weight(p.x, p.y, left.z, s);\n" \
    "        sum += Weight(p.x + 1.0, p.y, left.w, s);\n" \
    "        sum += Weight(p.x - 1.0, p.y - 1.0, right.x, s);\n" \
    "        sum += Weight(p.x - 2.0, p.y - 1.0, right.y, s);\n" \
    "        sum += Weight(p.x - 2.0, p.y, right.z, s);\n" \
    "        sum += Weight(p.x - 1.0, p.y, right.w, s);\n" \
    "        float high = max(max(left.y, left.z), max(right.x, right.w));\n" \
    "        float low = min(min(left.y, left.z), min(right.x, right.w));\n" \
    "        float change = clamp(2.0 * sum.y / sum.x, low, high) - (c.g - mean);\n" \
    "        c = clamp(c + clamp(change, -23.0 / 255.0, 23.0 / 255.0), 0.0, 1.0);\n" \
    "    }\n" \
    "    o_colour = vec4(c, 1.0);\n" \
    "}\n"

// AMD FidelityFX Super Resolution 1.0 (ffx_fsr1.h of GPUOpen-Effects/FidelityFX-FSR at a21ffb8f), its 32-bit paths:
// EASU makes the picture larger along its edges, then RCAS sharpens that at the target's size (0.25 stops below the
// most, without the noise test). The approximate reciprocals and roots are the GPU's own, kept from a division by zero
//
// Copyright (c) 2021 Advanced Micro Devices, Inc. All rights reserved.
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
// documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
// rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to
// permit persons to whom the Software is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all copies or substantial portions of
// the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
// WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL THE AUTHORS
// OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
// OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
#define UPSCALE_EASU_GLSL \
    UPSCALE_HEADER_GLSL \
    "void Tap(inout vec3 colour, inout float weight, vec2 off, vec2 dir, vec2 len, float lob, float clp, vec3 c)\n" \
    "{\n" \
    "    vec2 v = vec2(dot(off, dir), dot(off, vec2(-dir.y, dir.x))) * len;\n" \
    "    float d2 = min(dot(v, v), clp);\n" \
    "    float b = 2.0 / 5.0 * d2 - 1.0;\n" \
    "    float a = lob * d2 - 1.0;\n" \
    "    b = 25.0 / 16.0 * b * b - (25.0 / 16.0 - 1.0);\n" \
    "    float w = b * a * a;\n" \
    "    colour += c * w;\n" \
    "    weight += w;\n" \
    "}\n" \
    "void Set(inout vec2 dir, inout float len, float w, float a, float b, float c, float d, float e)\n" \
    "{\n" \
    "    float x = d - b;\n" \
    "    dir.x += x * w;\n" \
    "    float lenX = clamp(abs(x) / max(max(abs(d - c), abs(c - b)), 1.0e-5), 0.0, 1.0);\n" \
    "    float y = e - a;\n" \
    "    dir.y += y * w;\n" \
    "    float lenY = clamp(abs(y) / max(max(abs(e - c), abs(c - a)), 1.0e-5), 0.0, 1.0);\n" \
    "    len += (lenX * lenX + lenY * lenY) * w;\n" \
    "}\n" \
    "void main()\n" \
    "{\n" \
    "    vec2 pp = gl_FragCoord.xy * u_target / u_texel - 0.5;\n" \
    "    vec2 fp = floor(pp);\n" \
    "    pp -= fp;\n" \
    /* the twelve texels round the pixel, f the one up and left of it: b c, e f g h, i j k l, n o */ \
    "    vec2 p0 = (fp + vec2(1.0, -1.0)) * u_texel;\n" \
    "    vec2 p1 = (fp + vec2(0.0, 1.0)) * u_texel;\n" \
    "    vec2 p2 = (fp + vec2(2.0, 1.0)) * u_texel;\n" \
    "    vec2 p3 = (fp + vec2(1.0, 3.0)) * u_texel;\n" \
    "    vec4 bczzR = textureGather(u_image, p0, 0);\n" \
    "    vec4 bczzG = textureGather(u_image, p0, 1);\n" \
    "    vec4 bczzB = textureGather(u_image, p0, 2);\n" \
    "    vec4 ijfeR = textureGather(u_image, p1, 0);\n" \
    "    vec4 ijfeG = textureGather(u_image, p1, 1);\n" \
    "    vec4 ijfeB = textureGather(u_image, p1, 2);\n" \
    "    vec4 klhgR = textureGather(u_image, p2, 0);\n" \
    "    vec4 klhgG = textureGather(u_image, p2, 1);\n" \
    "    vec4 klhgB = textureGather(u_image, p2, 2);\n" \
    "    vec4 zzonR = textureGather(u_image, p3, 0);\n" \
    "    vec4 zzonG = textureGather(u_image, p3, 1);\n" \
    "    vec4 zzonB = textureGather(u_image, p3, 2);\n" \
    "    vec4 bczzL = bczzB * 0.5 + bczzR * 0.5 + bczzG;\n" \
    "    vec4 ijfeL = ijfeB * 0.5 + ijfeR * 0.5 + ijfeG;\n" \
    "    vec4 klhgL = klhgB * 0.5 + klhgR * 0.5 + klhgG;\n" \
    "    vec4 zzonL = zzonB * 0.5 + zzonR * 0.5 + zzonG;\n" \
    "    float bL = bczzL.x, cL = bczzL.y, iL = ijfeL.x, jL = ijfeL.y, fL = ijfeL.z, eL = ijfeL.w;\n" \
    "    float kL = klhgL.x, lL = klhgL.y, hL = klhgL.z, gL = klhgL.w, oL = zzonL.z, nL = zzonL.w;\n" \
    "    vec2 dir = vec2(0.0);\n" \
    "    float len = 0.0;\n" \
    "    Set(dir, len, (1.0 - pp.x) * (1.0 - pp.y), bL, eL, fL, gL, jL);\n" \
    "    Set(dir, len, pp.x * (1.0 - pp.y), cL, fL, gL, hL, kL);\n" \
    "    Set(dir, len, (1.0 - pp.x) * pp.y, fL, iL, jL, kL, nL);\n" \
    "    Set(dir, len, pp.x * pp.y, gL, jL, kL, lL, oL);\n" \
    "    float dirR = dot(dir, dir);\n" \
    "    dir = dirR < 1.0 / 32768.0 ? vec2(1.0, dir.y) : dir * inversesqrt(dirR);\n" \
    "    len = len * 0.5;\n" \
    "    len *= len;\n" \
    "    float stretch = dot(dir, dir) / max(abs(dir.x), abs(dir.y));\n" \
    "    vec2 len2 = vec2(1.0 + (stretch - 1.0) * len, 1.0 - 0.5 * len);\n" \
    "    float lob = 0.5 + ((1.0 / 4.0 - 0.04) - 0.5) * len;\n" \
    "    float clp = 1.0 / lob;\n" \
    "    vec3 b = vec3(bczzR.x, bczzG.x, bczzB.x), c = vec3(bczzR.y, bczzG.y, bczzB.y);\n" \
    "    vec3 i = vec3(ijfeR.x, ijfeG.x, ijfeB.x), j = vec3(ijfeR.y, ijfeG.y, ijfeB.y);\n" \
    "    vec3 f = vec3(ijfeR.z, ijfeG.z, ijfeB.z), e = vec3(ijfeR.w, ijfeG.w, ijfeB.w);\n" \
    "    vec3 k = vec3(klhgR.x, klhgG.x, klhgB.x), l = vec3(klhgR.y, klhgG.y, klhgB.y);\n" \
    "    vec3 h = vec3(klhgR.z, klhgG.z, klhgB.z), g = vec3(klhgR.w, klhgG.w, klhgB.w);\n" \
    "    vec3 o = vec3(zzonR.z, zzonG.z, zzonB.z), n = vec3(zzonR.w, zzonG.w, zzonB.w);\n" \
    "    vec3 colour = vec3(0.0);\n" \
    "    float weight = 0.0;\n" \
    "    Tap(colour, weight, vec2(0.0, -1.0) - pp, dir, len2, lob, clp, b);\n" \
    "    Tap(colour, weight, vec2(1.0, -1.0) - pp, dir, len2, lob, clp, c);\n" \
    "    Tap(colour, weight, vec2(-1.0, 1.0) - pp, dir, len2, lob, clp, i);\n" \
    "    Tap(colour, weight, vec2(0.0, 1.0) - pp, dir, len2, lob, clp, j);\n" \
    "    Tap(colour, weight, -pp, dir, len2, lob, clp, f);\n" \
    "    Tap(colour, weight, vec2(-1.0, 0.0) - pp, dir, len2, lob, clp, e);\n" \
    "    Tap(colour, weight, vec2(1.0, 1.0) - pp, dir, len2, lob, clp, k);\n" \
    "    Tap(colour, weight, vec2(2.0, 1.0) - pp, dir, len2, lob, clp, l);\n" \
    "    Tap(colour, weight, vec2(2.0, 0.0) - pp, dir, len2, lob, clp, h);\n" \
    "    Tap(colour, weight, vec2(1.0, 0.0) - pp, dir, len2, lob, clp, g);\n" \
    "    Tap(colour, weight, vec2(1.0, 2.0) - pp, dir, len2, lob, clp, o);\n" \
    "    Tap(colour, weight, vec2(0.0, 2.0) - pp, dir, len2, lob, clp, n);\n" \
    "    vec3 low = min(min(f, g), min(j, k));\n" \
    "    vec3 high = max(max(f, g), max(j, k));\n" \
    "    o_colour = vec4(clamp(colour / weight, low, high), 1.0);\n" \
    "}\n"

#define UPSCALE_RCAS_GLSL \
    UPSCALE_HEADER_GLSL \
    "void main()\n" \
    "{\n" \
    "    vec2 uv = gl_FragCoord.xy * u_texel;\n" \
    "    vec3 b = textureLodOffset(u_image, uv, 0.0, ivec2(0, -1)).rgb;\n" \
    "    vec3 d = textureLodOffset(u_image, uv, 0.0, ivec2(-1, 0)).rgb;\n" \
    "    vec3 e = textureLod(u_image, uv, 0.0).rgb;\n" \
    "    vec3 f = textureLodOffset(u_image, uv, 0.0, ivec2(1, 0)).rgb;\n" \
    "    vec3 h = textureLodOffset(u_image, uv, 0.0, ivec2(0, 1)).rgb;\n" \
    "    vec3 low = min(min(b, d), min(f, h));\n" \
    "    vec3 high = max(max(b, d), max(f, h));\n" \
    "    vec3 hitLow = min(low, e) / max(4.0 * high, 1.0e-5);\n" \
    "    vec3 hitHigh = (1.0 - max(high, e)) / min(4.0 * low - 4.0, -1.0e-5);\n" \
    "    vec3 lobes = max(-hitLow, hitHigh);\n" \
    "    float lobe = max(-(0.25 - 1.0 / 16.0), min(max(max(lobes.r, lobes.g), lobes.b), 0.0)) * exp2(-0.25);\n" \
    "    o_colour = vec4(clamp((lobe * (b + d + f + h) + e) / (4.0 * lobe + 1.0), 0.0, 1.0), 1.0);\n" \
    "}\n"
