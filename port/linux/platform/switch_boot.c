#ifdef __SWITCH__
#include <SDL.h>
#include <GLES2/gl2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <malloc.h>
#include <switch.h>

void PortSwitchQuerySysInfo(int *outAppletType, int *outDocked,
                            double *outFreeMB, double *outUsedMB, double *outTotalMB)
{
    u64 totalMem = 0, usedMem = 0;
    svcGetInfo(&totalMem, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0);
    svcGetInfo(&usedMem, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0);
    struct mallinfo mi = mallinfo();
    u64 freeArena = mi.fordblks > 0 ? (u64)mi.fordblks : 0;
    u64 unmapped = totalMem > usedMem ? (totalMem - usedMem) : 0;
    u64 freeBytes = unmapped + freeArena;
    u64 usedBytes = totalMem > freeBytes ? (totalMem - freeBytes) : usedMem;
    if (outAppletType)
        *outAppletType = (int)appletGetAppletType();
    if (outDocked)
        *outDocked = (appletGetOperationMode() == AppletOperationMode_Console) ? 1 : 0;
    if (outFreeMB)
        *outFreeMB = (double)freeBytes / (1024.0 * 1024.0);
    if (outUsedMB)
        *outUsedMB = (double)usedBytes / (1024.0 * 1024.0);
    if (outTotalMB)
        *outTotalMB = (double)totalMem / (1024.0 * 1024.0);
}

