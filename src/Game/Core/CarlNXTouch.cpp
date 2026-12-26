// CarlNX (Switch port): the handheld touchscreen (v0.6.0). See CarlNXTouch.h.
//
// SDL's own touch-to-mouse events are off (window_sdl2.cpp), so this file is the only way a finger reaches the game. One
// context at a time has the panel:
//   the frontend     the PC menu's mouse: a tap clicks, a held or sideways finger drags sliders; on the map a finger
//                    drags it, two pinch it and a long press is the right click, the waypoint
//   the Debug Menu   CarlNXDebugMenuOnTouch has it all, and the mouse nothing
//   the movies       a tap is the left click that skips them
//   anything else    play: the panel isn't read at all
// A finger that's down when the context changes does nothing until every finger is lifted.
#ifdef __SWITCH__

#include "CarlNXTouch.h"
#include "Pad.h"
#include "../FrontEnd/Frontend.h"
#include "../skeleton/skeleton.h"
#include "../win/win.h"
#include "../win/osw.h"
#include "../win/GameState.h"
#include <math.h>

extern "C" {
// switch_boot.c: the fingers on the panel, at most maxPoints, in its own 1280 x 720. 0 when docked
int PortSwitchTouchPoll(int *outIds, int *outX, int *outY, int maxPoints);
extern int g_carlNXDebugMenuOpen;
}

