// ldimage.c -- the movie player's DMA tags and GS packets that load a frame into video memory (from Sony's sample code)

#include "common.h"
#include "maths/inc/vecmat.h"

static void setLoadImageTagsYX(u_int *tags, void *image, int skip, int x, int y, int width, int height);
static void setDMAscTag(u_int *p, u_int spr, void *addr, u_int irq, u_int id, u_int pce, u_int qwc);
static void setGIFtag(u_int *p, u_long regs, u_int nreg, u_int flg, u_int prim, u_int pre, u_int eop, u_int nloop);
static void setBITBLTBUF(u_int *p, u_int dbp, u_int dbw, u_int dpsm);
static void setTRXPOS(u_int *p, u_int dir, u_int dsax, u_int dsay);
static void setTRXREG(u_int *p, u_int rrw, u_int rrh);
static void setTRXDIR(u_int *p, u_int xdir);

/*
================
setLoadImageTags
================
*/
void setLoadImageTags(u_int *tags, void *image, int x, int y, int width, int height)
{
    setLoadImageTagsYX(tags, image, 1024, x, y, width, height);
}

/*
================
setLoadImageTagsTile
================
*/
void setLoadImageTagsTile(u_int *tags, void *image, int x, int y, int width, int height)
{
    setLoadImageTagsYX(tags, image, 0, x, y, width, height);
}

/*
================
setLoadImageTagsYX
================
*/
static void setLoadImageTagsYX(u_int *tags, void *image, int skip, int x, int y, int width, int height)
{
    u_int *p;
    u_int dbp;
    u_int dbw;
    u_int dpsm;
    u_int dir;
    u_int dsax;
    u_int dsay;
    u_int rrw;
    u_int rrh;
    u_int xdir;
    int mbx;
    int mby;
    int i;

    mbx = width >> 4;
    mby = height >> 4;

    dbp = XGetInteger(X_INTEGER_FBPOS) * 32;
    dbw = 10;
    dpsm = 0;

    dir = 0;
    dsax = x;
    dsay = y;

    rrw = 16;
    rrh = mby * 16;

    xdir = 0;
    skip *= mby;

    p = (u_int *) (((int) tags & 0xFFFFFFF) | 0x20000000);
    setDMAscTag(p, 0, NULL, 0, 1, 0, 3);

    p += 4;
    setGIFtag(p, 14, 1, 0, 0, 0, 0, 2);
    p += 4;
    setBITBLTBUF(p, dbp, dbw, dpsm);
    p += 4;

    setTRXREG(p, rrw, rrh);
    p += 4;

    for (i = 0; i < mbx; i++) {
        int eop = i == mbx - 1;

        setDMAscTag(p, 0, NULL, 0, 1, 0, 4);

        p += 4;
        setGIFtag(p, 14, 1, 0, 0, 0, 0, 2);
        p += 4;
        setTRXPOS(p, dir, i * 16 + dsax, dsay);
        p += 4;
        setTRXDIR(p, xdir);
        p += 4;

        setGIFtag(p, 0, 0, 2, 0, 0, eop, mby * 64);
        p += 4;

        setDMAscTag(p, 0, (void *) ((int) image & 0xFFFFFFF), 0, 3, 0, mby * 64);

        p += 4;
        image = (void *) (image + skip);
    }

    setDMAscTag(p, 0, NULL, 0, 7, 0, 0);

    p += 4;
}

/*
================
setDMAscTag
================
*/
static void setDMAscTag(u_int *p, u_int spr, void *addr, u_int irq, u_int id, u_int pce, u_int qwc)
{
    u_long *val = (u_long *) p;

    *val = ((long) spr << 63) | ((long) (unsigned int) ((int) addr & 0xFFFFFFF0) << 32) | ((long) irq << 31)
            | ((long) id << 28) | ((long) pce << 26) | qwc;
}

/*
================
setGIFtag
================
*/
static void setGIFtag(u_int *p, u_long regs, u_int nreg, u_int flg, u_int prim, u_int pre, u_int eop, u_int nloop)
{
    *p = (eop << 15) | nloop;
    p[1] = (pre << 14) | (prim << 15) | (flg << 26) | (nreg << 28);
    p[2] = regs & 0xFFFFFFFF;
    p[3] = (int) (regs >> 32);
}

/*
================
setGIFad
================
*/
static void setGIFad(u_int *p, u_int reg, u_long value)
{
    *p = value & 0xFFFFFFFF;
    p[1] = (int) (value >> 32);
    p[2] = reg;
    p[3] = 0;
}

/*
================
setBITBLTBUF
================
*/
static void setBITBLTBUF(u_int *p, u_int dbp, u_int dbw, u_int dpsm)
{
    u_long val = ((long) dpsm << 56) | ((long) dbw << 48) | ((long) dbp << 32);

    setGIFad(p, 80, val);
}

/*
================
setTRXPOS
================
*/
static void setTRXPOS(u_int *p, u_int dir, u_int dsax, u_int dsay)
{
    u_long val = ((long) dir << 59) | ((long) dsay << 48) | ((long) dsax << 32);

    setGIFad(p, 81, val);
}

/*
================
setTRXREG
================
*/
static void setTRXREG(u_int *p, u_int rrw, u_int rrh)
{
    u_long val = ((long) rrh << 32) | rrw;

    setGIFad(p, 82, val);
}

/*
================
setTRXDIR
================
*/
static void setTRXDIR(u_int *p, u_int xdir)
{
    setGIFad(p, 83, xdir);
}

/*
================
loadImage
================
*/
void loadImage(u_int *tags)
{
    *(volatile int *) 0x1000A030 = (int) tags & 0xFFFFFFF;
    *(volatile int *) 0x1000A020 = 0;
    *(volatile int *) 0x1000A000 = 261;
}
