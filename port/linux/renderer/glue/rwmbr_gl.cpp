// The GL ES 2 backend's part of the renderer's glue (rwmbr_os.cpp has what both backends share): the GL context, the
// back buffer, the gamma ramp's pass and the swap.
//
// The back buffer: the game renders at its video mode's size (PC's D3D9 back buffer), into a framebuffer of that size
// which is what RWMBR's "back buffer" target binds (ES2RenderTarget::ResolveBackBuffer takes the framebuffer bound when
// the render queue first selects it). The swap scales it to the window (a full-screen window covers the desktop, with
// no mode change: docs/linux-port.md#video-modes), keeping its aspect with black bars, through glBlitFramebuffer
// (GL ES 3.0, which Mesa and the desktop drivers give an ES 2.0 request). Without it the game draws to the window's
// own framebuffer at the mode's size, bottom left.
//
// PC's Antialiasing (docs/linux-port.md#antialiasing): with GL ES 3.0 the back buffer's renderbuffers are multisampled
// at the count chosen (glRenderbufferStorageMultisample), on the same framebuffer name. Whatever reads the back buffer
// (the camera's copies for the post effects, a read of its pixels, the swap and its screenshots) reads it resolved
// into a single-sampled framebuffer first, as D3D9's StretchRect and GetRenderTargetData read a multisampled surface.
#include <GLES2/gl2.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../platform/platform.h"
#include "../OSWrapper/OS_BASE/OS/OSSystem.h"
#include "fxaa_glsl.h"
#include "renderer_glue.h"
#ifdef __SWITCH__
#include "upscale_glsl.h"
#endif

// EGL's, which RQES2State asks for an extension's function: SDL's context gives it
#if defined(_WIN32)
// the clang-built Windows exe's (#4688): EGL's calling convention there (EGLAPIENTRY), as RQES2State.cpp calls it
extern "C" void *__stdcall eglGetProcAddress(const char *name) { return PortWindowGLGetProcAddress(name); }
#else
extern "C" void *eglGetProcAddress(const char *name) { return PortWindowGLGetProcAddress(name); }
#endif

#ifdef __SWITCH__
extern unsigned portBackSamples;  // osw_linux.cpp's: the count the back buffer really has
#endif

namespace {

int backWidth = 640, backHeight = 480;
GLuint backFramebuffer, backColour, backDepth;
// GL's calling convention: stdcall on Windows (the clang-built Windows exe, #4688)
typedef void(GL_APIENTRY *BlitFramebufferFunc)(GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum);
BlitFramebufferFunc blitFramebuffer;
bool checkedBlit;
// GL ES 3.0's, for the multisampled back buffer: its storage, and the counts a format has
typedef void(GL_APIENTRY *RenderbufferStorageMultisampleFunc)(GLenum, GLsizei, GLenum, GLsizei, GLsizei);
typedef void(GL_APIENTRY *GetInternalformativFunc)(GLenum, GLenum, GLenum, GLsizei, GLint *);
RenderbufferStorageMultisampleFunc renderbufferStorageMultisample;
int backSamples = 1;
GLuint resolveFramebuffer, resolveColour;  // the multisampled back buffer resolved, for what reads it

#ifndef GL_READ_FRAMEBUFFER
#define GL_READ_FRAMEBUFFER 0x8CA8
#define GL_DRAW_FRAMEBUFFER 0x8CA9
#endif
#ifndef GL_DEPTH24_STENCIL8_OES
#define GL_DEPTH24_STENCIL8_OES 0x88F0
#endif
#ifndef GL_RGBA8_OES
#define GL_RGBA8_OES 0x8058
#endif
#ifndef GL_MAX_SAMPLES
#define GL_MAX_SAMPLES 0x8D57
#endif
#ifndef GL_SAMPLES
#define GL_SAMPLES 0x80A9
#endif
#ifndef GL_RENDERBUFFER_SAMPLES
#define GL_RENDERBUFFER_SAMPLES 0x8CAB
#endif
#ifndef GL_NUM_SAMPLE_COUNTS
#define GL_NUM_SAMPLE_COUNTS 0x9380
#endif
#ifndef GL_DRAW_FRAMEBUFFER_BINDING
#define GL_DRAW_FRAMEBUFFER_BINDING 0x8CA6
#define GL_READ_FRAMEBUFFER_BINDING 0x8CAA
#endif

// the sample counts a renderbuffer format has (GL ES 3.0's glGetInternalformativ), as a mask of the counts; GL ES 3.0
// gives every count up to GL_MAX_SAMPLES for its colour and depth formats, which is taken without the query
unsigned FormatSampleCounts(GetInternalformativFunc getInternalformativ, GLenum format, GLint maxSamples)
{
    unsigned counts = 1;
    GLint num = 0, list[16];
    if (getInternalformativ) {
        getInternalformativ(GL_RENDERBUFFER, format, GL_NUM_SAMPLE_COUNTS, 1, &num);
        if (num > 16)
            num = 16;
        if (num > 0)
            getInternalformativ(GL_RENDERBUFFER, format, GL_SAMPLES, num, list);
        while (glGetError() != GL_NO_ERROR)
            ;
    }
    for (GLint i = 0; i < num; i++)
        if (list[i] > 1 && list[i] <= 64 && (list[i] & (list[i] - 1)) == 0)
            counts |= (unsigned)list[i];
    if (num <= 0)
        for (GLint n = 2; n <= maxSamples && n <= 64; n <<= 1)
            counts |= (unsigned)n;
    return counts;
}

// on the GL thread, once the back buffer's framebuffer is made: the counts its storage can have, for the menu
void FindSampleCounts()
{
    renderbufferStorageMultisample =
        (RenderbufferStorageMultisampleFunc)PortWindowGLGetProcAddress("glRenderbufferStorageMultisample");
    GetInternalformativFunc getInternalformativ =
        (GetInternalformativFunc)PortWindowGLGetProcAddress("glGetInternalformativ");
    GLint maxSamples = 0;
    if (renderbufferStorageMultisample) {
        glGetIntegerv(GL_MAX_SAMPLES, &maxSamples);
        while (glGetError() != GL_NO_ERROR)
            ;
    }
    unsigned counts = 1;
    if (maxSamples > 1)
        counts = FormatSampleCounts(getInternalformativ, GL_RGBA8_OES, maxSamples) &
                 FormatSampleCounts(getInternalformativ, GL_DEPTH24_STENCIL8_OES, maxSamples);
    if (counts == 1)
        renderbufferStorageMultisample = NULL;
    PortRendererSetSampleCounts(counts);
}

// the storage of the back buffer's renderbuffers at its size, samples of them (1: not multisampled)
void BackBufferStorage(int samples)
{
    glBindRenderbuffer(GL_RENDERBUFFER, backColour);
    if (samples > 1)
        renderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_RGBA8_OES, backWidth, backHeight);
    else
        glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8_OES, backWidth, backHeight);
    glBindRenderbuffer(GL_RENDERBUFFER, backDepth);
    if (samples > 1)
        renderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH24_STENCIL8_OES, backWidth, backHeight);
    else
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8_OES, backWidth, backHeight);
    backSamples = samples;
}