// Compact 8x8 ASCII bitmap font (32..126), MSB = left pixel
static const unsigned char kFont8x8[95][8] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // ' '
    {0x18,0x3C,0x3C,0x18,0x18,0x00,0x18,0x00}, // '!'
    {0x6C,0x6C,0x24,0x00,0x00,0x00,0x00,0x00}, // '"'
    {0x6C,0x6C,0xFE,0x6C,0xFE,0x6C,0x6C,0x00}, // '#'
    {0x18,0x7E,0xC0,0x7C,0x06,0xFC,0x18,0x00}, // '$'
    {0x00,0xC6,0xCC,0x18,0x30,0x66,0xC6,0x00}, // '%'
    {0x38,0x6C,0x38,0x76,0xDC,0xCC,0x76,0x00}, // '&'
    {0x30,0x30,0x60,0x00,0x00,0x00,0x00,0x00}, // '''
    {0x18,0x30,0x60,0x60,0x60,0x30,0x18,0x00}, // '('
    {0x60,0x30,0x18,0x18,0x18,0x30,0x60,0x00}, // ')'
    {0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00}, // '*'
    {0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00}, // '+'
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x30}, // ','
    {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00}, // '-'
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00}, // '.'
    {0x06,0x0C,0x18,0x30,0x60,0xC0,0x80,0x00}, // '/'
    {0x7C,0xC6,0xCE,0xDE,0xF6,0xE6,0x7C,0x00}, // '0'
    {0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00}, // '1'
    {0x7C,0xC6,0x06,0x1C,0x30,0x66,0xFE,0x00}, // '2'
    {0x7C,0xC6,0x06,0x3C,0x06,0xC6,0x7C,0x00}, // '3'
    {0x1C,0x3C,0x6C,0xCC,0xFE,0x0C,0x1E,0x00}, // '4'
    {0xFE,0xC0,0xFC,0x06,0x06,0xC6,0x7C,0x00}, // '5'
    {0x38,0x60,0xC0,0xFC,0xC6,0xC6,0x7C,0x00}, // '6'
    {0xFE,0xC6,0x0C,0x18,0x30,0x30,0x30,0x00}, // '7'
    {0x7C,0xC6,0xC6,0x7C,0xC6,0xC6,0x7C,0x00}, // '8'
    {0x7C,0xC6,0xC6,0x7E,0x06,0x0C,0x78,0x00}, // '9'
    {0x00,0x18,0x18,0x00,0x00,0x18,0x18,0x00}, // ':'
    {0x00,0x18,0x18,0x00,0x00,0x18,0x18,0x30}, // ';'
    {0x0C,0x18,0x30,0x60,0x30,0x18,0x0C,0x00}, // '<'
    {0x00,0x00,0x7E,0x00,0x7E,0x00,0x00,0x00}, // '='
    {0x60,0x30,0x18,0x0C,0x18,0x30,0x60,0x00}, // '>'
    {0x7C,0xC6,0x0C,0x18,0x18,0x00,0x18,0x00}, // '?'
    {0x7C,0xC6,0xDE,0xDE,0xDE,0xC0,0x78,0x00}, // '@'
    {0x38,0x6C,0xC6,0xFE,0xC6,0xC6,0xC6,0x00}, // 'A'
    {0xFC,0x66,0x66,0x7C,0x66,0x66,0xFC,0x00}, // 'B'
    {0x3C,0x66,0xC0,0xC0,0xC0,0x66,0x3C,0x00}, // 'C'
    {0xF8,0x6C,0x66,0x66,0x66,0x6C,0xF8,0x00}, // 'D'
    {0xFE,0x62,0x68,0x78,0x68,0x62,0xFE,0x00}, // 'E'
    {0xFE,0x62,0x68,0x78,0x68,0x60,0xF0,0x00}, // 'F'
    {0x3C,0x66,0xC0,0xC0,0xCE,0x66,0x3E,0x00}, // 'G'
    {0xC6,0xC6,0xC6,0xFE,0xC6,0xC6,0xC6,0x00}, // 'H'
    {0x7E,0x18,0x18,0x18,0x18,0x18,0x7E,0x00}, // 'I'
    {0x1E,0x0C,0x0C,0x0C,0xCC,0xCC,0x78,0x00}, // 'J'
    {0xE6,0x66,0x6C,0x78,0x6C,0x66,0xE6,0x00}, // 'K'
    {0xF0,0x60,0x60,0x60,0x62,0x66,0xFE,0x00}, // 'L'
    {0xC6,0xEE,0xFE,0xFE,0xD6,0xC6,0xC6,0x00}, // 'M'
    {0xC6,0xE6,0xF6,0xDE,0xCE,0xC6,0xC6,0x00}, // 'N'
    {0x7C,0xC6,0xC6,0xC6,0xC6,0xC6,0x7C,0x00}, // 'O'
    {0xFC,0x66,0x66,0x7C,0x60,0x60,0xF0,0x00}, // 'P'
    {0x7C,0xC6,0xC6,0xC6,0xD6,0xDE,0x7C,0x06}, // 'Q'
    {0xFC,0x66,0x66,0x7C,0x6C,0x66,0xE6,0x00}, // 'R'
    {0x7C,0xC6,0x60,0x38,0x0C,0xC6,0x7C,0x00}, // 'S'
    {0x7E,0x5A,0x18,0x18,0x18,0x18,0x3C,0x00}, // 'T'
    {0xC6,0xC6,0xC6,0xC6,0xC6,0xC6,0x7C,0x00}, // 'U'
    {0xC6,0xC6,0xC6,0xC6,0x6C,0x38,0x10,0x00}, // 'V'
    {0xC6,0xC6,0xD6,0xFE,0xFE,0xEE,0xC6,0x00}, // 'W'
    {0xC6,0x6C,0x38,0x38,0x6C,0xC6,0xC6,0x00}, // 'X'
    {0x66,0x66,0x66,0x3C,0x18,0x18,0x3C,0x00}, // 'Y'
    {0xFE,0xC6,0x0C,0x18,0x30,0x66,0xFE,0x00}, // 'Z'
    {0x3C,0x30,0x30,0x30,0x30,0x30,0x3C,0x00}, // '['
    {0xC0,0x60,0x30,0x18,0x0C,0x06,0x02,0x00}, // '\'
    {0x3C,0x0C,0x0C,0x0C,0x0C,0x0C,0x3C,0x00}, // ']'
    {0x10,0x38,0x6C,0xC6,0x00,0x00,0x00,0x00}, // '^'
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF}, // '_'
    {0x30,0x18,0x0C,0x00,0x00,0x00,0x00,0x00}, // '`'
    {0x00,0x00,0x78,0x0C,0x7C,0xCC,0x76,0x00}, // 'a'
    {0xE0,0x60,0x7C,0x66,0x66,0x66,0xDC,0x00}, // 'b'
    {0x00,0x00,0x7C,0xC6,0xC0,0xC6,0x7C,0x00}, // 'c'
    {0x1C,0x0C,0x7C,0xCC,0xCC,0xCC,0x76,0x00}, // 'd'
    {0x00,0x00,0x7C,0xC6,0xFE,0xC0,0x7C,0x00}, // 'e'
    {0x38,0x6C,0x60,0xF8,0x60,0x60,0xF0,0x00}, // 'f'
    {0x00,0x00,0x76,0xCC,0xCC,0x7C,0x0C,0x78}, // 'g'
    {0xE0,0x60,0x6C,0x76,0x66,0x66,0xE6,0x00}, // 'h'
    {0x18,0x00,0x38,0x18,0x18,0x18,0x3C,0x00}, // 'i'
    {0x06,0x00,0x0E,0x06,0x06,0x66,0x66,0x3C}, // 'j'
    {0xE0,0x60,0x66,0x6C,0x78,0x6C,0xE6,0x00}, // 'k'
    {0x38,0x18,0x18,0x18,0x18,0x18,0x3C,0x00}, // 'l'
    {0x00,0x00,0xCC,0xFE,0xFE,0xD6,0xC6,0x00}, // 'm'
    {0x00,0x00,0xDC,0x66,0x66,0x66,0x66,0x00}, // 'n'
    {0x00,0x00,0x7C,0xC6,0xC6,0xC6,0x7C,0x00}, // 'o'
    {0x00,0x00,0xDC,0x66,0x66,0x7C,0x60,0xF0}, // 'p'
    {0x00,0x00,0x76,0xCC,0xCC,0x7C,0x0C,0x1E}, // 'q'
    {0x00,0x00,0xDC,0x76,0x60,0x60,0xF0,0x00}, // 'r'
    {0x00,0x00,0x7C,0xC0,0x7C,0x06,0xFC,0x00}, // 's'
    {0x30,0x30,0xFC,0x30,0x30,0x36,0x1C,0x00}, // 't'
    {0x00,0x00,0xCC,0xCC,0xCC,0xCC,0x76,0x00}, // 'u'
    {0x00,0x00,0xC6,0xC6,0xC6,0x6C,0x38,0x00}, // 'v'
    {0x00,0x00,0xC6,0xD6,0xFE,0xFE,0x6C,0x00}, // 'w'
    {0x00,0x00,0xC6,0x6C,0x38,0x6C,0xC6,0x00}, // 'x'
    {0x00,0x00,0xC6,0xC6,0xC6,0x7E,0x06,0x7C}, // 'y'
    {0x00,0x00,0xFE,0x0C,0x38,0x60,0xFE,0x00}, // 'z'
    {0x0E,0x18,0x18,0x70,0x18,0x18,0x0E,0x00}, // '{'
    {0x18,0x18,0x18,0x00,0x18,0x18,0x18,0x00}, // '|'
    {0x70,0x18,0x18,0x0E,0x18,0x18,0x70,0x00}, // '}'
    {0x76,0xDC,0x00,0x00,0x00,0x00,0x00,0x00}, // '~'
};

