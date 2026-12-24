// library.h -- what the game uses of other people's libraries, and its assert macro
//
// Written by hand. The C library, zlib and the splines have recorded prototypes; Sony's and Logitech's functions don't, and no header of theirs was at
// hand. Those are written from general knowledge of the libraries, with the types of types.h. The calls confirm how many parameters there are and
// which are floats, nothing more. Add a function here when a new one turns up.

#ifndef HH_LIBRARY_H
#define HH_LIBRARY_H

#include "types.h"

#ifndef NULL
#define NULL 0
#endif

// The game's assert. The macro's own name isn't recorded; the function's is, and the text, file and line of all 1,570 asserts are in the executable.
//   exp    as the original wrote it, spaces and names included: its text is compared
//   line   the original's line, which the code contains. Our layout has other lines, so __LINE__ can't be used
// It ends in the instruction `break 1`, which stops the debugger there. It isn't a do { } while (0): that would leave two jumps in the code.
#define UASSERT(line, exp) \
    if (!(exp) && UAssert(#exp, __FILE__, line) == 1) { \
        __asm__("break 1"); \
    }
#define UASSERTTEXT(line, exp, text) \
    if (!(exp) && UAssertText(#exp, text, __FILE__, line) == 1) { \
        __asm__("break 1"); \
    }

// Macros with names of ours. The drafts write them for expressions that repeat a value, which nobody types twice.
// MIN and MAX compare with < or <= where the original does: see docs/idioms.md.
#define MIN(a, b) ((a) <= (b) ? (a) : (b))
#define MAX(a, b) ((a) >= (b) ? (a) : (b))
#define MAXF(a, b) ({ float __result; float __a = (a); float __b = (b); asm("max.s %0, %1, %2" : "=f" (__result) : "f" (__a), "f" (__b)); __result; })
#define MINF(a, b) ({ float __result; float __a = (a); float __b = (b); asm("min.s %0, %1, %2" : "=f" (__result) : "f" (__a), "f" (__b)); __result; })
#define ABS(x) ((x) > 0 ? (x) : -(x))
#define DEG2RAD(x) ((x) * 3.1415927f / 180.0f)
#define ONE_DEGREE (3.1415927f * (1.0f / 180.0f))    // one bit more than DEG2RAD(1.0f)
#define RAD2DEG(x) ((x) * 180.0f / 3.1415927f)

// The game's float.h isn't at hand. The largest float is read from the bytes of a string constant, which stands among the file's other short strings
#define FLT_MAX (*(float *) "\377\377\177\177")
#define FLT_MIN 1.175494351e-38f
#define FLT_EPSILON 1.192092896e-07f

// C library
int printf(const char *format, ...);
int sprintf(char *str, const char *format, ...);
// stdarg.h of the compiler (va-mips.h, for the EABI)
#define va_start(ap, last) \
    ((ap) = ((va_list) __builtin_next_arg(last) \
            - (__builtin_args_info(2) < 8 ? (8 - __builtin_args_info(2)) * 8 : 0)))
#define va_end(ap) ((void) 0)

int vsprintf(char *str, const char *format, va_list ap);
int sscanf(const char *str, const char *format, ...);
void *memcpy(void *dst, const void *src, size_t n);
void *memmove(void *dst, const void *src, size_t n);
void *memset(void *dst, int c, size_t n);
int memcmp(const void *a, const void *b, size_t n);
char *strcpy(char *dst, const char *src);
char *strncpy(char *dst, const char *src, size_t n);
char *strcat(char *dst, const char *src);
char *strchr(const char *s, int c);
char *strstr(const char *searchee, const char *lookfor);
char *strupr(char *a);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, size_t n);
int strcasecmp(const char *s1, const char *s2);
size_t strcspn(const char *s1, const char *s2);
size_t strlen(const char *s);
int atoi(const char *s);
int abs(int x);
int rand(void);
void srand(unsigned int seed);
void *malloc(size_t nbytes);
void free(void *aptr);
void qsort(void *a, size_t n, size_t es, int (*cmp)());
double floor(double x);
double log10(double x);
double pow(double x, double y);
double sqrt(double x);
float acosf(float x);
float asinf(float x);
float atanf(float x);
float atan2f(float y, float x);
float cosf(float x);
float fabsf(float x);
float floorf(float x);
float sinf(float x);
float sqrtf(float x);
float tanf(float x);

// newlib's ctype.h, as far as the game uses it
extern const char _ctype_[];
#define _U 1
#define _L 2
#define islower(c) ((char) ((_ctype_ + 1)[(unsigned) (c)] & _L))
#define isupper(c) ((_ctype_ + 1)[(unsigned) (c)] & _U)
#define toupper(c) ({ int __x = (c); __x + (islower(__x) ? 'A' - 'a' : 0); })
#define tolower(c) ({ int __x = (c); isupper(__x) ? (__x - 'A' + 'a') : __x; })

// zlib
int uncompress(Bytef *dest, uLongf *destLen, const Bytef *source, uLong sourceLen);

// Libraries/MATHS/src/Spline.cpp and Bezier.cpp, which are C++ and not part of this project
void SplineGetPos(sSpline *pSpline, sVec3 *pPosOut, float t);
void SplineGetPosVel(sSpline *pSpline, sVec3 *pPosOut, sVec3 *pVelOut, float t);
float SplineAdvancePos(sSpline *pSpline, sVec3 *pPosOut, float t, float distance);
float SplineGetKnotLength(sSpline *pSpline, int knotA);
float SplineGetLength(sSpline *pSpline);
void BCGetVertex(sVec3 *cpIn, sVec3 *pVertOut, float t);

// SN's debugger
int snDebugInit(void);

// Sony: kernel, files, serial interface to the I/O processor
void FlushCache(int operation);
int SetAlarm(unsigned short time, void (*handler)(), void *arg);
int iSetAlarm(unsigned short time, void (*handler)(), void *arg);
int sceOpen(const char *name, int flags, ...);
int sceClose(int fd);
int sceRead(int fd, void *buf, int size);
int sceWrite(int fd, const void *buf, int size);
int sceLseek(int fd, int offset, int whence);
int sceFsReset(void);
void sceSifInitRpc(unsigned int mode);
int sceSifBindRpc(sceSifClientData *client, unsigned int id, unsigned int mode);
int sceSifCallRpc(sceSifClientData *client, unsigned int function, unsigned int mode, void *send, int ssize, void *receive, int rsize, sceSifEndFunc end, void *end_param);
unsigned int sceSifSetDma(sceSifDmaData *data, int n);
int sceSifDmaStat(unsigned int id);
int sceSifRebootIop(const char *image);
int sceSifSyncIop(void);
int sceSifInitIopHeap(void);
void *sceSifAllocIopHeap(unsigned int size);
int sceSifFreeIopHeap(void *addr);
int sceSifLoadModule(const char *name, int args, const char *argp);
int sceSifSearchModuleByName(const char *name);

// Sony: disc
#define SCECdCD 1
#define SCECdDVD 2
#define SCECdPS2CD 0x12
#define SCECdPS2DVD 0x14
int sceCdInit(int mode);
int sceCdMmode(int media);
int sceCdGetDiskType(void);

// Sony: the EE's registers, with the names of its eeregs.h. The records have the types of eestruct.h, which goes with it
// eestruct.h of Sony's library
#define SCE_GS_SET_PRIM(prim, iip, tme, fge, abe, aa1, fst, ctxt, fix) \
    ((u_long) (prim) | ((u_long) (iip) << 3) | ((u_long) (tme) << 4) | ((u_long) (fge) << 5) | ((u_long) (abe) << 6) \
            | ((u_long) (aa1) << 7) | ((u_long) (fst) << 8) | ((u_long) (ctxt) << 9) | ((u_long) (fix) << 10))

#define SCE_GS_SET_TEX0(tbp, tbw, psm, tw, th, tcc, tfx, cbp, cpsm, csm, csa, cld) \
    ((u_long) (tbp) | ((u_long) (tbw) << 14) | ((u_long) (psm) << 20) | ((u_long) (tw) << 26) | ((u_long) (th) << 30) \
            | ((u_long) (tcc) << 34) | ((u_long) (tfx) << 35) | ((u_long) (cbp) << 37) | ((u_long) (cpsm) << 51) \
            | ((u_long) (csm) << 55) | ((u_long) (csa) << 56) | ((u_long) (cld) << 61))

#define T0_COUNT ((volatile u32 *) 0x10000000)
#define T0_MODE ((volatile u32 *) 0x10000010)
#define GIF_MODE ((volatile u32 *) 0x10003010)
#define D0_CHCR ((volatile u32 *) 0x10008000)              // DMA channel 0, to vector unit 0
#define D0_QWC ((volatile u32 *) 0x10008020)
#define D0_TADR ((volatile u32 *) 0x10008030)
#define D1_CHCR ((volatile u32 *) 0x10009000)              // channel 1, to vector unit 1
#define D1_QWC ((volatile u32 *) 0x10009020)
#define D1_TADR ((volatile u32 *) 0x10009030)
#define D2_CHCR ((volatile u32 *) 0x1000A000)              // channel 2, to the graphics interface
#define D2_QWC ((volatile u32 *) 0x1000A020)
#define D2_TADR ((volatile u32 *) 0x1000A030)
#define D4_CHCR ((volatile u32 *) 0x1000B400)              // channel 4, to the image processing unit
#define D4_MADR ((volatile u32 *) 0x1000B410)
#define D4_QWC ((volatile u32 *) 0x1000B420)
#define D_STAT ((volatile u32 *) 0x1000E010)

// The instruction that waits until all stores are done. C can't give it; the macro's name is ours
#define SYNC() __asm__ __volatile__("sync.l")
// Sony's macro for the end of an interrupt handler (eekernel.h), and the processor's cycle counter; that macro's name is ours
#define ExitHandler() __asm__ __volatile__("sync.l; ei")
#define GET_CYCLE_COUNT(count) __asm__ __volatile__("mfc0 %0, $9" : "=r"(count))

// Sony: graphics and DMA
void sceGsResetGraph(short mode, short inter, short omode, short ffmode);
void sceGsResetPath(void);
int sceGsSyncPath(int mode, unsigned short timeout);
int sceGsSyncV(int mode);
void sceGsSetDefDispEnv(sceGsDispEnv *disp, short psm, short w, short h, short dx, short dy);
int sceGsSetDefDrawEnv(sceGsDrawEnv1 *draw, short psm, short w, short h, short ztest, short zpsm);
int sceGsSetDefClear(sceGsClear *cp, short ztest, short x, short y, short w, short h, unsigned char r, unsigned char g, unsigned char b, unsigned char a, unsigned int z);
int sceGsSetHalfOffset(sceGsDrawEnv1 *draw, short centerx, short centery, short halfoff);
void sceGsPutDispEnv(sceGsDispEnv *disp);
int sceGsPutDrawEnv(sceGifTag *giftag);
sceDmaChan *sceDmaGetChan(int id);
void sceDmaSendN(sceDmaChan *d, void *addr, int size);
void sceGifPkInit(sceGifPacket *packet, u_long128 *base);
void sceGifPkReset(sceGifPacket *packet);
void sceGifPkTerminate(sceGifPacket *packet);
unsigned int sceGifPkSize(sceGifPacket *packet);
void sceGifPkAddGsData(sceGifPacket *packet, unsigned long data);

// Sony: vector unit 0
void sceVu0UnitMatrix(sceVu0FMATRIX m);
void sceVu0CopyMatrix(sceVu0FMATRIX m0, sceVu0FMATRIX m1);
void sceVu0MulMatrix(sceVu0FMATRIX m0, sceVu0FMATRIX m1, sceVu0FMATRIX m2);
void sceVu0ApplyMatrix(sceVu0FVECTOR v0, sceVu0FMATRIX m, sceVu0FVECTOR v1);
void sceVu0RotMatrixX(sceVu0FMATRIX m0, sceVu0FMATRIX m1, float rx);
void sceVu0RotMatrixY(sceVu0FMATRIX m0, sceVu0FMATRIX m1, float ry);

// Sony: memory card
int sceMcInit(void);
int sceMcSync(int mode, int *cmd, int *result);
int sceMcOpen(int port, int slot, const char *name, int mode);
int sceMcClose(int fd);
int sceMcRead(int fd, void *buf, int size);
int sceMcWrite(int fd, const void *buf, int size);
int sceMcMkdir(int port, int slot, const char *name);
int sceMcChdir(int port, int slot, const char *name, char *pwd);
int sceMcDelete(int port, int slot, const char *name);
int sceMcFormat(int port, int slot);
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table);

