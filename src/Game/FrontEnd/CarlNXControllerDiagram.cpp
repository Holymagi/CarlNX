// CarlNX (Switch port) v0.9.0: the Controller Setup screen's diagram. Only the two controllers' pictures are embedded
// (port/linux/platform/switch_controller_sprites.cpp); the lines and the labels are drawn here, so that they follow the
// controller, the preset and the screen's size.
#ifdef __SWITCH__

#include "CarlNXControllerDiagram.h"

#include <rwcore.h>
#include <string.h>

#include "Frontend.h"
#include "../Core/dma.h"
#include "../Maths/Rect.h"
#include "../Renderer/font.h"
#include "../Renderer/sprite2d.h"
#include "../skeleton/skeleton.h"

extern "C" {
int CarlNXGetSwitchControlLayout(void);          // ControllerConfig.cpp
int CarlNXButtonMapIsCustom(int layout);         // ControllerConfig.cpp
int CarlNXSwitchShowsProController(void);        // osw_linux.cpp
int PortSwitchDecodeControllerSprite(int proController, unsigned char *pixels, int stride, int width, int height);
}

namespace {

// Heights and places below are in units: 1/448 of the screen's height, across as well as down. The picture and the text
// keep their shape that way whatever the menu's WIDESCREEN is, which only spreads the menu's own rows
const float kSpriteTop      = 233.0f;  // on the screen
const float kSpriteHeight   = 98.3f;   // the Joy-Con picture's own 158 pixels at 720p
const float kTopRow         = -16.0f;  // rows' centres, from the picture's top
const float kBottomRow      = 108.0f;
const float kNoteRow        = 122.0f;
const float kLabelGap       = 38.0f;   // from the picture's side to the side labels
const float kTurnGap        = 9.0f;    // from the last corner to a top or bottom label
const float kScreenMargin   = 18.0f;
const float kTextScaleX     = 0.36f;
const float kTextScaleY     = 0.80f;
const float kTextCentre     = 10.5f;   // from a line of text's y to its icons' middle, at scale 1
const float kNoteScale      = 0.75f;   // of the labels'

// both pictures in one texture, a power of two each way, the second below the first
const int kAtlasSize = 512;
const int kAtlasGap  = 4;

struct SpriteInfo
{
    int width, height;
    int atlasY;
};

const SpriteInfo kSprites[2] = {
    {360, 158, 0},
    {260, 188, 158 + kAtlasGap},
};

enum Button
{
    BUTTON_ZL,
    BUTTON_L,
    BUTTON_MINUS,
    BUTTON_STICK_L,
    BUTTON_DPAD,
    BUTTON_ZR,
    BUTTON_R,
    BUTTON_PLUS,
    BUTTON_X,
    BUTTON_Y,
    BUTTON_A,
    BUTTON_B,
    BUTTON_STICK_R,
    NUM_BUTTONS
};

// font.cpp's prompt icons
const char *const kIcons[NUM_BUTTONS] = {"~m~", "~k~", "~-~", "~(~", "~=~", "~v~", "~j~",
                                         "~+~", "~t~", "~q~", "~x~", "~o~", "~)~"};

// What InitDefaultControlConfigJoyPad (ControllerConfig.cpp) gives each button, on foot / in a vehicle: MODERN, then
// PS2 CLASSIC. A change there has to be made here too
const char *const kLabels[2][NUM_BUTTONS] = {
    {
        "Aim / Brake & Rev",
        "Prev Wpn / Look L",
        "Change Camera",
        "Move / Steer (L3: Horn)",
        "Radio / Group / Talk",
        "Shoot / Accelerate",
        "Next Wpn / Look R",
        "Pause Menu",
        "Crouch / Sec. Fire",
        "Enter / Exit",
        "Jump / Handbrake",
        "Sprint / Veh. Fire",
        "Camera (R3: Back/Sub)",
    },
    {
        "Prev Wpn / Look L",
        "Action / Sec. Fire",
        "Change Camera",
        "Move / Steer (L3: Crouch/Horn)",
        "Radio / Group / Talk",
        "Next Wpn / Look R",
        "Aim / Handbrake",
        "Pause Menu",
        "Enter / Exit",
        "Jump / Brake & Rev",
        "Shoot / Veh. Fire",
        "Sprint / Accelerate",
        "Camera (R3: Back/Sub)",
    },
};

enum Route
{
    ROUTE_LEFT,          // across to a column beside the picture, along it to the label's row, and out
    ROUTE_RIGHT,
    ROUTE_TOP_LEFT,      // up from the button, and across above the picture
    ROUTE_TOP_RIGHT,
    ROUTE_BOTTOM_LEFT,   // across to a column over the picture, down it, and across below the picture
    ROUTE_BOTTOM_RIGHT
};

struct Callout
{
    float u, v;    // the button's middle, in the picture's width and height
    Route route;
    float row;     // ROUTE_LEFT and ROUTE_RIGHT: the label's row, from the picture's top
    float column;  // those: the column, from the picture's side; ROUTE_BOTTOM_*: the column, in the picture's width
};

// No two lines of a side cross: below their buttons, the rows further down take the columns nearer the picture
const Callout kCallouts[2][NUM_BUTTONS] = {
    // the console with its Joy-Con
    {
        {0.054f, 0.025f, ROUTE_LEFT, 0.0f, 14.0f},
        {0.018f, 0.088f, ROUTE_LEFT, 16.0f, 26.0f},
        {0.119f, 0.108f, ROUTE_TOP_LEFT, 0.0f, 0.0f},
        {0.075f, 0.263f, ROUTE_LEFT, 38.0f, 20.0f},
        {0.042f, 0.539f, ROUTE_LEFT, 60.0f, 14.0f},
        {0.945f, 0.025f, ROUTE_RIGHT, 0.0f, 14.0f},
        {0.982f, 0.088f, ROUTE_RIGHT, 16.0f, 32.0f},
        {0.880f, 0.108f, ROUTE_TOP_RIGHT, 0.0f, 0.0f},
        {0.924f, 0.187f, ROUTE_RIGHT, 32.0f, 26.0f},
        {0.890f, 0.263f, ROUTE_BOTTOM_LEFT, 0.0f, 0.846f},
        {0.958f, 0.263f, ROUTE_RIGHT, 48.0f, 20.0f},
        {0.924f, 0.339f, ROUTE_RIGHT, 64.0f, 14.0f},
        {0.924f, 0.540f, ROUTE_RIGHT, 80.0f, 8.0f},
    },
    // the Pro Controller
    {
        {0.220f, 0.025f, ROUTE_LEFT, 0.0f, 14.0f},
        {0.180f, 0.088f, ROUTE_LEFT, 16.0f, 26.0f},
        {0.372f, 0.194f, ROUTE_TOP_LEFT, 0.0f, 0.0f},
        {0.215f, 0.305f, ROUTE_LEFT, 38.0f, 20.0f},
        {0.342f, 0.511f, ROUTE_LEFT, 60.0f, 14.0f},
        {0.780f, 0.025f, ROUTE_RIGHT, 0.0f, 14.0f},
        {0.820f, 0.088f, ROUTE_RIGHT, 16.0f, 32.0f},
        {0.627f, 0.194f, ROUTE_TOP_RIGHT, 0.0f, 0.0f},
        {0.774f, 0.206f, ROUTE_RIGHT, 32.0f, 26.0f},
        {0.696f, 0.306f, ROUTE_BOTTOM_RIGHT, 0.0f, 0.727f},
        {0.852f, 0.305f, ROUTE_RIGHT, 48.0f, 20.0f},
        {0.774f, 0.406f, ROUTE_RIGHT, 64.0f, 14.0f},
        {0.636f, 0.511f, ROUTE_BOTTOM_LEFT, 0.0f, 0.636f},
    },
};

// A pointer, not a CSprite2d: one of those would delete its texture at exit, after RenderWare has gone
RwTexture *s_pTexture = NULL;
bool       s_bTried   = false;  // since the last unload: a texture that can't be made isn't tried every frame

void EnsureTexture()
{
    if (s_bTried)
        return;
    s_bTried = true;

    RwImage *pImage = RwImageCreate(kAtlasSize, kAtlasSize, 32);
    if (!pImage)
        return;
    if (!RwImageAllocatePixels(pImage))
    {
        RwImageDestroy(pImage);
        return;
    }
    memset(pImage->cpPixels, 0, pImage->stride * kAtlasSize);

    bool bDecoded = true;
    for (int i = 0; i < 2; i++)
    {
        if (!PortSwitchDecodeControllerSprite(i, pImage->cpPixels + kSprites[i].atlasY * pImage->stride,
                                              pImage->stride, kSprites[i].width, kSprites[i].height))
            bDecoded = false;
    }

    if (bDecoded)
    {
        RwInt32 Width = 0, Height = 0, Depth = 0, Flags = 0;
        RwImageFindRasterFormat(pImage, rwRASTERTYPETEXTURE, &Width, &Height, &Depth, &Flags);
        RwRaster *pRaster = RwRasterCreate(Width, Height, Depth, Flags);
        if (pRaster)
        {
            RwRasterSetFromImage(pRaster, pImage);
            s_pTexture = RwTextureCreate(pRaster);
            if (s_pTexture)
            {
                RwTextureSetFilterMode(s_pTexture, rwFILTERLINEAR);
                RwTextureSetAddressing(s_pTexture, rwTEXTUREADDRESSCLAMP);
            }
            else
                RwRasterDestroy(pRaster);
        }
    }
    RwImageDestroy(pImage);
}

float Round(float x)
{
    return (float)(int)(x + 0.5f);
}

struct Point
{
    float x, y;
};

struct Line
{
    Point points[4];
    int   numPoints;
};

// a line's straight parts, each a rectangle, wider by border on every side
void DrawLine(const Line &line, float thickness, float border, const CRGBA &colour)
{
    const float half = thickness * 0.5f + border;
    for (int i = 0; i + 1 < line.numPoints; i++)
    {
        const Point &a = line.points[i];
        const Point &b = line.points[i + 1];
        const float left   = a.x < b.x ? a.x : b.x;
        const float right  = a.x < b.x ? b.x : a.x;
        const float top    = a.y < b.y ? a.y : b.y;
        const float bottom = a.y < b.y ? b.y : a.y;
        CSprite2d::DrawRect(CRect(left - half, top - half, right + half, bottom + half), colour);
    }
}

void DrawDot(const Point &centre, float size, const CRGBA &colour)
{
    const float half = size * 0.5f;
    CSprite2d::DrawRect(CRect(centre.x - half, centre.y - half, centre.x + half, centre.y + half), colour);
}

bool IsRightLabel(Route route)
{
    return route == ROUTE_RIGHT || route == ROUTE_TOP_RIGHT || route == ROUTE_BOTTOM_RIGHT;
}

// a label with its button's icon at the end nearer the picture
void MakeLabel(char *out, int layout, int button, Route route)
{
    out[0] = '\0';
    if (IsRightLabel(route))
    {
        strcat(out, kIcons[button]);
        strcat(out, " ");
        strcat(out, kLabels[layout][button]);
    }
    else
    {
        strcat(out, kLabels[layout][button]);
        strcat(out, " ");
        strcat(out, kIcons[button]);
    }
}

}  // namespace