// a multisampled back buffer's resolve: a single-sampled colour of its size, false if it can't be made
bool MakeResolveFramebuffer()
{
    if (!resolveFramebuffer) {
        glGenFramebuffers(1, &resolveFramebuffer);
        glGenRenderbuffers(1, &resolveColour);
    }
    glBindRenderbuffer(GL_RENDERBUFFER, resolveColour);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8_OES, backWidth, backHeight);
    glBindFramebuffer(GL_FRAMEBUFFER, resolveFramebuffer);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, resolveColour);
    return glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}

#ifdef __SWITCH__
// CarlNX v1.0.2: the samples the driver says a renderbuffer has (GL ES 3.0's query), 1 for one that isn't multisampled
unsigned RenderbufferSamples(GLuint renderbuffer)
{
    GLint samples = 0;
    glBindRenderbuffer(GL_RENDERBUFFER, renderbuffer);
    glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_SAMPLES, &samples);
    return samples > 1 ? (unsigned)samples : 1;
}

// the back buffer as the driver made it, beside the antialiasing chosen. Only after its storage is made: at the start,
// and when the video mode or the antialiasing changes
void LogBackBuffer()
{
    const unsigned chosen = PortRendererSamples(), counts = PortRendererSampleCounts();
    unsigned colour = 1, depth = 1;
    if (backFramebuffer && renderbufferStorageMultisample) {
        while (glGetError() != GL_NO_ERROR) {
        }
        colour = RenderbufferSamples(backColour);
        depth = RenderbufferSamples(backDepth);
        if (glGetError() != GL_NO_ERROR) {
            PortSwitchLogWarn("[Render] the driver doesn't tell the back buffer's samples: %d asked", backSamples);
            colour = depth = (unsigned)backSamples;
        }
    }
    __atomic_store_n(&portBackSamples, colour, __ATOMIC_RELAXED);

    char available[32] = "1";
    size_t length = 1;
    for (unsigned n = 2; n <= 64; n <<= 1)
        if ((counts & n) && length < sizeof(available)) {
            const int added = snprintf(available + length, sizeof(available) - length, ",%u", n);
            length += added > 0 ? (size_t)added : 0;
        }
    PortSwitchLogLevelV(colour < chosen || !backFramebuffer ? SWITCH_LOG_WARN : SWITCH_LOG_INFO,
                        "[Render] back buffer %dx%d: MSAA chosen=%u driver=%u (depth %u), available=%s%s", backWidth,
                        backHeight, chosen, colour, depth, available,
                        backFramebuffer ? "" : "; incomplete, drawing to the window");
}
#endif

// on the GL thread: the back buffer's storage at the wanted size, on the same framebuffer name (the render queue
// keeps it)
void SizeBackBuffer()
{
    backWidth = OS_ScreenGetWidth();
    backHeight = OS_ScreenGetHeight();
    // the count chosen (PC's Antialiasing), where the context has multisampled renderbuffers
    int samples = renderbufferStorageMultisample ? (int)PortRendererSamples() : 1;
    if (samples > 1 && !MakeResolveFramebuffer()) {
        fprintf(stderr, "renderer: the back buffer's resolve %dx%d is incomplete: no antialiasing\n", backWidth,
                backHeight);
        samples = 1;
    }
    BackBufferStorage(samples);
    glBindFramebuffer(GL_FRAMEBUFFER, backFramebuffer);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, backColour);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, backDepth);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, backDepth);
    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE && samples > 1) {
        fprintf(stderr, "renderer: the back buffer with %d samples is incomplete (0x%x): no antialiasing\n", samples,
                status);
        BackBufferStorage(1);
        status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    }
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        fprintf(stderr, "renderer: back buffer %dx%d incomplete (0x%x), drawing to the window\n", backWidth,
                backHeight, status);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glDeleteFramebuffers(1, &backFramebuffer);
        backFramebuffer = 0;
    }
    if (getenv("GTASA_PORT_TRACE"))
        fprintf(stderr, "renderer: back buffer %dx%d, %d sample%s\n", backWidth, backHeight, backSamples,
                backSamples > 1 ? "s" : "");
#ifdef __SWITCH__
    LogBackBuffer();
#endif
}

// on the GL thread: the framebuffer that has the back buffer's pixels to read, the back buffer itself or, when it's
// multisampled, its resolve, resolved now (the blit is outside the scissor; the draw framebuffer's binding is kept)
GLuint ReadableBackBuffer()
{
    if (backSamples <= 1 || !backFramebuffer)
        return backFramebuffer;
    GLint draw = 0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw);
    GLboolean scissor = glIsEnabled(GL_SCISSOR_TEST);
    if (scissor)
        glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, backFramebuffer);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, resolveFramebuffer);
    blitFramebuffer(0, 0, backWidth, backHeight, 0, 0, backWidth, backHeight, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, draw);
    if (scissor)
        glEnable(GL_SCISSOR_TEST);
    return resolveFramebuffer;
}

