// CarlNX v0.9.0: the Controller Setup screen's two pictures (assets/controller_setup/*.png, embedded by
// tools/embed_splash.py), decoded with the port's own libpng 1.0.12. CarlNXControllerDiagram.cpp makes the texture.
// Strict -std=gnu++98 and no <switch.h>.
#ifdef __SWITCH__

#include <setjmp.h>
#include <stdlib.h>
#include <string.h>

#include "png.h"

#include "controller_handheld_png.h"
#include "controller_pro_png.h"

extern "C" void PortSwitchLogError(const char *format, ...);

namespace {

struct PngSource
{
    const unsigned char *data;
    unsigned int size;
    unsigned int pos;
};

void ReadPngBytes(png_structp png, png_bytep out, png_size_t length)
{
    PngSource *source = (PngSource *)png_get_io_ptr(png);
    if (length > source->size - source->pos)
        png_error(png, "the picture ends too soon");  // doesn't return
    memcpy(out, source->data + source->pos, length);
    source->pos += (unsigned int)length;
}

// libpng comes back to its setjmp by longjmp: nothing in here is changed after it but what the caller holds
bool DecodeRows(png_structp png, png_infop info, PngSource *source, unsigned char *pixels, int stride, int width,
                int height)
{
    if (setjmp(png->jmpbuf))
        return false;

    png_set_read_fn(png, source, ReadPngBytes);
    png_read_info(png, info);
    if ((int)png_get_image_width(png, info) != width || (int)png_get_image_height(png, info) != height ||
        png_get_bit_depth(png, info) != 8 || png_get_color_type(png, info) != PNG_COLOR_TYPE_RGB_ALPHA ||
        png_get_interlace_type(png, info) != PNG_INTERLACE_NONE)
        return false;
    for (int y = 0; y < height; y++)
        png_read_row(png, pixels + y * stride, NULL);
    return true;
}

}  // namespace

// A controller's picture (0 the console with its Joy-Con, 1 the Pro Controller) as RGBA, into pixels: width x height,
// which have to be the picture's own. False, with the rows it got to written, if it can't be read
extern "C" int PortSwitchDecodeControllerSprite(int proController, unsigned char *pixels, int stride, int width,
                                                int height)
{
    PngSource source;
    source.data = proController ? kControllerProPng : kControllerHandheldPng;
    source.size = proController ? kControllerProPng_len : kControllerHandheldPng_len;
    source.pos  = 0;

    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    png_infop info  = png ? png_create_info_struct(png) : NULL;
    const bool ok   = info && DecodeRows(png, info, &source, pixels, stride, width, height);
    if (png)
        png_destroy_read_struct(&png, info ? &info : NULL, NULL);
    if (!ok)
        PortSwitchLogError("[Menu] Controller Setup: the %s picture couldn't be decoded",
                           proController ? "Pro Controller" : "Joy-Con");
    return ok ? 1 : 0;
}

#endif
