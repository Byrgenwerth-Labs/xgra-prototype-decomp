// Console.c -- the text console: prints with the debug font and draws rectangles in units of its characters

#include "common.h"
#include "maths/inc/vecmat.h"

sFont *gpConsoleFont = NULL;

sConsole *gpDefaultConsole = NULL;

/*
================
ConsoleInit
================
*/
sConsole *ConsoleInit(sFont *pFont)
{
    sConsole *pConsole = NULL;

    MemDEBUGBlockAllocLo((memHandle *) &pConsole, 52, __FILE__, 86);
    UASSERT(87, pConsole);

    pConsole->pText = NULL;
    MemDEBUGBlockAllocLo((memHandle *) pConsole, 512, __FILE__, 90);
    UASSERT(91, pConsole->pText);

    pConsole->charAllocated = 512;
    *pConsole->pText = '\0';
    pConsole->charUsed = 1;

    pConsole->boxLeft = 32;
    pConsole->boxTop = 32;
    pConsole->boxRight = 576;
    pConsole->boxBottom = 416;

    pConsole->colour = 0xFFFFFFFF;
    pConsole->bBackground = false;
    pConsole->backgroundColour = 0x40404040;

    pConsole->pFont = pFont;
    pConsole->horizJustify = FONT_JUSTIFY_LEFT;

    pConsole->magic = 3787;

    if (!gpDefaultConsole) {
        gpDefaultConsole = pConsole;
    }

    if (pFont) {
        if (!gpConsoleFont) {
            gpConsoleFont = pFont;
        }
    } else {
        UASSERT(124, gpConsoleFont);

        pConsole->pFont = gpConsoleFont;
    }

    return pConsole;
}

/*
================
ConsoleTerm
================
*/
void ConsoleTerm(sConsole *pConsole)
{
    UASSERT(134, gpDefaultConsole);
    if (!pConsole) {
        pConsole = gpDefaultConsole;
    }
    UASSERT(137, pConsole->pText);
    UASSERT(138, pConsole->magic == CONSOLE_MAGIC);

    pConsole->magic = 0;
    MemDEBUGBlockFree((memHandle *) pConsole, __FILE__, 141);
    MemDEBUGBlockFree((memHandle *) &pConsole, __FILE__, 142);
}

/*
================
ConSetFont
================
*/
void ConSetFont(sFont *pFont)
{
    gpConsoleFont = pFont;
}

/*
================
ConPrint
================
*/
void ConPrint(s32 x, s32 y, bool bPropSpacing, char *pString)
{
    f32 xSize;
    f32 ySize;

    UASSERT(153, gpConsoleFont);

    if (*pString == '\0') {
        return;
    }
    xSize = (gpConsoleFont->maxWidth + gFontVar.horizSpacing) * gFontVar.zoom * gFontVar.widthScale;
    ySize = gpConsoleFont->height * gFontVar.zoom;

    FontSetScissor(false);
    FontSetFont(gpConsoleFont);
    FontSetJustify(FONT_JUSTIFY_NONE, FONT_V_TOP);

    FontSetNonProportional(bPropSpacing == false);
    FontPrint(x * xSize, y * ySize, true, pString);
}

/*
================
ConPrintf
================
*/
void ConPrintf(s32 x, s32 y, bool bPropSpacing, char *pString, ...)
{
    sFontClass *pFontVar = &gFontVar;
    va_list arguments;
    f32 xSize;
    f32 ySize;

    UASSERT(173, gpConsoleFont);

    xSize = (gpConsoleFont->maxWidth + gFontVar.horizSpacing) * gFontVar.zoom * gFontVar.widthScale;
    ySize = gpConsoleFont->height * gFontVar.zoom;

    FontSetScissor(false);
    FontSetFont(gpConsoleFont);
    FontSetJustify(FONT_JUSTIFY_NONE, FONT_V_TOP);

    FontSetNonProportional(bPropSpacing == false);

    va_start(arguments, pString);
    {
        u32 numChar;

        numChar = vsprintf(pFontVar->stringBuffer, pString, arguments);

        UASSERT(191, numChar < FONT_STATIC_STRING_BUFFER_SIZE);
    }

    if (*pFontVar->stringBuffer == '\0') {
        return;
    }
    FontPrint(x * xSize, y * ySize, true, pFontVar->stringBuffer);
}