// the framebuffer bound for reading, width x height, if this frame's wanted (PortRendererScreenshotName)
void Screenshot(int frame, int width, int height, const char *what)
{
    char name[1024];
    if (!PortRendererScreenshotName(frame, name, sizeof(name)))
        return;
    unsigned char *pixels = (unsigned char *)malloc((size_t)width * height * 4);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    PortRendererWriteScreenshot(name, frame, what, width, height, pixels);
    free(pixels);
}

}  // namespace

#ifdef __SWITCH__
extern "C" void GL_APIENTRY glBlitFramebuffer(GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum);
// switch_saltynx.c: the NX-FPS block's per-frame update (Status Monitor / Ultrahand), a no-op without SaltyNX
extern "C" void PortSwitchSaltyNXFrame(int renderW, int renderH, int windowW, int windowH);
#endif

void PortRendererBindBackBuffer()
{
    if (!checkedBlit) {
        checkedBlit = true;
        const char *version = (const char *)glGetString(GL_VERSION);
        if (version && strncmp(version, "OpenGL ES 2", 11) != 0)
            blitFramebuffer = (BlitFramebufferFunc)PortWindowGLGetProcAddress("glBlitFramebuffer");
#ifdef __SWITCH__
        if (!blitFramebuffer)
            blitFramebuffer = glBlitFramebuffer;
#endif
        if (getenv("GTASA_PORT_TRACE"))
            fprintf(stderr, "renderer: %s, %s, %s\n", version ? version : "?", glGetString(GL_RENDERER),
                    blitFramebuffer ? "back buffer scaled to the window" : "no glBlitFramebuffer: unscaled");
        if (blitFramebuffer) {
            glGenFramebuffers(1, &backFramebuffer);
            glGenRenderbuffers(1, &backColour);
            glGenRenderbuffers(1, &backDepth);
            FindSampleCounts();
            SizeBackBuffer();
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, backFramebuffer);
}

#ifdef __SWITCH__
// CarlNX v0.9.1: while the scene is drawn for SGSR or FSR (PortRendererSceneBegin to PortRendererSceneEnd), the part of
// the back buffer it's drawn into, from the bottom left; 0: all of it
static int sceneWidth, sceneHeight;

void PortRendererSceneRect(int *x, int *y, int *width, int *height)
{
    if (!sceneWidth)
        return;
    const int right = (*x + *width) * sceneWidth / backWidth, top = (*y + *height) * sceneHeight / backHeight;
    *x = *x * sceneWidth / backWidth;
    *y = *y * sceneHeight / backHeight;
    *width = right - *x;
    *height = top - *y;
}
#endif

bool PortRendererCanBlit() { return blitFramebuffer != NULL; }

void PortRendererBlitFromBackBuffer(int srcX0, int srcY0, int srcX1, int srcY1, int dstX0, int dstY0, int dstX1,
                                    int dstY1)
{
#ifdef __SWITCH__
    // a smaller scene fills the same copy, unfiltered: the post effects' full-screen draws read one texel of the copy
    // for each pixel, and so get back the very pixel they draw over
    int width = srcX1 - srcX0, height = srcY1 - srcY0;
    PortRendererSceneRect(&srcX0, &srcY0, &width, &height);
    srcX1 = srcX0 + width;
    srcY1 = srcY0 + height;
#endif
    GLboolean scissor = glIsEnabled(GL_SCISSOR_TEST);
    if (scissor)
        glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, ReadableBackBuffer());
    blitFramebuffer(srcX0, srcY0, srcX1, srcY1, dstX0, dstY0, dstX1, dstY1, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    if (scissor)
        glEnable(GL_SCISSOR_TEST);
}

void PortRendererReadPixels(int x, int y, int width, int height, void *pixels)
{
    GLint framebuffer = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebuffer);
#ifdef __SWITCH__
    // the game's photo, taken before the upscaler has made a smaller scene as large as the back buffer: read from a
    // copy that is, made for this once
    if (sceneWidth && framebuffer == (GLint)backFramebuffer) {
        GLuint whole, colour;
        const GLuint source = ReadableBackBuffer();
        const GLboolean scissor = glIsEnabled(GL_SCISSOR_TEST);
        glDisable(GL_SCISSOR_TEST);
        glGenFramebuffers(1, &whole);
        glGenRenderbuffers(1, &colour);
        glBindRenderbuffer(GL_RENDERBUFFER, colour);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8_OES, backWidth, backHeight);
        glBindFramebuffer(GL_FRAMEBUFFER, whole);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, colour);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, source);
        blitFramebuffer(0, 0, sceneWidth, sceneHeight, 0, 0, backWidth, backHeight, GL_COLOR_BUFFER_BIT, GL_LINEAR);
        glBindFramebuffer(GL_FRAMEBUFFER, whole);
        glReadPixels(x, y, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        glBindFramebuffer(GL_FRAMEBUFFER, backFramebuffer);
        glDeleteFramebuffers(1, &whole);
        glDeleteRenderbuffers(1, &colour);
        if (scissor)
            glEnable(GL_SCISSOR_TEST);
        return;
    }
#endif
    bool resolve = backSamples > 1 && backFramebuffer && (GLuint)framebuffer == backFramebuffer;
    if (resolve)
        glBindFramebuffer(GL_READ_FRAMEBUFFER, ReadableBackBuffer());
    glReadPixels(x, y, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    if (resolve)
        glBindFramebuffer(GL_READ_FRAMEBUFFER, backFramebuffer);
}

#ifdef __SWITCH__
// CarlNX v0.9.1: the GPU's own time for each frame, while the benchmark or the FPS bar's DETAILS want it (osw_linux's
// portGpuTimerWanted): GL_EXT_disjoint_timer_query's elapsed time from after one swap to just before the next. The
// GPU's waits for more commands count in it, so it's the most the frame can have cost the GPU. A result is read frames
// later, once it's there: nothing waits for one
extern unsigned long long portGpuNs;
extern unsigned portGpuFrames;
extern bool portGpuTimerWanted;

