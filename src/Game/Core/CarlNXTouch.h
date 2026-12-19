// CarlNX (Switch port): the handheld touchscreen (v0.6.0), for the frontend's menus and map and the Debug Menu only.
// CarlNXTouch.cpp has the gestures; the panel itself is read by port/linux/platform/switch_boot.c.
#ifndef CARLNXTOUCH_H
#define CARLNXTOUCH_H

#ifdef __SWITCH__

// CarlNXDebugMenuOnTouch's phases
enum
{
    CARLNX_TOUCH_BEGIN = 0,
    CARLNX_TOUCH_MOVE,
    CARLNX_TOUCH_END,
    CARLNX_TOUCH_CANCEL
};

// CPad::UpdatePads calls it once a frame, straight after CPad::UpdateMouse: in the frontend it moves the menu's pointer
// and adds the left and right buttons to CPad::NewMouseControllerState
void CarlNXTouchUpdate();

// the Debug Menu's touch this frame, in HUD units (640 x 448). False: none
bool CarlNXTouchTakeDebugEvent(int *phase, float *x, float *y);

// the map screen calls it each frame it takes input, which is also how a new touch knows it's on the map. True while
// fingers move the map: by (dx, dy) and then by zoom around (cx, cy), in HUD units
bool CarlNXTouchTakeMapGesture(float *dx, float *dy, float *zoom, float *cx, float *cy);

// true when the frontend's pointer is where a finger put it
bool CarlNXTouchIsPointing();

#endif  // __SWITCH__
#endif  // CARLNXTOUCH_H
