// Switch-only in-memory JPEG decoder for embedded boot splash assets, using the port's C++ libjpeg-6b build.
// Strict -std=gnu++98, zero <switch.h> dependency, and all temporary decode buffers freed before game handoff.
#ifdef __SWITCH__

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "jpeglib.h"

#include "splash_nvidia_qr_data.h"
#ifdef CARLNX_EAX_WATERMARK
#include "splash_eax_data.h"
#endif

extern "C" void PortSwitchLogError(const char *format, ...);

namespace {

struct SwitchJpegErrorMgr
{
    jpeg_error_mgr pub;
    jmp_buf escape;
    char msg[JMSG_LENGTH_MAX];
};

void SwitchJpegErrorExit(j_common_ptr cinfo)
{
    SwitchJpegErrorMgr *err = (SwitchJpegErrorMgr *)cinfo->err;
    err->msg[0] = '\0';
    if (err->pub.format_message)
        err->pub.format_message(cinfo, err->msg);
    longjmp(err->escape, 1);
}

void SwitchJpegEmitMessage(j_common_ptr, int)
{
}

void MemInitSource(j_decompress_ptr)
{
}

boolean MemFillInputBuffer(j_decompress_ptr cinfo)
{
    static const JOCTET kEoi[2] = { 0xFF, JPEG_EOI };
    cinfo->src->next_input_byte = kEoi;
    cinfo->src->bytes_in_buffer = sizeof(kEoi);
    return TRUE;
}

void MemSkipInputData(j_decompress_ptr cinfo, long numBytes)
{
    if (numBytes <= 0)
        return;
    if ((size_t)numBytes >= cinfo->src->bytes_in_buffer) {
        cinfo->src->next_input_byte += cinfo->src->bytes_in_buffer;
        cinfo->src->bytes_in_buffer = 0;
    } else {
        cinfo->src->next_input_byte += (size_t)numBytes;
        cinfo->src->bytes_in_buffer -= (size_t)numBytes;
    }
}

void MemTermSource(j_decompress_ptr)
{
}

unsigned char *DecodeEmbeddedJpegRGBA(const unsigned char *jpegBytes, unsigned int jpegLen,
                                      int *outWidth, int *outHeight)
{
    if (!jpegBytes || jpegLen == 0 || !outWidth || !outHeight)
        return NULL;

    *outWidth = 0;
    *outHeight = 0;

    jpeg_decompress_struct cinfo;
    SwitchJpegErrorMgr jerr;
    jpeg_source_mgr srcMgr;
    unsigned char *rgba = NULL;
    unsigned char *rowBuf = NULL;

    memset(&cinfo, 0, sizeof(cinfo));
    jerr.msg[0] = '\0';
    cinfo.err = jpeg_std_error(&jerr.pub);
    jerr.pub.error_exit = SwitchJpegErrorExit;
    jerr.pub.emit_message = SwitchJpegEmitMessage;

    if (setjmp(jerr.escape) != 0) {
        jpeg_destroy_decompress(&cinfo);
        if (rowBuf)
            free(rowBuf);
        if (rgba)
            free(rgba);
        PortSwitchLogError("[Splash] Failed to decode embedded splash JPEG: %s", jerr.msg[0] ? jerr.msg : "unknown");
        return NULL;
    }

    jpeg_create_decompress(&cinfo);

    memset(&srcMgr, 0, sizeof(srcMgr));
    srcMgr.init_source = MemInitSource;
    srcMgr.fill_input_buffer = MemFillInputBuffer;
    srcMgr.skip_input_data = MemSkipInputData;
    srcMgr.resync_to_restart = jpeg_resync_to_restart;
    srcMgr.term_source = MemTermSource;
    srcMgr.next_input_byte = (const JOCTET *)jpegBytes;
    srcMgr.bytes_in_buffer = (size_t)jpegLen;
    cinfo.src = &srcMgr;

    if (jpeg_read_header(&cinfo, TRUE) != JPEG_HEADER_OK) {
        jpeg_destroy_decompress(&cinfo);
        return NULL;
    }

    cinfo.out_color_space = JCS_RGB;
    cinfo.dct_method = JDCT_FLOAT;

    if (!jpeg_start_decompress(&cinfo)) {
        jpeg_destroy_decompress(&cinfo);
        return NULL;
    }

    const int width = (int)cinfo.output_width;
    const int height = (int)cinfo.output_height;
    const int comps = (int)cinfo.output_components;
    if (width <= 0 || height <= 0 || (comps != 3 && comps != 4)) {
        jpeg_destroy_decompress(&cinfo);
        return NULL;
    }

    const size_t pixelCount = (size_t)width * (size_t)height;
    rgba = (unsigned char *)malloc(pixelCount * 4u);
    rowBuf = (unsigned char *)malloc((size_t)width * (size_t)comps);
    if (!rgba || !rowBuf) {
        if (rowBuf)
            free(rowBuf);
        if (rgba)
            free(rgba);
        jpeg_destroy_decompress(&cinfo);
        return NULL;
    }

    while (cinfo.output_scanline < cinfo.output_height) {
        const size_t y = (size_t)cinfo.output_scanline;
        JSAMPROW rowPtr = (JSAMPROW)rowBuf;
        if (jpeg_read_scanlines(&cinfo, &rowPtr, 1) != 1)
            break;
        unsigned char *dst = rgba + y * (size_t)width * 4u;
        const unsigned char *src = rowBuf;
        for (int x = 0; x < width; ++x) {
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
            dst[3] = 255u;
            dst += 4;
            src += comps;
        }
    }

    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);
    free(rowBuf);

    *outWidth = width;
    *outHeight = height;
    return rgba;
}

}  // namespace

extern "C" unsigned char *PortSwitchDecodeSplashRGBA(int splashId, int *outWidth, int *outHeight)
{
    if (splashId == 1) {
        return DecodeEmbeddedJpegRGBA(kSplashNvidiaQrJpeg, kSplashNvidiaQrJpeg_len, outWidth, outHeight);
    }
#ifdef CARLNX_EAX_WATERMARK
    if (splashId == 0) {
        return DecodeEmbeddedJpegRGBA(kSplashEaxJpeg, kSplashEaxJpeg_len, outWidth, outHeight);
    }
#endif
    return NULL;
}

extern "C" void PortSwitchFreeSplashRGBA(unsigned char *pixels)
{
    if (pixels)
        free(pixels);
}

#endif