namespace {

#define GPU_TIMER_QUERY 0x88BF         // GL_TIME_ELAPSED_EXT
#define GPU_TIMER_RESULT 0x8866        // GL_QUERY_RESULT_EXT
#define GPU_TIMER_RESULT_READY 0x8867  // GL_QUERY_RESULT_AVAILABLE_EXT

const int kGpuTimers = 8;  // frames the GPU may be behind
GLuint gpuTimers[kGpuTimers];
int gpuTimerNext, gpuTimersRunning;
bool gpuTimerOpen;
int gpuTimerState;  // 0 not looked for yet, 1 there, -1 not

void (*gpuGenQueries)(GLsizei, GLuint *);
void (*gpuBeginQuery)(GLenum, GLuint);
void (*gpuEndQuery)(GLenum);
void (*gpuGetQuery)(GLuint, GLenum, GLuint *);

void FindGpuTimer()
{
    gpuTimerState = -1;
    const char *extensions = (const char *)glGetString(GL_EXTENSIONS);
    if (extensions && strstr(extensions, "GL_EXT_disjoint_timer_query")) {
        gpuGenQueries = (void (*)(GLsizei, GLuint *))PortWindowGLGetProcAddress("glGenQueriesEXT");
        gpuBeginQuery = (void (*)(GLenum, GLuint))PortWindowGLGetProcAddress("glBeginQueryEXT");
        gpuEndQuery = (void (*)(GLenum))PortWindowGLGetProcAddress("glEndQueryEXT");
        gpuGetQuery = (void (*)(GLuint, GLenum, GLuint *))PortWindowGLGetProcAddress("glGetQueryObjectuivEXT");
        if (gpuGenQueries && gpuBeginQuery && gpuEndQuery && gpuGetQuery) {
            while (glGetError() != GL_NO_ERROR) {
            }
            gpuGenQueries(kGpuTimers, gpuTimers);
            if (glGetError() == GL_NO_ERROR)
                gpuTimerState = 1;
        }
    }
    PortSwitchLogInfo("[Render] the GPU's timer: %s", gpuTimerState > 0 ? "there" : "not there");
}

void GpuTimerEnd()
{
    if (!gpuTimerOpen)
        return;
    gpuEndQuery(GPU_TIMER_QUERY);
    gpuTimerOpen = false;
    gpuTimerNext = (gpuTimerNext + 1) % kGpuTimers;
    gpuTimersRunning++;
}

void GpuTimerBegin()
{
    const bool wanted = __atomic_load_n(&portGpuTimerWanted, __ATOMIC_RELAXED);
    if (!wanted && gpuTimersRunning == 0)
        return;
    if (gpuTimerState == 0)
        FindGpuTimer();
    if (gpuTimerState < 0)
        return;
    while (gpuTimersRunning > 0) {
        const GLuint oldest = gpuTimers[(gpuTimerNext + kGpuTimers - gpuTimersRunning) % kGpuTimers];
        GLuint ready = 0, ns = 0;
        gpuGetQuery(oldest, GPU_TIMER_RESULT_READY, &ready);
        if (!ready)
            break;
        gpuGetQuery(oldest, GPU_TIMER_RESULT, &ns);
        __atomic_fetch_add(&portGpuNs, (unsigned long long)ns, __ATOMIC_RELAXED);
        __atomic_fetch_add(&portGpuFrames, 1u, __ATOMIC_RELAXED);
        gpuTimersRunning--;
    }
    if (!wanted || gpuTimersRunning == kGpuTimers)
        return;
    static bool checked;
    gpuBeginQuery(GPU_TIMER_QUERY, gpuTimers[gpuTimerNext]);
    if (!checked) {
        checked = true;
        if (glGetError() != GL_NO_ERROR) {
            gpuTimerState = -1;
            PortSwitchLogWarn("[Render] the GPU's timer doesn't start: not used");
            return;
        }
    }
    gpuTimerOpen = true;
}

}  // namespace
#endif

// defined in rq/RenderQueue.cpp: $GTASA_PORT_RATE's time in the swap
extern unsigned long long rqRateSwap;
unsigned long long RQ_Nanoseconds();

namespace {

void Swap()
{
#ifdef __SWITCH__
    GpuTimerEnd();
#endif
    unsigned long long start = RQ_Nanoseconds();
    PortWindowSwap(PortRendererSwapVsync());
    rqRateSwap += RQ_Nanoseconds() - start;
#ifdef __SWITCH__
    GpuTimerBegin();
#endif
}

}  // namespace

// ---- PC's gamma ramp (rwmbr_os.cpp's table) ----
//
// The back buffer is copied into a texture, and drawn to the window through the ramp's table. The GL state the render
// queue keeps is put back as it was after the draw.

namespace {

GLuint rampProgram, rampBuffer, rampTable, rampScene, rampFramebuffer;
GLuint fxaaProgram;  // the ramp's with the port's FXAA first (fxaa_glsl.h), made when FXAA is first on
GLint fxaaTexel;     // its uniform: a texel's size in the scene's coordinates
int rampSceneWidth, rampSceneHeight;
unsigned rampTableVersion = ~0u;  // the ramp's version (PortRendererGetGammaRamp's) in the table
bool rampOn, fxaaOn, fxaaFailed;

const char rampVertexShader[] = "attribute vec2 a_position;\n"
                                "varying vec2 v_uv;\n"
                                "void main()\n"
                                "{\n"
                                "    v_uv = a_position * 0.5 + 0.5;\n"
                                "    gl_Position = vec4(a_position, 0.0, 1.0);\n"
                                "}\n";
// the table's entry for each channel's 8-bit value, at its texel's centre
const char rampFragmentShader[] = "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
                                  "precision highp float;\n"
                                  "#else\n"
                                  "precision mediump float;\n"
                                  "#endif\n"
                                  "uniform sampler2D u_scene;\n"
                                  "uniform sampler2D u_table;\n"
                                  "varying vec2 v_uv;\n"
                                  "void main()\n"
                                  "{\n"
                                  "    vec3 c = texture2D(u_scene, v_uv).rgb * (255.0 / 256.0) + 0.5 / 256.0;\n"
                                  "    gl_FragColor = vec4(texture2D(u_table, vec2(c.r, 0.5)).r,\n"
                                  "                        texture2D(u_table, vec2(c.g, 0.5)).g,\n"
                                  "                        texture2D(u_table, vec2(c.b, 0.5)).b, 1.0);\n"
                                  "}\n";
// the same, with the scene through the port's FXAA (bilinear taps of the scene's texture)
const char fxaaFragmentShader[] = "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
                                  "precision highp float;\n"
                                  "#else\n"
                                  "precision mediump float;\n"
                                  "#endif\n"
                                  "uniform sampler2D u_scene;\n"
                                  "uniform sampler2D u_table;\n"
                                  "uniform vec2 u_texel;\n"
                                  "varying vec2 v_uv;\n"
                                  "#define FXAA_TEX(uv) texture2D(u_scene, uv)\n" PORT_FXAA_GLSL
                                  "void main()\n"
                                  "{\n"
                                  "    vec3 c = Fxaa(v_uv, u_texel) * (255.0 / 256.0) + 0.5 / 256.0;\n"
                                  "    gl_FragColor = vec4(texture2D(u_table, vec2(c.r, 0.5)).r,\n"
                                  "                        texture2D(u_table, vec2(c.g, 0.5)).g,\n"
                                  "                        texture2D(u_table, vec2(c.b, 0.5)).b, 1.0);\n"
                                  "}\n";

#ifdef __SWITCH__
extern "C" void PortSwitchLogError(const char *format, ...);
#endif

GLuint CompileRampShader(GLenum type, const char *source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    GLint compiled = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        char log[1024] = "";
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        fprintf(stderr, "renderer: gamma ramp shader: %s\n", log);
#ifdef __SWITCH__
        PortSwitchLogError("[GLES] Gamma ramp shader compile failed: %s", log);
#endif
    }
    return shader;
}

