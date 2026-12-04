/*
 * pic.h: definitions for device-independent picture package
 *
 * Paul Heckbert, ph@miro.berkeley.edu	Sept 1988
 *
 * Copyright (c) 1989  Paul S. Heckbert
 * This source may be used for peaceful, nonprofit purposes only, unless
 * under licence from the author. This notice should remain in the source.
 */

/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005, as linked into the CoD2 light/material converters) - dependency
 * source reconstruction.  Base text: Paul Heckbert's zoom 1.3 libpic/pic.h + pixel.h; NVIDIA made Pic an abstract class
 * (the procedure table became the virtual function table: 21 slots, the CRaw vtable of the 7.83 Compdcmp.obj) with float /
 * fpPixel row overloads, and dropped next_pic and the device list.
 */

#ifndef PIC_HDR
#define PIC_HDR

#include <dds/tPixel.h>

#include "window.h"

/* pixel data types (libpic/pixel.h) */
typedef unsigned char			Pixel1;
typedef struct {Pixel1 r, g, b;}	Pixel1_rgb;
typedef struct {Pixel1 r, g, b, a;}	Pixel1_rgba;
#define PIXEL1_MIN 0
#define PIXEL1_MAX 255

typedef short				Pixel2;
typedef struct {Pixel2 r, g, b;}	Pixel2_rgb;
typedef struct {Pixel2 r, g, b, a;}	Pixel2_rgba;
#define PIXEL2_MIN -32768
#define PIXEL2_MAX 32767

#define PIXEL_UNDEFINED -239	/* to flag undefined vbls in various places */

class Pic {		/* PICTURE */
public:
    Pic()		/* inline in the 7.83 header (??0Pic COMDAT of dxtlib.obj / fp.obj) */
    {
        type = 0;
    }

    virtual int open(char *name, char *mode) = 0;
    virtual void close() = 0;

    virtual char *get_name() = 0;
    virtual void clear(Pixel1 pv) = 0;
    virtual void clear_rgba(Pixel1 r, Pixel1 g, Pixel1 b, Pixel1 a) = 0;

    virtual void set_nchan(int nchan) = 0;
    virtual void set_box(int ox, int oy, int dx, int dy) = 0;
    virtual void write_pixel(int x, int y, Pixel1 v) = 0;
    virtual void write_pixel_rgba(int x, int y, Pixel1 r, Pixel1 g, Pixel1 b, Pixel1 a) = 0;
    virtual void write_row(int y, int x0, int nx, Pixel1 *buf) = 0;
    virtual void write_row(int y, int x0, int nx, float *buf) = 0;
    virtual void write_row_rgba(int y, int x0, int nx, Pixel1_rgba *buf) = 0;
    virtual void write_row_rgba(int y, int x0, int nx, fpPixel *buf) = 0;

    virtual int get_nchan() = 0;
    virtual void get_box(int *ox, int *oy, int *dx, int *dy) = 0;
    virtual Pixel1 read_pixel(int x, int y) = 0;
    virtual void read_pixel_rgba(int x, int y, Pixel1_rgba *pv) = 0;
    virtual void read_row(int y, int x0, int nx, Pixel1 *buf) = 0;
    virtual void read_row(int y, int x0, int nx, float *buf) = 0;
    virtual void read_row_rgba(int y, int x0, int nx, Pixel1_rgba *buf) = 0;
    virtual void read_row_rgba(int y, int x0, int nx, fpPixel *buf) = 0;

    int type;		/* channel type of the pixels: PIXEL1 or PIXEL4 (scanline.h) */
};

#define PIC_UNDEFINED PIXEL_UNDEFINED	/* used for unknown nchan */

Window *pic_get_window(Pic *p, Window *win);
void pic_set_window(Pic *p, Window *win);

#endif