// Sony: films
int sceMpegInit(void);
int sceMpegCreate(sceMpeg *mp, u_char *work, int size);
int sceMpegDelete(sceMpeg *mp);
int sceMpegReset(sceMpeg *mp);
int sceMpegIsEnd(sceMpeg *mp);
int sceMpegGetPicture(sceMpeg *mp, sceIpuRGB32 *rgb32, int mbcount);
int sceMpegDemuxPss(sceMpeg *mp, u_char *pss, int size);
sceMpegCallback sceMpegAddCallback(sceMpeg *mp, sceMpegCbType type, sceMpegCallback callback, void *anyData);
sceMpegCallback sceMpegAddStrCallback(sceMpeg *mp, sceMpegStrType type, int ch, sceMpegCallback callback, void *anyData);

// Sony: controllers, keyboard, sound
int scePadInit(int mode);
int scePadEnd(void);
int scePadPortOpen(int port, int slot, u_long128 *addr);
int scePadPortClose(int port, int slot);
int scePadRead(int port, int slot, unsigned char *rdata);
int scePadGetState(int port, int slot);
int scePadGetReqState(int port, int slot);
int scePadInfoMode(int port, int slot, int term, int offs);
int scePadInfoAct(int port, int slot, int actno, int term);
int scePadInfoPressMode(int port, int slot);
int scePadEnterPressMode(int port, int slot);
int scePadSetMainMode(int port, int slot, int offs, int lock);
int scePadSetActAlign(int port, int slot, const unsigned char *data);
int scePadSetActDirect(int port, int slot, const unsigned char *data);
int sceUsbKbInit(int *max_connect);
int sceUsbKbGetInfo(USBKBINFO_t *info);
int sceUsbKbRead(unsigned int no, USBKBDATA_t *data);
int sceUsbKbSync(int mode, int *result);
int sceUsbKbClearRbuf(unsigned int no);
int sceUsbKbSetArrangement(unsigned int no, int arrange);
int sceUsbKbSetCodeType(unsigned int no, int type);
int sceUsbKbSetLEDMode(unsigned int no, int mode);
int sceUsbKbSetLEDStatus(unsigned int no, unsigned char led);
int sceUsbKbSetReadMode(unsigned int no, int mode);
int sceUsbKbSetRepeat(unsigned int no, int sta_time, int interval);
int sceSdRemote(int mode, ...);