/*
================
ConDrawRectEx
================
*/
void ConDrawRectEx(s32 x, s32 y, s32 width, s32 height, u32 colour, int enlarge)
{
    sXSprite spr;
    float x1;
    float y1;
    float x2;
    float y2;
    float w;
    float h;
    u8 r;
    u8 g;
    u8 b;
    u8 a;

    a = colour >> 24;
    r = colour >> 16;
    g = colour >> 8;
    b = colour;

    w = (gpConsoleFont->maxWidth + gFontVar.horizSpacing) * gFontVar.zoom * gFontVar.widthScale;
    h = gpConsoleFont->height * gFontVar.zoom;
    x1 = x * w;
    y1 = y * h;
    x2 = (x + width) * w;
    y2 = (y + height) * h;

    x1 -= enlarge;
    x2 += enlarge;
    y1 += enlarge;
    y2 -= enlarge;

    memset(&spr, 0, sizeof(spr));
    spr.r = r;
    spr.g = g;
    spr.b = b;
    spr.a = a;
    spr.pos[0].x = x1;
    spr.pos[0].y = y1;
    spr.pos[0].z = 1.0f;
    spr.pos[1].x = x2;
    spr.pos[1].y = y1;
    spr.pos[1].z = 1.0f;
    spr.pos[2].x = x2;
    spr.pos[2].y = y2;
    spr.pos[2].z = 1.0f;
    spr.pos[3].x = x1;
    spr.pos[3].y = y2;
    spr.pos[3].z = 1.0f;

    XDisable(X_DEPTH_TEST);
    XDisable(X_BLEND);
    XSetTexture(0, NULL);
    XSprite(&spr);
}

/*
================
ConDrawRect
================
*/
void ConDrawRect(s32 x, s32 y, s32 width, s32 height, u32 colour)
{
    ConDrawRectEx(x, y, width, height, colour, 0);
}

/*
================
ConsoleCLS
================
*/
void ConsoleCLS(sConsole *pConsole)
{
    UASSERT(260, gpDefaultConsole);
    if (!pConsole) {
        pConsole = gpDefaultConsole;
    }
    UASSERT(263, pConsole->magic == CONSOLE_MAGIC);

    *pConsole->pText = '\0';
}

/*
================
ConsoleSetJustify
================
*/
void ConsoleSetJustify(sConsole *pConsole, eFontHJustify justify)
{
    UASSERT(270, gpDefaultConsole);
    if (!pConsole) {
        pConsole = gpDefaultConsole;
    }
    UASSERT(273, pConsole->magic == CONSOLE_MAGIC);

    pConsole->horizJustify = justify;
}

/*
================
ConsoleSetColour
================
*/
void ConsoleSetColour(sConsole *pConsole, u32 colour)
{
    UASSERT(280, gpDefaultConsole);
    if (!pConsole) {
        pConsole = gpDefaultConsole;
    }
    UASSERT(283, pConsole->magic == CONSOLE_MAGIC);

    pConsole->colour = colour;
}

/*
================
ConsoleSetBackgroundColour
================
*/
void ConsoleSetBackgroundColour(sConsole *pConsole, u32 colour)
{
    UASSERT(290, gpDefaultConsole);
    if (!pConsole) {
        pConsole = gpDefaultConsole;
    }
    UASSERT(293, pConsole->magic == CONSOLE_MAGIC);

    pConsole->backgroundColour = colour;
}