// the ramp's vertex shader with a fragment shader, linked, its samplers set; 0 if it doesn't link
GLuint MakeRampProgram(const char *fragmentSource, const char *what)
{
    GLuint vertex = CompileRampShader(GL_VERTEX_SHADER, rampVertexShader);
    GLuint fragment = CompileRampShader(GL_FRAGMENT_SHADER, fragmentSource);
    GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glBindAttribLocation(program, 0, "a_position");
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    GLint linked = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        fprintf(stderr, "renderer: the %s program doesn't link: no %s\n", what, what);
#ifdef __SWITCH__
        char log[512] = "";
        glGetProgramInfoLog(program, sizeof(log), NULL, log);
        PortSwitchLogError("[GLES] Program '%s' link failed: %s", what ? what : "?", log);
#endif
        glDeleteProgram(program);
        return 0;
    }
    GLint savedProgram;
    glGetIntegerv(GL_CURRENT_PROGRAM, &savedProgram);
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "u_scene"), 0);
    glUniform1i(glGetUniformLocation(program, "u_table"), 1);
    glUseProgram(savedProgram);
    return program;
}

// on the GL thread, the first time a ramp other than the identity is set or FXAA is on: the ramp's program, quad and
// textures
bool MakeRampResources()
{
    if (rampProgram)
        return true;
    rampProgram = MakeRampProgram(rampFragmentShader, "gamma ramp");
    if (!rampProgram)
        return false;

    static const GLfloat quad[] = {-1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f};
    GLint savedBuffer;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &savedBuffer);
    glGenBuffers(1, &rampBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, rampBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, savedBuffer);

    glGenTextures(1, &rampTable);
    glGenTextures(1, &rampScene);
    glGenFramebuffers(1, &rampFramebuffer);
    return true;
}

// the ramp's table into its texture when it has changed, if the ramp isn't the identity or FXAA's pass runs (the
// identity's table then)
void UpdateRampTable()
{
    unsigned char table[256 * 3];
    bool identity;
    unsigned version = PortRendererGetGammaRamp(table, &identity);
    rampOn = !identity;
    fxaaOn = PortRendererFxaa() && !fxaaFailed;
    if (fxaaOn && !fxaaProgram && MakeRampResources()) {
        fxaaProgram = MakeRampProgram(fxaaFragmentShader, "FXAA");
        fxaaFailed = !fxaaProgram;
        fxaaOn = fxaaProgram != 0;
        if (fxaaProgram)
            fxaaTexel = glGetUniformLocation(fxaaProgram, "u_texel");
    }
    if ((!rampOn && !fxaaOn) || version == rampTableVersion)
        return;
    if (!MakeRampResources()) {
        rampOn = fxaaOn = false;
        return;
    }
    rampTableVersion = version;
    if (identity)
        for (int i = 0; i < 256 * 3; i++)
            table[i] = (unsigned char)(i / 3);
    glBindTexture(GL_TEXTURE_2D, rampTable);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 256, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, table);  // 768-byte rows: any alignment
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

