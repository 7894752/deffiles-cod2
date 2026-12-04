/*
 * NVIDIA nvDXT library (pre-release 7.8x, June 2005, as linked into the CoD2 light/material converters) - dependency
 * source reconstruction of zoom_image.obj: the picture glue of the zoom package.  pic_get_window / pic_set_window are
 * Paul Heckbert's libpic window helpers on NVIDIA's abstract Pic class (pic.h).  The CRaw image class of the 7.83 object
 * is not part of this file yet.
 */

#include "simple.h"
#include "pic.h"

/*
 * pic_get_window: get the window of picture p (allocate one if win is NULL)
 */
Window *pic_get_window(Pic *p, Window *win)
{
    int nx, ny;

    if (!win) ALLOC(win, Window, 1);
    p->get_box(&win->x0, &win->y0, &nx, &ny);
    win->x1 = win->x0+nx-1;
    win->y1 = win->y0+ny-1;
    return win;
}

/*
 * pic_set_window: set the window of picture p
 */
void pic_set_window(Pic *p, Window *win)
{
    p->set_box(win->x0, win->y0, win->x1-win->x0+1, win->y1-win->y0+1);
}