/*
================
ConsoleSetBackground
================
*/
void ConsoleSetBackground(sConsole *pConsole, bool bEnabled)
{
    UASSERT(300, gpDefaultConsole);
    if (!pConsole) {
        pConsole = gpDefaultConsole;
    }
    UASSERT(303, pConsole->magic == CONSOLE_MAGIC);

    pConsole->bBackground = bEnabled;
}

/*
================
ConsoleSetPos
================
*/
void ConsoleSetPos(sConsole *pConsole, s32 left, s32 top, s32 right, s32 bottom)
{
    UASSERT(310, gpDefaultConsole);
    if (!pConsole) {
        pConsole = gpDefaultConsole;
    }
    UASSERT(313, pConsole->magic == CONSOLE_MAGIC);

    pConsole->boxLeft = left;
    pConsole->boxTop = top;
    pConsole->boxRight = right;
    pConsole->boxBottom = bottom;
}

/*
================
ConsoleRender
================
*/
void ConsoleRender(sConsole *pConsole)
{
    UASSERT(323, gpDefaultConsole);
    if (!pConsole) {
        pConsole = gpDefaultConsole;
    }
    UASSERT(326, pConsole->pText);
    UASSERT(327, pConsole->magic == CONSOLE_MAGIC);

    FontSetFont(pConsole->pFont);
    FontSetColour(pConsole->colour);
    FontSetJustify(pConsole->horizJustify, FONT_V_BOTTOM);

    FontSetBox(pConsole->boxLeft, pConsole->boxTop, pConsole->boxRight, pConsole->boxBottom);

    if (pConsole->bBackground) {
        sXSprite spr;

        spr.pos[0].x = pConsole->boxLeft;
        spr.pos[0].y = pConsole->boxTop;
        spr.pos[1].x = pConsole->boxRight;
        spr.pos[1].y = pConsole->boxTop;
        spr.pos[2].x = pConsole->boxRight;
        spr.pos[2].y = pConsole->boxBottom;
        spr.pos[3].x = pConsole->boxLeft;
        spr.pos[3].y = pConsole->boxBottom;

        spr.pos[0].z = spr.pos[1].z = spr.pos[2].z = spr.pos[3].z = 0.01f;

        memset(spr.texture, 0, sizeof(spr.texture));

        spr.r = (pConsole->backgroundColour & 0xFF0000) >> 16;
        spr.g = (pConsole->backgroundColour & 0xFF00) >> 8;
        spr.b = pConsole->backgroundColour & 0xBB;
        spr.a = (pConsole->backgroundColour & ~0xFFFFFF) >> 24;
        XSetTexture(0, NULL);

        XSprite(&spr);
    }

    FontPrint(pConsole->boxLeft, pConsole->boxTop, true, pConsole->pText);
}

/*
================
ConsolePrint
================
*/
void ConsolePrint(sConsole *pConsole, char *pString)
{
    u32 newBytes;

    UASSERT(370, gpDefaultConsole);
    if (!pConsole) {
        pConsole = gpDefaultConsole;
    }
    UASSERT(373, pConsole->pText);
    UASSERT(374, pConsole->magic == CONSOLE_MAGIC);

    newBytes = strlen(pString);

    UASSERT(378, newBytes < CONSOLE_CHAR_BLOCK_SIZE/3);

    if (pConsole->charUsed + newBytes >= pConsole->charAllocated) {
        char *pNewBytes = NULL;

        strcpy(pConsole->pText, &pConsole->pText[pConsole->charUsed / 3]);
        pConsole->charUsed -= pConsole->charUsed / 3;
    }

    strcat(pConsole->pText, pString);
    pConsole->charUsed += newBytes;
}

/*
================
ConsolePrintf
================
*/
void ConsolePrintf(sConsole *pConsole, char *pString, ...)
{
    UASSERT(399, gpDefaultConsole);
    if (!pConsole) {
        pConsole = gpDefaultConsole;
    }
    UASSERT(402, pConsole->magic == CONSOLE_MAGIC);

    UASSERT(404, 0);
}