enum { FB_W = 640, FB_H = 360 };

static void DrawChar(unsigned int *fb, int x, int y, char ch, unsigned int color)
{
    if (ch < 32 || ch > 126)
        ch = '?';
    const unsigned char *glyph = kFont8x8[ch - 32];
    for (int row = 0; row < 8; row++) {
        int py = y + row;
        if (py < 0 || py >= FB_H)
            continue;
        unsigned char bits = glyph[row];
        for (int col = 0; col < 8; col++) {
            int px = x + col;
            if ((bits & (0x80 >> col)) && px >= 0 && px < FB_W)
                fb[py * FB_W + px] = color;
        }
    }
}

static void DrawText(unsigned int *fb, int x, int y, const char *text, unsigned int color)
{
    for (; *text; text++, x += 8)
        DrawChar(fb, x, y, *text, color);
}

static GLuint CompileShader(GLenum type, const char *src)
{
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    return s;
}

static void PresentSplash(SDL_Window *window, GLuint prog, GLuint tex, const unsigned int *fb)
{
    int vw = 1280, vh = 720;
    if (appletGetOperationMode() != AppletOperationMode_Handheld) {
        vw = 1920;
        vh = 1080;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, vw, vh);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    for (GLuint i = 0; i < 8; i++)
        glDisableVertexAttribArray(i);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, FB_W, FB_H, GL_RGBA, GL_UNSIGNED_BYTE, fb);

    static const GLfloat kQuad[] = {
        -1.0f, -1.0f, 0.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 0.0f,
    };
    glUseProgram(prog);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    GLint locPos = glGetAttribLocation(prog, "a_pos");
    GLint locUv = glGetAttribLocation(prog, "a_uv");
    glEnableVertexAttribArray((GLuint)locPos);
    glEnableVertexAttribArray((GLuint)locUv);
    glVertexAttribPointer((GLuint)locPos, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), kQuad);
    glVertexAttribPointer((GLuint)locUv, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), kQuad + 2);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glDisableVertexAttribArray((GLuint)locPos);
    glDisableVertexAttribArray((GLuint)locUv);

    SDL_GL_SwapWindow(window);
}