// on the GL thread, in place of the swap's blit: the back buffer (source: it or its resolve) into the window's
// rectangle through the ramp and FXAA, or false if the ramp is the identity and FXAA off (the caller blits)
bool BlitThroughRamp(GLuint source, int x, int y, int width, int height, GLenum filter)
{
    GLint savedActive, savedTextures[2], savedProgram, savedBuffer;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &savedActive);
    glActiveTexture(GL_TEXTURE1);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &savedTextures[1]);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &savedTextures[0]);
    UpdateRampTable();
    if (!rampOn && !fxaaOn) {
        glBindTexture(GL_TEXTURE_2D, savedTextures[0]);
        glActiveTexture(savedActive);
        return false;
    }
    glGetIntegerv(GL_CURRENT_PROGRAM, &savedProgram);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &savedBuffer);

    // the back buffer into a texture of its size
    glBindTexture(GL_TEXTURE_2D, rampScene);
    if (rampSceneWidth != backWidth || rampSceneHeight != backHeight) {
        rampSceneWidth = backWidth;
        rampSceneHeight = backHeight;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, backWidth, backHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindFramebuffer(GL_FRAMEBUFFER, rampFramebuffer);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rampScene, 0);
    }
    // FXAA's taps are bilinear
    if (fxaaOn)
        filter = GL_LINEAR;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, source);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, rampFramebuffer);
    blitFramebuffer(0, 0, backWidth, backHeight, 0, 0, backWidth, backHeight, GL_COLOR_BUFFER_BIT, GL_NEAREST);

    // drawn into the window's rectangle, with nothing of the render queue's state in the way
    GLboolean blend = glIsEnabled(GL_BLEND), depth = glIsEnabled(GL_DEPTH_TEST), cull = glIsEnabled(GL_CULL_FACE),
              stencil = glIsEnabled(GL_STENCIL_TEST), colourMask[4];
    glGetBooleanv(GL_COLOR_WRITEMASK, colourMask);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    GLint numAttributes = 0;
    glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &numAttributes);
    if (numAttributes > 32)
        numAttributes = 32;
    GLint enabled[32];
    for (int i = 0; i < numAttributes; i++) {
        glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &enabled[i]);
        if (i && enabled[i])
            glDisableVertexAttribArray(i);
    }
    GLint size0, type0, normalized0, stride0, buffer0;
    void *pointer0;
    glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_SIZE, &size0);
    glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_TYPE, &type0);
    glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &normalized0);
    glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &stride0);
    glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &buffer0);
    glGetVertexAttribPointerv(0, GL_VERTEX_ATTRIB_ARRAY_POINTER, &pointer0);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(x, y, width, height);
    glUseProgram(fxaaOn ? fxaaProgram : rampProgram);
    if (fxaaOn)
        glUniform2f(fxaaTexel, 1.0f / backWidth, 1.0f / backHeight);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, rampTable);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, rampScene);
    glBindBuffer(GL_ARRAY_BUFFER, rampBuffer);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(0);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    // the render queue's state as it was
    glBindBuffer(GL_ARRAY_BUFFER, buffer0);
    glVertexAttribPointer(0, size0, type0, normalized0, stride0, pointer0);
    for (int i = 0; i < numAttributes; i++)
        if (enabled[i])
            glEnableVertexAttribArray(i);
        else if (!i)
            glDisableVertexAttribArray(i);
    glBindBuffer(GL_ARRAY_BUFFER, savedBuffer);
    glUseProgram(savedProgram);
    glBindTexture(GL_TEXTURE_2D, savedTextures[0]);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, savedTextures[1]);
    glActiveTexture(savedActive);
    if (blend)
        glEnable(GL_BLEND);
    if (depth)
        glEnable(GL_DEPTH_TEST);
    if (cull)
        glEnable(GL_CULL_FACE);
    if (stencil)
        glEnable(GL_STENCIL_TEST);
    glColorMask(colourMask[0], colourMask[1], colourMask[2], colourMask[3]);
    return true;
}

}  // namespace

#ifdef __SWITCH__
// ---- the Debug Menu's upscaler (CarlNX v0.9.1) ----
//
// The scene is drawn again through a shader once all of it is in the back buffer and before the HUD, menus and text
// are (rwmbr_os.cpp's PortSceneEnd), which so stay as they are. Nothing is made until a mode is chosen; what one made
// is freed when the mode changes or goes OFF, and its textures are sized again when the back buffer's size or the
// preset changes.
//
// For SGSR and FSR the scene is drawn into the preset's part of the back buffer's width and height and made as large as
// it again by their shaders. The depth buffer is the same one, so the smaller scene needs no targets of its own.

namespace {

// The GL state the render queue keeps, saved here and put back at the end of the scope; in between, a draw writes all
// of its target's colour and leaves its alpha
class KeptState
{
public:
    KeptState()
    {
        glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
        glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
        glGetIntegerv(GL_CURRENT_PROGRAM, &program);
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &buffer);
        for (int i = 0; i < NUM_CAPS; i++) {
            enabledCaps[i] = glIsEnabled(caps[i]);
            glDisable(caps[i]);
        }
        glGetBooleanv(GL_COLOR_WRITEMASK, colourMask);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
        glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &numAttributes);
        if (numAttributes > MAX_ATTRIBUTES)
            numAttributes = MAX_ATTRIBUTES;
        for (int i = 0; i < numAttributes; i++) {
            glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &enabledAttributes[i]);
            if (enabledAttributes[i])
                glDisableVertexAttribArray(i);
        }
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_SIZE, &size0);
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_TYPE, &type0);
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &normalized0);
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &stride0);
        glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &buffer0);
        glGetVertexAttribPointerv(0, GL_VERTEX_ATTRIB_ARRAY_POINTER, &pointer0);
    }
    ~KeptState()
    {
        glDisableVertexAttribArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, buffer0);
        glVertexAttribPointer(0, size0, type0, normalized0, stride0, pointer0);
        for (int i = 0; i < numAttributes; i++)
            if (enabledAttributes[i])
                glEnableVertexAttribArray(i);
        glBindBuffer(GL_ARRAY_BUFFER, buffer);
        glUseProgram(program);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        glActiveTexture(active);
        for (int i = 0; i < NUM_CAPS; i++)
            if (enabledCaps[i])
                glEnable(caps[i]);
        glColorMask(colourMask[0], colourMask[1], colourMask[2], colourMask[3]);
    }

private:
    enum { NUM_CAPS = 5, MAX_ATTRIBUTES = 32 };
    static const GLenum caps[NUM_CAPS];
    GLint active, texture, program, buffer, numAttributes, enabledAttributes[MAX_ATTRIBUTES];
    GLint size0, type0, normalized0, stride0, buffer0;
    void *pointer0;
    GLboolean enabledCaps[NUM_CAPS], colourMask[4];

    KeptState(const KeptState &);
    KeptState &operator=(const KeptState &);
};

const GLenum KeptState::caps[NUM_CAPS] = {GL_BLEND, GL_DEPTH_TEST, GL_CULL_FACE, GL_STENCIL_TEST, GL_SCISSOR_TEST};

int upscalerMode = UPSCALER_OFF;    // what the rest is for
int upscalerBroken = UPSCALER_OFF;  // the mode that couldn't be made, until another is chosen
int upscalerWidth, upscalerHeight;  // the back buffer's when the textures were made
int upscalerPreset = UPSCALER_QUALITY;      // the frame's
int upscalerMadePreset = UPSCALER_QUALITY;  // the textures'
GLuint upscalerPrograms[2], upscalerQuad;  // the second is FSR's sharpening
// the scene copied out of the back buffer, for the first program to read; and for FSR what that made of it, at the back
// buffer's size, for the second
GLuint upscalerTextures[2], upscalerFramebuffers[2];