// Programs of vector unit 1 (.vutext, written in assembly): four sets, and the start of each program in the unit's own memory
extern u32 gXVU1NonClipPaths[];
extern u32 gXVU1NonClipFogPaths[];
extern u32 gXVU1ClipPaths[];
extern u32 gXVU1ClipFogPaths[];
extern u32 vuClip[];
extern u32 vuClipDirLight[];
extern u32 vuClipDirLightTexMat[];
extern u32 vuClipDirLightTexNormal[];
extern u32 vuClipFog[];
extern u32 vuClipFogDirLight[];
extern u32 vuClipFogDirLightTexMat[];
extern u32 vuClipFogDirLightTexNormal[];
extern u32 vuClipFogPointLight4[];
extern u32 vuClipFogPointLight4TexMat[];
extern u32 vuClipFogPointLight4TexNormal[];
extern u32 vuClipFogTexMat[];
extern u32 vuClipFogTexNormal[];
extern u32 vuClipPointLight4[];
extern u32 vuClipPointLight4TexMat[];
extern u32 vuClipPointLight4TexNormal[];
extern u32 vuClipTexMat[];
extern u32 vuClipTexNormal[];
extern u32 vuClipper[];
extern u32 vuClipper_abort[];
extern u32 vuClipper_done[];
extern u32 vuClipper_giftag_div[];
extern u32 vuClipper_reorder_done[];
extern u32 vuClipper_reorder_loop[];
extern u32 vuClipper_trans[];
extern u32 vuClipper_trans_newvert[];
extern u32 vuCut[];
extern u32 vuCut_loop[];
extern u32 vuCut_loop_end[];
extern u32 vuCut_prev_in[];
extern u32 vuCut_prev_in_next_in[];
extern u32 vuCut_prev_in_next_out[];
extern u32 vuCut_prev_out[];
extern u32 vuCut_prev_out_next_in[];
extern u32 vuCut_prev_out_next_out[];
extern u32 vuDirLight[];
extern u32 vuDirLightTexMat[];
extern u32 vuDirLightTexNormal[];
extern u32 vuFog[];
extern u32 vuFogClipper[];
extern u32 vuFogClipper_abort[];
extern u32 vuFogClipper_done[];
extern u32 vuFogClipper_giftag_div[];
extern u32 vuFogClipper_reorder_done[];
extern u32 vuFogClipper_reorder_loop[];
extern u32 vuFogClipper_trans[];
extern u32 vuFogClipper_trans_newvert[];
extern u32 vuFogCut[];
extern u32 vuFogCut_loop[];
extern u32 vuFogCut_loop_end[];
extern u32 vuFogCut_prev_in[];
extern u32 vuFogCut_prev_in_next_in[];
extern u32 vuFogCut_prev_in_next_out[];
extern u32 vuFogCut_prev_out[];
extern u32 vuFogCut_prev_out_next_in[];
extern u32 vuFogCut_prev_out_next_out[];
extern u32 vuFogDirLight[];
extern u32 vuFogDirLightTexMat[];
extern u32 vuFogDirLightTexNormal[];
extern u32 vuFogPointLight4[];
extern u32 vuFogPointLight4TexMat[];
extern u32 vuFogPointLight4TexNormal[];
extern u32 vuFogSnip[];
extern u32 vuFogSnip_comp_rot_done[];
extern u32 vuFogTexMat[];
extern u32 vuFogTexNormal[];
extern u32 vuPointLight4[];
extern u32 vuPointLight4TexMat[];
extern u32 vuPointLight4TexNormal[];
extern u32 vuSnip[];
extern u32 vuSnip_comp_rot_done[];
extern u32 vuTexMat[];
extern u32 vuTexNormal[];
extern u32 vuTrans[];

// Logitech: steering wheels
int lgDevInit(void);
int lgDevEnumerate(int index, lgDevDeviceDesc *desc);
int lgDevAEnumHint(int *hint);
int lgDevOpen(int index, int *handle);
int lgDevClose(int handle);
int lgDevRead(int handle, int size, lgDevPosition *position);
int lgDevASync(int mode);
int lgDevSetDeviceProperty(int handle, int property, void *value);
int lgDevSetForceEffect(int handle, int *effect, lgDevForceEffect *params);
int lgDevStartForceEffect(int handle, int effect);
int lgDevStopForceEffect(int handle, int effect);
int lgDevDestroyForceEffect(int handle, int effect);

#endif