void CarlNXUnloadControllerDiagram()
{
    if (s_pTexture)
    {
        RwTextureDestroy(s_pTexture);  // and its raster
        s_pTexture = NULL;
    }
    s_bTried = false;
}

void CarlNXDrawControllerDiagram()
{
    EnsureTexture();
    if (!s_pTexture)
        return;

    const int controller     = CarlNXSwitchShowsProController() ? 1 : 0;
    const int layout         = CarlNXGetSwitchControlLayout() != 0 ? 1 : 0;
    const SpriteInfo &sprite = kSprites[controller];
    const Callout *callouts  = kCallouts[controller];

    // whole pixels, so that the lines are as thick as each other and the picture is sharp at its own size
    const float unit   = (float)RsGlobal.screenHeight / DEFAULT_HUD_HEIGHT;
    const float height = Round(kSpriteHeight * unit);
    const float width  = Round(height * sprite.width / sprite.height);
    const float left   = Round(((float)RsGlobal.screenWidth - width) * 0.5f);
    const float top    = Round(kSpriteTop * unit);

    const float u1 = (float)sprite.width / kAtlasSize;
    const float v0 = (float)sprite.atlasY / kAtlasSize;
    const float v1 = (float)(sprite.atlasY + sprite.height) / kAtlasSize;

    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    CSprite2d picture;
    picture.mpTexture = s_pTexture;
    picture.Draw(CRect(left, top, left + width, top + height), CRGBA(255, 255, 255, 255), 0.0f, v0, u1, v0, 0.0f, v1,
                 u1, v1);
    picture.mpTexture = NULL;  // ~CSprite2d deletes what it has

    // the lines
    Line  lines[NUM_BUTTONS];
    Point labels[NUM_BUTTONS];  // the end nearer the picture, and the row's middle
    for (int i = 0; i < NUM_BUTTONS; i++)
    {
        const Callout &callout = callouts[i];
        const Point button     = {Round(left + callout.u * width), Round(top + callout.v * height)};
        const float side       = IsRightLabel(callout.route) ? 1.0f : -1.0f;
        float column = button.x;
        float row    = 0.0f;
        float end    = 0.0f;

        switch (callout.route)
        {
        case ROUTE_LEFT:
        case ROUTE_RIGHT:
        {
            const float edge = callout.route == ROUTE_RIGHT ? left + width : left;
            column = Round(edge + side * callout.column * unit);
            row    = Round(top + callout.row * unit);
            end    = Round(edge + side * kLabelGap * unit);
            break;
        }
        case ROUTE_TOP_LEFT:
        case ROUTE_TOP_RIGHT:
            row = Round(top + kTopRow * unit);
            end = Round(column + side * kTurnGap * unit);
            break;
        case ROUTE_BOTTOM_LEFT:
        case ROUTE_BOTTOM_RIGHT:
            column = Round(left + callout.column * width);
            row    = Round(top + kBottomRow * unit);
            end    = Round(column + side * kTurnGap * unit);
            break;
        }

        const Point corner1 = {column, button.y};
        const Point corner2 = {column, row};
        const Point last    = {end, row};
        lines[i].points[0]  = button;
        lines[i].points[1]  = corner1;
        lines[i].points[2]  = corner2;
        lines[i].points[3]  = last;
        lines[i].numPoints  = 4;
        labels[i].x         = end + side * 3.0f * unit;
        labels[i].y         = row;
    }

    const float pixel     = Round(0.65f * unit);  // 1 at 720p, 2 at 1080p
    const float thickness = pixel * 2.0f;
    const CRGBA black(0, 0, 0, 255);
    const CRGBA white(225, 225, 225, 255);
    // every line's border first: it goes over no other line
    for (int i = 0; i < NUM_BUTTONS; i++)
        DrawLine(lines[i], thickness, pixel, black);
    for (int i = 0; i < NUM_BUTTONS; i++)
        DrawLine(lines[i], thickness, 0.0f, white);
    for (int i = 0; i < NUM_BUTTONS; i++)
    {
        DrawDot(lines[i].points[0], pixel * 8.0f, black);
        DrawDot(lines[i].points[0], pixel * 6.0f, CRGBA(172, 203, 241, 255));
    }

    // the labels
    const float fitX = (float)RsGlobal.screenHeight * (4.0f / 3.0f) / DEFAULT_HUD_WIDTH;  // the 4:3 screen's scale
    float scaleX       = kTextScaleX * fitX;
    const float scaleY = kTextScaleY * unit;
    char text[64];

    CFont::SetBackground(false, false);
    CFont::SetProportional(true);
    CFont::SetJustify(false);
    CFont::SetOrientation(FO_LEFT);
    CFont::SetWrapx((float)RsGlobal.screenWidth * 2.0f);  // never wrapped: they're made to fit below
    CFont::SetFontStyle(FO_FONT_STYLE_STANDARD);
    CFont::SetEdge(1);
    CFont::SetDropColor(CRGBA(0, 0, 0, 255));
    CFont::SetColor(CRGBA(225, 225, 225, 255));

    // one scale for all of them, the largest that leaves the longest its place
    CFont::SetScale(scaleX, scaleY);
    float shrink = 1.0f;
    for (int i = 0; i < NUM_BUTTONS; i++)
    {
        const Route route = callouts[i].route;
        MakeLabel(text, layout, i, route);
        const float room = IsRightLabel(route) ? RsGlobal.screenWidth - kScreenMargin * unit - labels[i].x
                                               : labels[i].x - kScreenMargin * unit;
        const float iconWidth = scaleY * 17.0f + 1.0f;  // GetStringWidth's: the icons take their size from the height
        const float textWidth = CFont::GetStringWidth(text, true, false) - iconWidth;
        if (textWidth > room - iconWidth && (room - iconWidth) / textWidth < shrink)
            shrink = (room - iconWidth) / textWidth;
    }
    scaleX *= shrink;
    CFont::SetScale(scaleX, scaleY);

    for (int i = 0; i < NUM_BUTTONS; i++)
    {
        const Route route = callouts[i].route;
        MakeLabel(text, layout, i, route);
        float x = labels[i].x;
        if (!IsRightLabel(route))
            x -= CFont::GetStringWidth(text, true, false);
        CFont::PrintString(x, labels[i].y - kTextCentre * scaleY, text);
    }

    if (CarlNXButtonMapIsCustom(layout))
    {
        strcpy(text, "CUSTOM REMAP ACTIVE - PRESET SHOWN");
        CFont::SetScale(kTextScaleX * fitX * kNoteScale, scaleY * kNoteScale);
        CFont::SetColor(CRGBA(172, 203, 241, 255));
        const float x = ((float)RsGlobal.screenWidth - CFont::GetStringWidth(text, true, false)) * 0.5f;
        CFont::PrintString(x, top + kNoteRow * unit - kTextCentre * scaleY * kNoteScale, text);
    }
    CFont::SetEdge(0);
}

#endif