GLuint MakeUpscalerShader(GLenum type, const char *source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    GLint compiled = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        char log[512] = "";
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        PortSwitchLogError("[Upscaler] a shader doesn't compile: %s", log);
    }
    return shader;
}

GLuint MakeUpscalerProgram(const char *fragmentSource)
{
    GLuint vertex = MakeUpscalerShader(GL_VERTEX_SHADER, UPSCALE_VERTEX_GLSL);
    GLuint fragment = MakeUpscalerShader(GL_FRAGMENT_SHADER, fragmentSource);
    GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    GLint linked = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        glDeleteProgram(program);
        return 0;
    }
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "u_image"), 0);
    return program;
}

// a texture to draw into and read, at a size; made on the first call
bool SizeUpscalerTexture(GLuint *texture, GLuint *framebuffer, int width, int height)
{
    if (!*texture) {
        glGenTextures(1, texture);
        glGenFramebuffers(1, framebuffer);
    }
    glBindTexture(GL_TEXTURE_2D, *texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_FRAMEBUFFER, *framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *texture, 0);
    return glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}

void FreeUpscaler()
{
    if (upscalerMode == UPSCALER_OFF)
        return;
    // 0, for what wasn't made, is ignored
    for (int i = 0; i < 2; i++) {
        glDeleteProgram(upscalerPrograms[i]);
        upscalerPrograms[i] = 0;
    }
    glDeleteBuffers(1, &upscalerQuad);
    glDeleteFramebuffers(2, upscalerFramebuffers);
    glDeleteTextures(2, upscalerTextures);
    upscalerQuad = 0;
    memset(upscalerFramebuffers, 0, sizeof(upscalerFramebuffers));
    memset(upscalerTextures, 0, sizeof(upscalerTextures));
    upscalerWidth = upscalerHeight = 0;
    upscalerMode = UPSCALER_OFF;
}

// the size the scene is drawn at in a mode, with the frame's preset: at 1280x720 853x480, 752x423, 640x360 and 426x240,
// at 1920x1080 1280x720, 1129x635, 960x540 and 640x360. Never under 320x180, which only a small back buffer gives
void GetSceneSize(int mode, int *width, int *height)
{
    static const struct
    {
        int part, whole;
    } scales[UPSCALER_PRESET_COUNT] = {{2, 3}, {10, 17}, {1, 2}, {1, 3}};
    *width = backWidth;
    *height = backHeight;
    if (mode < UPSCALER_SGSR)
        return;
    const int part = scales[upscalerPreset].part, whole = scales[upscalerPreset].whole;
    const int sceneW = backWidth * part / whole, sceneH = backHeight * part / whole;
    if (sceneW >= 320 && sceneH >= 180) {
        *width = sceneW;
        *height = sceneH;
    } else if (backWidth > 320 && backHeight > 180) {
        *width = 320;
        *height = 180;
    }
}

void SetUpscalerSizes(GLuint program, int width, int height)
{
    glUseProgram(program);
    glUniform2f(glGetUniformLocation(program, "u_texel"), 1.0f / width, 1.0f / height);
    glUniform2f(glGetUniformLocation(program, "u_target"), 1.0f / backWidth, 1.0f / backHeight);
}

// a mode's programs, and its textures for the back buffer's size and the preset; within a KeptState
bool MakeUpscaler(int mode)
{
    if (mode != upscalerMode) {
        static const char *const shaders[UPSCALER_COUNT] = {NULL, UPSCALE_CAS_GLSL, UPSCALE_SGSR_GLSL,
                                                            UPSCALE_EASU_GLSL};
        FreeUpscaler();
        upscalerMode = mode;
        upscalerPrograms[0] = MakeUpscalerProgram(shaders[mode]);
        if (mode == UPSCALER_FSR)
            upscalerPrograms[1] = MakeUpscalerProgram(UPSCALE_RCAS_GLSL);
        if (!upscalerPrograms[0] || (mode == UPSCALER_FSR && !upscalerPrograms[1]))
            return false;
        static const GLfloat quad[] = {-1.0f, -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f};
        glGenBuffers(1, &upscalerQuad);
        glBindBuffer(GL_ARRAY_BUFFER, upscalerQuad);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    }
    int width, height;
    GetSceneSize(mode, &width, &height);
    while (glGetError() != GL_NO_ERROR) {
    }
    bool made = SizeUpscalerTexture(&upscalerTextures[0], &upscalerFramebuffers[0], width, height);
    SetUpscalerSizes(upscalerPrograms[0], width, height);
    if (mode == UPSCALER_FSR) {
        made = SizeUpscalerTexture(&upscalerTextures[1], &upscalerFramebuffers[1], backWidth, backHeight) && made;
        SetUpscalerSizes(upscalerPrograms[1], backWidth, backHeight);
    }
    if (!made || glGetError() != GL_NO_ERROR) {
        PortSwitchLogError("[Upscaler] no textures for %dx%d", backWidth, backHeight);
        return false;
    }
    upscalerWidth = backWidth;
    upscalerHeight = backHeight;
    upscalerMadePreset = upscalerPreset;
    PortSwitchLogInfo("[Upscaler] %s: the scene at %dx%d, the game at %dx%d", PortUpscalerName(mode), width, height,
                      backWidth, backHeight);
    return true;
}

// whether a mode can run in this frame. Makes what it needs the first time, and its textures again when the back
// buffer's size has changed, which only the swap does, or the preset, which only a frame's start does
bool ReadyUpscaler(int mode)
{
    if (mode == upscalerBroken || !backFramebuffer)
        return false;
    if (mode == upscalerMode && upscalerWidth == backWidth && upscalerHeight == backHeight &&
        upscalerMadePreset == upscalerPreset)
        return true;
    KeptState kept;
    const bool made = MakeUpscaler(mode);
    if (!made) {
        PortSwitchLogError("[Upscaler] %s can't run here: OFF", PortUpscalerName(mode));
        FreeUpscaler();
        upscalerBroken = mode;
        PortUpscalerFailed();
    }
    glBindFramebuffer(GL_FRAMEBUFFER, backFramebuffer);
    return made;
}