static bool WaitOrSkipA(int totalMs)
{
    for (int elapsed = 0; elapsed < totalMs; elapsed += 25) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT)
                return true;
            if (ev.type == SDL_CONTROLLERBUTTONDOWN && ev.cbutton.button == SDL_CONTROLLER_BUTTON_A)
                return true;
            if (ev.type == SDL_JOYBUTTONDOWN && ev.jbutton.button == 0)
                return true;
            if (ev.type == SDL_KEYDOWN && (ev.key.keysym.sym == SDLK_RETURN || ev.key.keysym.sym == SDLK_SPACE))
                return true;
        }
        SDL_Delay(25);
    }
    return false;
}

void PortSwitchBootSplashGL(void *sdlWindow)
{
    SDL_Window *window = (SDL_Window *)sdlWindow;
    if (!window)
        return;

    unsigned int *fb = (unsigned int *)calloc(FB_W * FB_H, sizeof(unsigned int));
    if (!fb)
        return;
    // Opaque black background (ABGR little-endian: 0xFF000000)
    for (int i = 0; i < FB_W * FB_H; i++)
        fb[i] = 0xFF000000u;

    const char *vsrc =
        "attribute vec2 a_pos;"
        "attribute vec2 a_uv;"
        "varying vec2 v_uv;"
        "void main() { v_uv = a_uv; gl_Position = vec4(a_pos, 0.0, 1.0); }";
    const char *fsrc =
        "precision mediump float;"
        "uniform sampler2D u_tex;"
        "varying vec2 v_uv;"
        "void main() { gl_FragColor = texture2D(u_tex, v_uv); }";

    GLuint vs = CompileShader(GL_VERTEX_SHADER, vsrc);
    GLuint fs = CompileShader(GL_FRAGMENT_SHADER, fsrc);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, FB_W, FB_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, fb);

    // Colors in ABGR (little-endian RGBA)
    const unsigned int kWhite  = 0xFFFFFFFFu;
    const unsigned int kCyan   = 0xFFFFFF55u;
    const unsigned int kRed    = 0xFF4444FFu;
    const unsigned int kYellow = 0xFF55FFFFu;
    const unsigned int kGreen  = 0xFF55FF55u;
    const unsigned int kGray   = 0xFF999999u;

    const int x = 24;
    int y = 24;

    DrawText(fb, x, y, "================================================", kCyan); y += 12;
    DrawText(fb, x, y, "  CarlNX - GTA San Andreas PC Port (Nintendo Switch)", kWhite); y += 12;
    DrawText(fb, x, y, "  By Holymagi | TEST BUILD (DEV)", kCyan); y += 12;
    DrawText(fb, x, y, "================================================", kCyan); y += 22;

    DrawText(fb, x, y, "[WARNING] DO NOT LEAK OR SELL THIS BUILD!", kRed); y += 14;
    DrawText(fb, x, y, "Ini masih Test Build (WIP). Audio masih belum diimplementasikan.", kYellow); y += 20;
    DrawText(fb, x, y, "(Tekan A untuk langsung lanjut)", kGray); y += 22;

    SDL_ShowWindow(window);
    PresentSplash(window, prog, tex, fb);
    bool skipped = WaitOrSkipA(350);

    char line[128];
    const char *opMode = appletGetOperationMode() == AppletOperationMode_Handheld ? "Handheld (1280x720)" : "Docked (1920x1080)";
    snprintf(line, sizeof(line), "[INIT] Checking Switch environment & operation mode (%s)...", opMode);
    DrawText(fb, x, y, line, kWhite); y += 14;
    PresentSplash(window, prog, tex, fb);
    if (!skipped)
        skipped = WaitOrSkipA(350);

    struct stat stImg, stDat;
    bool hasData = stat("sdmc:/switch/CarlNX/models/gta3.img", &stImg) == 0 &&
                   stat("sdmc:/switch/CarlNX/data/gta.dat", &stDat) == 0;
    DrawText(fb, x, y, "[INIT] Mounting SDMC & checking game directory...", kWhite);
    DrawText(fb, x + 50 * 8, y, hasData ? "OK" : "MISSING", hasData ? kGreen : kRed); y += 14;
    PresentSplash(window, prog, tex, fb);
    if (!skipped)
        skipped = WaitOrSkipA(350);

    DrawText(fb, x, y, "[INIT] Audio subsystem: ", kWhite);
    DrawText(fb, x + 24 * 8, y, "WIP / Dummy fallback active", kYellow); y += 14;
    PresentSplash(window, prog, tex, fb);
    if (!skipped)
        skipped = WaitOrSkipA(350);

    DrawText(fb, x, y, "[INIT] Preparing SDL2 + OpenGL ES 3.2 (Mesa)...", kWhite); y += 22;
    PresentSplash(window, prog, tex, fb);
    if (!skipped)
        skipped = WaitOrSkipA(350);

    DrawText(fb, x, y, "[BOOT] Launching GTA San Andreas...", kGreen);
    PresentSplash(window, prog, tex, fb);
    if (!skipped)
        WaitOrSkipA(1000);

    // Clear to black before handing off to game renderer
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    SDL_GL_SwapWindow(window);

    glUseProgram(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDeleteTextures(1, &tex);
    glDeleteProgram(prog);
    free(fb);
}