namespace {

const int   kPanelWidth      = 1280;
const int   kPanelHeight     = 720;
const float kSlop            = 24.0f;  // panel pixels a finger moves before it's a drag
const float kPinchMinSpread  = 40.0f;
const DWORD kSliderHoldMs    = 200;
const DWORD kWaypointHoldMs  = 500;
// CMenuManager::UserInput tests the pointer it read a frame ago, and picks an option only when the pointer moved: a
// button may go down this many frames after the finger put the pointer there
const int   kPointerFrames   = 4;

enum Context
{
    CONTEXT_NONE,
    CONTEXT_MOVIE,
    CONTEXT_FRONTEND,
    CONTEXT_DEBUG_MENU
};

enum Gesture
{
    GESTURE_NONE,
    GESTURE_PRESS,      // a finger down, not yet a tap, drag or hold
    GESTURE_HOLD,       // the left button is down, on the row where the finger landed
    GESTURE_TRACK,      // a drag in a menu: the pointer follows it and nothing is clicked
    GESTURE_PAN,        // the map
    GESTURE_PINCH,      // the map
    GESTURE_DEBUG,      // the Debug Menu's
    GESTURE_IGNORE,     // until every finger is lifted
    GESTURE_CLICK,      // the finger's gone: its click is still to come
    GESTURE_CANCEL      // the finger's gone: the left button comes up away from every option
};

Context s_context = CONTEXT_NONE;
Gesture s_gesture = GESTURE_NONE;
int     s_frames;        // since the finger landed
int     s_stepFrames;    // since GESTURE_CLICK or GESTURE_CANCEL started
DWORD   s_startMs;
int     s_fingerId;
float   s_startX, s_startY;
float   s_lastX, s_lastY;
float   s_lastSpread;
bool    s_moved;
bool    s_onMap;
bool    s_pointing;
int     s_mapFrames;     // the map screen took input within this many updates

// this frame's, for the map screen and the Debug Menu
bool    s_mapGesture;
float   s_panX, s_panY, s_zoom, s_zoomX, s_zoomY;
bool    s_debugEvent;
int     s_debugPhase;
float   s_debugX, s_debugY;

Context GetContext()
{
    if (gGameState == GS_LOGO_MPEG || gGameState == GS_INTRO_MPEG)
        return CONTEXT_MOVIE;
    if (FrontEndMenuManager.m_field5c)
        return CONTEXT_FRONTEND;
    if (g_carlNXDebugMenuOpen && !FrontEndMenuManager.m_MainMenu)
        return CONTEXT_DEBUG_MENU;
    return CONTEXT_NONE;
}

// the panel to the game's screen: the largest rectangle of its aspect, centred, as the renderer blits it
// (rwmbr_gl.cpp) and window_sdl2.cpp's GameRect has it for the mouse
void PanelToGame(float x, float y, float *gameX, float *gameY)
{
    const float gameWidth  = (float)RsGlobal.screenWidth;
    const float gameHeight = (float)RsGlobal.screenHeight;
    float width  = (float)kPanelWidth;
    float height = (float)kPanelHeight;
    if (width * gameHeight > height * gameWidth)
        width = height * gameWidth / gameHeight;
    else
        height = width * gameHeight / gameWidth;
    *gameX = (x - (kPanelWidth - width) * 0.5f) * gameWidth / width;
    *gameY = (y - (kPanelHeight - height) * 0.5f) * gameHeight / height;
}

// and to the 640 x 448 screen that STRETCH_HUD_X / SCALE_HUD_Y and the menu's StretchX / StretchY spread over that one
void PanelToHud(float x, float y, float *hudX, float *hudY)
{
    PanelToGame(x, y, hudX, hudY);
    *hudX = *hudX * DEFAULT_HUD_WIDTH / (float)RsGlobal.screenWidth;
    *hudY = *hudY * DEFAULT_HUD_HEIGHT / (float)RsGlobal.screenHeight;
}

// and to the map's, which is in the middle of the game's screen (CMenuManager::StretchMapX)
void PanelToMap(float x, float y, float *mapX, float *mapY)
{
    PanelToGame(x, y, mapX, mapY);
    *mapX = (*mapX - RsGlobal.screenWidth * 0.5f) / HUD_SIZE_MULT_X + DEFAULT_HUD_WIDTH * 0.5f;
    *mapY = *mapY * DEFAULT_HUD_HEIGHT / (float)RsGlobal.screenHeight;
}

void SetPointer(float x, float y)
{
    float gameX, gameY;
    PanelToGame(x, y, &gameX, &gameY);
    int pointerX = (int)gameX;
    // a pixel to the side for a frame: a tap where the last one was has to move the pointer too
    if (s_frames == 1)
        pointerX += pointerX > 1 ? -1 : 1;
    FrontEndMenuManager.WinMousePosX = pointerX;
    FrontEndMenuManager.WinMousePosY = (int)gameY;
    s_pointing = true;
}

void SetGesture(Gesture gesture)
{
    s_gesture    = gesture;
    s_stepFrames = 0;
}

bool IsInMapWindow(float x, float y)
{
    float hudX, hudY;
    PanelToMap(x, y, &hudX, &hudY);
    return hudX > MAP_WINDOW_LEFT && hudX < MAP_WINDOW_RIGHT && hudY > MAP_WINDOW_TOP && hudY < MAP_WINDOW_BOTTOM;
}

void SetDebugEvent(int phase, float x, float y)
{
    s_debugEvent = true;
    s_debugPhase = phase;
    PanelToHud(x, y, &s_debugX, &s_debugY);
}

void MoveMap(float fromX, float fromY, float toX, float toY)
{
    float hudFromX, hudFromY, hudToX, hudToY;
    PanelToMap(fromX, fromY, &hudFromX, &hudFromY);
    PanelToMap(toX, toY, &hudToX, &hudToY);
    s_panX += hudToX - hudFromX;
    s_panY += hudToY - hudFromY;
    s_mapGesture = true;
}

void StartPinch(const int *x, const int *y)
{
    const float dx = (float)(x[1] - x[0]);
    const float dy = (float)(y[1] - y[0]);
    s_lastX      = (x[0] + x[1]) * 0.5f;
    s_lastY      = (y[0] + y[1]) * 0.5f;
    s_lastSpread = sqrtf(dx * dx + dy * dy);
    SetGesture(GESTURE_PINCH);
}

void UpdatePinch(const int *x, const int *y)
{
    const float oldX = s_lastX, oldY = s_lastY, oldSpread = s_lastSpread;
    StartPinch(x, y);
    MoveMap(oldX, oldY, s_lastX, s_lastY);
    if (oldSpread > kPinchMinSpread && s_lastSpread > kPinchMinSpread)
        s_zoom = s_lastSpread / oldSpread;
    PanelToMap(s_lastX, s_lastY, &s_zoomX, &s_zoomY);
}

void UpdateFrontend(int count, const int *x, const int *y, bool down, float distance, bool *left, bool *right)
{
    const DWORD heldMs = GetTickCount() - s_startMs;

    switch (s_gesture)
    {
    case GESTURE_PRESS:
        if (!down)
        {
            // on the map itself a tap only moves the cross-hair
            SetGesture(s_onMap && IsInMapWindow(s_startX, s_startY) ? GESTURE_NONE : GESTURE_CLICK);
            break;
        }
        SetPointer(s_startX, s_startY);
        if (s_onMap)
        {
            if (count >= 2)
                StartPinch(x, y);
            else if (distance > kSlop)
            {
                MoveMap(s_startX, s_startY, (float)x[0], (float)y[0]);
                SetPointer((float)x[0], (float)y[0]);
                SetGesture(GESTURE_PAN);
            }
            else if (heldMs >= kWaypointHoldMs && s_frames >= kPointerFrames)
            {
                *right = IsInMapWindow(s_startX, s_startY);
                SetGesture(GESTURE_IGNORE);
            }
        }
        else if (count >= 2)
            SetGesture(GESTURE_IGNORE);
        else if (distance > kSlop && fabsf(y[0] - s_startY) > fabsf(x[0] - s_startX))
            SetGesture(GESTURE_TRACK);
        else if ((distance > kSlop || heldMs >= kSliderHoldMs) && s_frames >= kPointerFrames)
        {
            *left = true;
            SetGesture(GESTURE_HOLD);
        }
        break;

    case GESTURE_HOLD:
        if (distance > kSlop)
            s_moved = true;
        if (down && count == 1)
        {
            *left = true;
            SetPointer((float)x[0], s_startY);
        }
        else if (s_moved || count >= 2)
        {
            *left = true;
            SetGesture(GESTURE_CANCEL);
        }
        else
            SetGesture(GESTURE_NONE);  // the button comes up here: the click
        break;

    case GESTURE_TRACK:
        if (!down)
            SetGesture(GESTURE_NONE);
        else if (count >= 2)
            SetGesture(GESTURE_IGNORE);
        else
            SetPointer((float)x[0], (float)y[0]);
        break;

    case GESTURE_PAN:
        if (!down)
            SetGesture(GESTURE_NONE);
        else if (count >= 2)
            StartPinch(x, y);
        else
        {
            MoveMap(s_lastX, s_lastY, (float)x[0], (float)y[0]);
            SetPointer((float)x[0], (float)y[0]);
        }
        break;

    case GESTURE_PINCH:
        if (count >= 2)
            UpdatePinch(x, y);
        else
            SetGesture(GESTURE_IGNORE);  // the finger left isn't where the map was held
        break;

    default:
        break;
    }
}

void UpdateDebugMenu(int count, const int *x, const int *y, bool down)
{
    if (s_gesture != GESTURE_DEBUG)
        return;
    if (!down)
    {
        SetDebugEvent(CARLNX_TOUCH_END, s_lastX, s_lastY);
        SetGesture(GESTURE_NONE);
    }
    else if (count >= 2)
    {
        SetDebugEvent(CARLNX_TOUCH_CANCEL, s_lastX, s_lastY);
        SetGesture(GESTURE_IGNORE);
    }
    else
        SetDebugEvent(CARLNX_TOUCH_MOVE, (float)x[0], (float)y[0]);
}

}  // namespace