// the whole of a framebuffer of the back buffer's size, drawn with a program from a texture; within a KeptState
void DrawUpscalerPass(GLuint framebuffer, GLuint program, GLuint texture)
{
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glViewport(0, 0, backWidth, backHeight);
    glUseProgram(program);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindBuffer(GL_ARRAY_BUFFER, upscalerQuad);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(0);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

}  // namespace

// on the GL thread, for rqSceneBegin and rqSceneEnd. After either, the back buffer is bound, with the scene's part of
// it, or the whole, as the viewport
void PortRendererSceneBegin(int packed)
{
    const int mode = UPSCALER_PACKED_MODE(packed);
    upscalerPreset = UPSCALER_PACKED_PRESET(packed);
    if (mode != upscalerBroken)
        upscalerBroken = UPSCALER_OFF;
    if (!ReadyUpscaler(mode))
        return;
    GetSceneSize(mode, &sceneWidth, &sceneHeight);
    glBindFramebuffer(GL_FRAMEBUFFER, backFramebuffer);
    glViewport(0, 0, sceneWidth, sceneHeight);
}

void PortRendererSceneEnd(int packed)
{
    const int mode = UPSCALER_PACKED_MODE(packed);
    upscalerPreset = UPSCALER_PACKED_PRESET(packed);
    const bool smaller = sceneWidth != 0;
    sceneWidth = sceneHeight = 0;
    if (mode != upscalerBroken)
        upscalerBroken = UPSCALER_OFF;
    if (mode == UPSCALER_OFF)
        FreeUpscaler();
    // a scene that wasn't drawn smaller, its mode having failed, is left as it is
    else if (smaller == (mode >= UPSCALER_SGSR) && ReadyUpscaler(mode)) {
        KeptState kept;
        int width, height;
        GetSceneSize(mode, &width, &height);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, ReadableBackBuffer());
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, upscalerFramebuffers[0]);
        blitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        if (mode == UPSCALER_FSR) {
            DrawUpscalerPass(upscalerFramebuffers[1], upscalerPrograms[0], upscalerTextures[0]);
            DrawUpscalerPass(backFramebuffer, upscalerPrograms[1], upscalerTextures[1]);
        } else {
            DrawUpscalerPass(backFramebuffer, upscalerPrograms[0], upscalerTextures[0]);
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, backFramebuffer);
    glViewport(0, 0, backWidth, backHeight);
}
#endif

void OS_ScreenSwapBuffers()
{
    static int frame;
#ifdef __SWITCH__
    sceneWidth = sceneHeight = 0;  // a scene that was begun has ended by now, but for a frame the game gave up
#endif
    static const bool windowShots = getenv("GTASA_PORT_SCREENSHOT_WINDOW") != NULL;
    // what the swap reads: the back buffer, resolved first if it's multisampled
    GLuint source = ReadableBackBuffer();
    if (source != backFramebuffer)
        glBindFramebuffer(GL_READ_FRAMEBUFFER, source);
    if (!windowShots || !backFramebuffer)
        Screenshot(frame, backWidth, backHeight, "back buffer");
    frame++;
    if (backFramebuffer) {
        int windowWidth, windowHeight;
        PortWindowGetDrawableSize(&windowWidth, &windowHeight);
        GLboolean scissor = glIsEnabled(GL_SCISSOR_TEST);
        if (scissor)
            glDisable(GL_SCISSOR_TEST);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, windowWidth, windowHeight);
        GLfloat clear[4];
        glGetFloatv(GL_COLOR_CLEAR_VALUE, clear);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glClearColor(clear[0], clear[1], clear[2], clear[3]);
        // the largest rectangle of the back buffer's aspect, centred
        int width = windowWidth, height = windowHeight;
        if ((long long)windowWidth * backHeight > (long long)windowHeight * backWidth)
            width = (int)((long long)windowHeight * backWidth / backHeight);
        else
            height = (int)((long long)windowWidth * backHeight / backWidth);
        int x = (windowWidth - width) / 2, y = (windowHeight - height) / 2;
        GLenum filter = width == backWidth && height == backHeight ? GL_NEAREST : GL_LINEAR;
        if (!BlitThroughRamp(source, x, y, width, height, filter)) {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, source);
            blitFramebuffer(0, 0, backWidth, backHeight, x, y, x + width, y + height, GL_COLOR_BUFFER_BIT, filter);
        }
        if (windowShots) {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            Screenshot(frame - 1, windowWidth, windowHeight, "window");
        }
        Swap();
#ifdef __SWITCH__
        PortSwitchSaltyNXFrame(backWidth, backHeight, windowWidth, windowHeight);
#endif
        // a new video mode's size or antialiasing's count, from the next frame on
        if (backWidth != (int)OS_ScreenGetWidth() || backHeight != (int)OS_ScreenGetHeight() ||
            (renderbufferStorageMultisample && backSamples != (int)PortRendererSamples()))
            SizeBackBuffer();
        glBindFramebuffer(GL_FRAMEBUFFER, backFramebuffer);
        glViewport(0, 0, backWidth, backHeight);
        if (scissor)
            glEnable(GL_SCISSOR_TEST);
    } else {
        Swap();
#ifdef __SWITCH__
        int windowWidth, windowHeight;
        PortWindowGetDrawableSize(&windowWidth, &windowHeight);
        PortSwitchSaltyNXFrame(windowWidth, windowHeight, windowWidth, windowHeight);
#endif
    }
}

bool PortRendererCreateContext()
{
    if (PortWindowCreateGLContext())
        return true;
#if !defined(_WIN32)
    // why, for the message (#4745)
    PortRendererFailed("no GL ES 2.0 context: %s", PortWindowLastError()[0] ? PortWindowLastError() : "no window");
#endif
    return false;
}

void PortRendererMakeCurrent(bool current)
{
    PortWindowGLMakeCurrent(current);
    if (current)
        PortRendererBindBackBuffer();
}