static void DrawSystemdOk(unsigned int *fb, int x, int y, const char *msg,
                          unsigned int cWhite, unsigned int cGreen, unsigned int cGray)
{
    DrawText(fb, x, y, "[  ", cGray);
    DrawText(fb, x + 3 * 8, y, "OK", cGreen);
    DrawText(fb, x + 5 * 8, y, "  ] ", cGray);
    DrawText(fb, x + 9 * 8, y, msg, cWhite);
}

void PortSwitchShutdownSplashGL(void *sdlWindow)
{
    SDL_Window *window = (SDL_Window *)sdlWindow;
    if (!window)
        return;

    unsigned int *fb = (unsigned int *)calloc(FB_W * FB_H, sizeof(unsigned int));
    if (!fb)
        return;
    for (int i = 0; i < FB_W * FB_H; i++)
        fb[i] = 0xFF000000u;

    const char *vsrc =
        "attribute vec2 a_pos;"
        "attribute vec2 a_uv;"
        "varying vec2 v_uv;"
        "void main() { v_uv = a_uv; gl_Position = vec4(a_pos, 0.0, 1.0); }";
    const char *fsrc =
        "precision mediump float;"
        "uniform sampler2D u_tex;"
        "varying vec2 v_uv;"
        "void main() { gl_FragColor = texture2D(u_tex, v_uv); }";

    GLuint vs = CompileShader(GL_VERTEX_SHADER, vsrc);
    GLuint fs = CompileShader(GL_FRAGMENT_SHADER, fsrc);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, FB_W, FB_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, fb);

    const unsigned int kWhite = 0xFFFFFFFFu;
    const unsigned int kGreen = 0xFF55FF55u;
    const unsigned int kGray  = 0xFFAAAAAAu;
    const unsigned int kCyan  = 0xFFFFFF55u;

    const int x = 24;
    int y = 24;

    DrawText(fb, x, y, "CarlNX Shutdown Sequence initiated...", kCyan); y += 22;
    PresentSplash(window, prog, tex, fb);
    bool skipped = WaitOrSkipA(200);

    static const char *const kSteps[] = {
        "Stopped GTA San Andreas Engine.",
        "Stopped Audio Subsystem (WIP Dummy).",
        "Flushed SDMC save & config buffers.",
        "Unmounted game data directory.",
        "Released OpenGL ES 3.2 (Mesa) context.",
        "Reached target Returning to hbmenu.",
    };
    const int nSteps = (int)(sizeof(kSteps) / sizeof(kSteps[0]));
    for (int i = 0; i < nSteps; i++) {
        DrawSystemdOk(fb, x, y, kSteps[i], kWhite, kGreen, kGray);
        y += 16;
        PresentSplash(window, prog, tex, fb);
        if (!skipped)
            skipped = WaitOrSkipA(i == nSteps - 1 ? 450 : 200);
    }

    glUseProgram(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDeleteTextures(1, &tex);
    glDeleteProgram(prog);
    free(fb);
}
#endif