void CarlNXTouchUpdate()
{
    s_debugEvent = false;
    s_mapGesture = false;
    s_panX = s_panY = 0.0f;
    s_zoom = 1.0f;

    const Context context = GetContext();
    if (context != s_context)
    {
        s_context   = context;
        s_pointing  = false;
        s_mapFrames = 0;
        SetGesture(GESTURE_IGNORE);
    }
    if (context == CONTEXT_NONE)
        return;

    const bool onMap = s_mapFrames > 0;
    if (s_mapFrames > 0)
        s_mapFrames--;

    bool left = false, right = false;
    int ids[2], x[2], y[2];
    const int count = PortSwitchTouchPoll(ids, x, y, 2);

    s_frames++;
    s_stepFrames++;

    switch (s_gesture)
    {
    case GESTURE_IGNORE:
        if (count == 0)
            SetGesture(GESTURE_NONE);
        break;

    case GESTURE_CLICK:
        if (s_frames < kPointerFrames)
        {
            SetPointer(s_startX, s_startY);
            s_stepFrames = 0;
        }
        else if (s_stepFrames <= 1)
            left = true;
        else
            SetGesture(GESTURE_IGNORE);
        break;

    case GESTURE_CANCEL:
        // above the options, and there for long enough that UserInput has nothing under the pointer
        SetPointer(s_startX, 0.0f);
        if (s_stepFrames < kPointerFrames)
            left = true;
        else
            SetGesture(GESTURE_IGNORE);
        break;

    case GESTURE_NONE:
        if (count == 0)
            break;
        if (context == CONTEXT_MOVIE)
        {
            left = true;
            SetGesture(GESTURE_IGNORE);
            break;
        }
        s_frames   = 0;
        s_startMs  = GetTickCount();
        s_fingerId = ids[0];
        s_startX   = s_lastX = (float)x[0];
        s_startY   = s_lastY = (float)y[0];
        s_moved    = false;
        s_onMap    = onMap;
        if (context == CONTEXT_DEBUG_MENU)
        {
            SetDebugEvent(CARLNX_TOUCH_BEGIN, s_startX, s_startY);
            SetGesture(GESTURE_DEBUG);
        }
        else
        {
            SetPointer(s_startX, s_startY);
            SetGesture(GESTURE_PRESS);
        }
        break;

    default:
    {
        // another finger in the first one's place is that one's lift
        const bool down = count > 0 && (count >= 2 || ids[0] == s_fingerId);
        const float dx = down ? x[0] - s_startX : s_lastX - s_startX;
        const float dy = down ? y[0] - s_startY : s_lastY - s_startY;
        const Gesture before = s_gesture;
        if (context == CONTEXT_DEBUG_MENU)
            UpdateDebugMenu(count, x, y, down);
        else
            UpdateFrontend(count, x, y, down, sqrtf(dx * dx + dy * dy), &left, &right);
        // a pinch keeps its own middle here
        if (down && count == 1 && before != GESTURE_PINCH)
        {
            s_lastX = (float)x[0];
            s_lastY = (float)y[0];
        }
        break;
    }
    }

    if (left)
        CPad::NewMouseControllerState.m_bLeftButton = true;
    if (right)
        CPad::NewMouseControllerState.m_bRightButton = true;
}

bool CarlNXTouchTakeDebugEvent(int *phase, float *x, float *y)
{
    if (!s_debugEvent)
        return false;
    s_debugEvent = false;
    *phase = s_debugPhase;
    *x = s_debugX;
    *y = s_debugY;
    return true;
}

bool CarlNXTouchTakeMapGesture(float *dx, float *dy, float *zoom, float *cx, float *cy)
{
    s_mapFrames = 2;
    if (!s_mapGesture)
        return false;
    s_mapGesture = false;
    *dx = s_panX;
    *dy = s_panY;
    *zoom = s_zoom;
    *cx = s_zoomX;
    *cy = s_zoomY;
    return true;
}

bool CarlNXTouchIsPointing()
{
    return s_pointing;
}

#endif  // __SWITCH__
