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

// u_texel: the size of u_image's texel in its coordinates
#define UPSCALE_HEADER_GLSL \
    "#version 310 es\n" \
    "precision highp float;\n" \
    "precision highp int;\n" \
    "uniform highp sampler2D u_image;\n" \
    "uniform vec2 u_texel;\n" \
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
