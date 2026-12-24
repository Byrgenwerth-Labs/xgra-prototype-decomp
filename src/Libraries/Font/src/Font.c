// Font.c -- fonts: loads them and draws text, with scaling, justification, wrapping and scrolling

#include "common.h"
#include "maths/inc/vecmat.h"

sFontClass gFontVar;

/*
================
FontInit
================
*/
void FontInit(void)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(108, pFontVar->bInitialised == FALSE);

    memset(pFontVar, 0, sizeof(*pFontVar));

    pFontVar->bInitialised = true;
    pFontVar->bASCII = true;
    pFontVar->zoom = 1.0f;
    pFontVar->widthScale = 1.0f;

    FontSetDefaults();
}

/*
================
FontTerm
================
*/
void FontTerm(void)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(124, pFontVar->bInitialised == TRUE);

    FontFreeResidentFonts();

    pFontVar->bInitialised = false;
}

/*
================
FontLoadResidentFonts
================
*/
void FontLoadResidentFonts(char *pFTGResName)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(136, pFontVar->bInitialised == TRUE);
    UASSERT(137, pFontVar->pResidentFonts == NULL);

    ResLoad(pFTGResName, (void **) &pFontVar->pResidentFonts, 0xFFFFFFFF);
}

/*
================
FontSetResidentFont
================
*/
void FontSetResidentFont(u32 fontIdx)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(146, pFontVar->bInitialised);

    FontSetGroupFont(pFontVar->pResidentFonts, fontIdx);
}

/*
================
FontFreeResidentFonts
================
*/
void FontFreeResidentFonts(void)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(155, pFontVar->bInitialised);

    if (pFontVar->pResidentFonts) {
        ResFree((void **) &pFontVar->pResidentFonts);
    }
}

/*
================
FontSetDefaults
================
*/
void FontSetDefaults(void)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(167, pFontVar->bInitialised);

    pFontVar->colour = 0xFFFFFFFF;
    pFontVar->horizJustify = FONT_JUSTIFY_CENTRE;
    pFontVar->vertJustify = FONT_V_CENTRE;

    pFontVar->bScissor = false;

    pFontVar->x = 0.0f;
    pFontVar->y = 0.0f;
    pFontVar->z = 0.01f;

    pFontVar->boxLeft = pFontVar->boxTop = 0;
    pFontVar->boxRight = XGetInteger(X_INTEGER_WIDTH);
    pFontVar->boxBottom = XGetInteger(X_INTEGER_HEIGHT);

    pFontVar->horizSpacing = 2;
    pFontVar->vertSpacing = 1;

    pFontVar->bNonProportional = false;

    pFontVar->zoom = 1.0f;
    pFontVar->widthScale = 1.0f;

    pFontVar->offset.x = pFontVar->offset.y = 0.0f;
}

/*
================
FontSetGroupFont
================
*/
void FontSetGroupFont(sFontGroup *pFontGroup, u32 fontIdx)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(199, pFontGroup);
    if (pFontGroup) {
        UASSERT(202, fontIdx < pFontGroup->numFonts);
        if (fontIdx < pFontGroup->numFonts) {
            FontSetFont(pFontGroup->ppFontList[fontIdx]);
        }
    }
}

/*
================
FontGetMissingCharAlt
================
*/
sFontCh FontGetMissingCharAlt(char missingChar)
{
    sFontClass *pFontVar = &gFontVar;
    static u8 reduceWarnings = 100;

    if ((reduceWarnings++) >= 31) {
        DebugPrintf(0xDFFFFFFF, "Warning Font %s has a missing character '%c' (%u)\n", pFontVar->pFont, missingChar,
                missingChar);

        reduceWarnings = 0;
    }

    return pFontVar->pFont->numChars - 1;
}

/*
================
FontPrint
================
*/
f32 FontPrint(f32 x, f32 y, bool bRender, char *pString)
{
    return FontPrintAsc(x, y, bRender, pString);
}

/*
================
FontPrintf
================
*/
f32 FontPrintf(f32 x, f32 y, bool bRender, char *pString, ...)
{
    sFontClass *pFontVar = &gFontVar;
    va_list arguments;

    va_start(arguments, pString);
    {
        u32 numChar;

        numChar = vsprintf(pFontVar->stringBuffer, pString, arguments);

        UASSERT(245, numChar < FONT_STATIC_STRING_BUFFER_SIZE);
    }

    return FontPrintAsc(x, y, bRender, pFontVar->stringBuffer);
}

/*
================
FontPrintAsc
================
*/
f32 FontPrintAsc(f32 x, f32 y, bool bRender, char *pString)
{
    sFontClass *pFontVar = &gFontVar;
    sFontCh *pNewString = NULL;
    s32 len;
    s32 i;
    s32 chIdx;
    f32 yExtent;
    unsigned char *pUString;

    pUString = pString;

    if (!pFontVar->pFont) {
        return 0.0f;
    }
    UASSERT(266, pUString);
    UASSERT(267, pUString[0] != '\0');

    len = strlen(pUString);

    MemDEBUGBlockAllocLo((memHandle *) &pNewString, (len + 1) * 2, __FILE__, 271);
    UASSERT(272, pNewString);

    for (i = 0; i <= len; i++) {
        switch (pUString[i]) {
        case 0:
            pNewString[i] = 0x4000;
            break;
        case 13:
            pNewString[i] = 16403;
            break;
        case 10:
            pNewString[i] = 16403;
            break;
        case 32:
            pNewString[i] = pFontVar->pFont->numChars;
            break;
        default:
            chIdx = pUString[i];
            chIdx = pFontVar->pFont->pASCIITable[chIdx];
            if (chIdx == 255) {
                chIdx = FontGetMissingCharAlt(pUString[i]);
            }

            pNewString[i] = chIdx;
            break;
        }
    }

    yExtent = FontPrintIdx(x, y, bRender, pNewString);

    MemDEBUGBlockFree((memHandle *) &pNewString, __FILE__, 305);

    return yExtent;
}

/*
================
FontPrintIdx
================
*/
f32 FontPrintIdx(f32 x, f32 y, bool bRender, sFontCh *pString)
{
    sFontClass *pFontVar = &gFontVar;
    sFontCh *pStrPos;
    sXSprite *pSpr;
    s32 line;
    s32 charsDone;
    f32 yExtent;

    pSpr = &pFontVar->spr;

    UASSERT(319, pFontVar->bInitialised);
    UASSERT(320, pString);

    pFontVar->x = x;
    pFontVar->y = y;

    pSpr->r = (pFontVar->colour & 0xFF0000) >> 16;
    pSpr->g = (pFontVar->colour & 0xFF00) >> 8;
    pSpr->b = pFontVar->colour & 0xFF;
    pSpr->a = (pFontVar->colour & ~0xFFFFFF) >> 24;

    XBlendFunc(0, X_BLEND_ALPHACHANNEL);
    XEnable(X_BLEND);

    XSetTexture(0, pFontVar->pFont->pTexture);

    if (pFontVar->bScissor) {
        XScissor(pFontVar->boxLeft, pFontVar->boxTop, pFontVar->boxRight - pFontVar->boxLeft,
                pFontVar->boxBottom - pFontVar->boxTop);
    }

    if (bRender && pFontVar->vertJustify) {
        line = 0;
        pStrPos = pString;

        while ((charsDone = FontRenderLine(NULL, false, pStrPos, line)) != 0) {
            pStrPos = &pStrPos[charsDone];
            line++;
        }

        yExtent = (line + 1) * (pFontVar->pFont->height + pFontVar->vertSpacing) * pFontVar->zoom;

        switch (pFontVar->vertJustify) {
        case FONT_V_CENTRE:
            pFontVar->y = (int) (((float) pFontVar->boxTop + pFontVar->boxBottom) * 0.5f - yExtent * 0.5f);
            pFontVar->y += y - pFontVar->boxTop;
            break;
        case FONT_V_BOTTOM:
            pFontVar->y = pFontVar->boxBottom - yExtent;
            pFontVar->y += y - pFontVar->boxTop;
            break;
        }
    }

    pFontVar->y += pFontVar->offset.y;

    line = 0;
    pStrPos = pString;
    while ((charsDone = FontRenderLine(NULL, bRender, pStrPos, line)) != 0) {
        pStrPos = &pStrPos[charsDone];
        line++;
    }

    yExtent = (line + 1) * (pFontVar->pFont->height + pFontVar->vertSpacing) * pFontVar->zoom;

    return yExtent;
}

/*
================
FontPrintCharIdx
================
*/
void FontPrintCharIdx(f32 x, f32 y, f32 scale, sFontCh ch)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(393, pFontVar->bInitialised);

    UASSERTTEXT(395, FALSE, "FontPrintCharIdx not yet implemented\n");
}

/*
================
FontPrintfIdx
================
*/
void FontPrintfIdx(f32 x, f32 y, sFontCh *pString, ...)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(402, pFontVar->bInitialised);
}

/*
================
FontSetFont
================
*/
void FontSetFont(sFont *pFont)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(410, pFontVar->bInitialised);

    pFontVar->pFont = pFont;
}

/*
================
FontSetZoom
================
*/
void FontSetZoom(f32 zoom)
{
    sFontClass *pFontVar = &gFontVar;

    pFontVar->zoom = zoom;
}

/*
================
FontSetWidthScale
================
*/
void FontSetWidthScale(f32 widthScale)
{
    sFontClass *pFontVar = &gFontVar;

    pFontVar->widthScale = widthScale;
}

/*
================
FontSetKerning
================
*/
void FontSetKerning(bool bKerning)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(433, pFontVar->bInitialised);

    pFontVar->bKerning = bKerning;
}

/*
================
FontSetColour
================
*/
void FontSetColour(u32 colour)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(442, pFontVar->bInitialised);

    pFontVar->colour = colour;
}

/*
================
FontSetScissor
================
*/
void FontSetScissor(bool bScissor)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(451, pFontVar->bInitialised);

    pFontVar->bScissor = bScissor;
}

/*
================
FontSetBox
================
*/
void FontSetBox(s32 left, s32 top, s32 right, s32 bottom)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(460, pFontVar->bInitialised);
    UASSERT(461, left < right);
    UASSERT(462, top < bottom);

    pFontVar->boxLeft = left;
    pFontVar->boxTop = top;
    pFontVar->boxRight = right;
    pFontVar->boxBottom = bottom;
}

/*
================
FontSetHorizSpacing
================
*/
s32 FontSetHorizSpacing(s32 horizCharSpacing)
{
    sFontClass *pFontVar = &gFontVar;
    s32 old;

    old = pFontVar->horizSpacing;

    pFontVar->horizSpacing = horizCharSpacing;

    return old;
}

/*
================
FontSetVertSpacing
================
*/
s32 FontSetVertSpacing(s32 vertCharSpacing)
{
    sFontClass *pFontVar = &gFontVar;
    s32 old;

    old = pFontVar->vertSpacing;

    pFontVar->vertSpacing = vertCharSpacing;

    return old;
}

/*
================
FontSetJustify
================
*/
void FontSetJustify(eFontHJustify horizJustify, eFontVJustify vertJustify)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(500, pFontVar->bInitialised);

    pFontVar->horizJustify = horizJustify;
    pFontVar->vertJustify = vertJustify;
}

/*
================
FontGetFontChar
================
*/
sFontChar *FontGetFontChar(sFontCh chIdx)
{
    sFontClass *pFontVar = &gFontVar;

    return &pFontVar->pFont->pCharacters[chIdx];
}

/*
================
FontSetNonProportional
================
*/
void FontSetNonProportional(bool bNonProportional)
{
    sFontClass *pFontVar = &gFontVar;

    pFontVar->bNonProportional = bNonProportional;
}

/*
================
FontLineWidth
================
*/
void FontLineWidth(sFontCh *pString, f32 *pWidth, s32 *pCharsToRender)
{
    sFontClass *pFontVar = &gFontVar;
    f32 lineWidth = 0.0f;
    s32 charsToLastSpace = 0;
    f32 widthToLastSpace = 0.0f;
    f32 maxWidth;
    s32 chIdx;

    chIdx = 0;

    UASSERT(534, pFontVar->bInitialised);

    if (pFontVar->horizJustify == FONT_JUSTIFY_NONE) {
        maxWidth = 4096.0f;
    } else {
        maxWidth = pFontVar->boxRight - pFontVar->boxLeft;
    }

    while (pString[chIdx] != 0x4000 && pString[chIdx] != 0x4013) {
        sFontChar *pFontChar;
        f32 widthToAdd;

        pFontChar = FontGetFontChar(pString[chIdx]);

        widthToAdd = pFontVar->bNonProportional ? pFontVar->pFont->maxWidth : pFontChar->width;
        widthToAdd += pFontVar->horizSpacing;
        widthToAdd *= pFontVar->zoom * pFontVar->widthScale;

        if (pString[chIdx] == pFontVar->pFont->numChars) {
            widthToLastSpace = lineWidth;
            charsToLastSpace = chIdx;

            lineWidth += widthToAdd;
            chIdx++;
        } else {
            if (lineWidth + widthToAdd < maxWidth) {
                lineWidth += widthToAdd;
                chIdx++;
            } else {
                if (widthToLastSpace > 0.0f && charsToLastSpace > 0) {
                    break;
                } else {
                    lineWidth += widthToAdd;
                    chIdx++;
                }
            }
        }
    }

    if (pString[chIdx] != 0x4000 && pString[chIdx] != 0x4013) {
        lineWidth = widthToLastSpace;
        chIdx = charsToLastSpace;
    }

    if (pWidth) {
        *pWidth = lineWidth - pFontVar->horizSpacing * pFontVar->zoom * pFontVar->widthScale;
    }

    if (pCharsToRender) {
        *pCharsToRender = chIdx + 1;
    }
}

/*
================
FontCharOnScreen
================
*/
bool FontCharOnScreen(sVec3 *pVerts)
{
    bool bOnScreen = false;
    f32 x;
    f32 y;
    f32 width;
    f32 height;

    width = XGetInteger(X_INTEGER_WIDTH);
    height = XGetInteger(X_INTEGER_HEIGHT);

    x = pVerts->x;
    y = pVerts->y;
    if (x >= 0.0f && x <= width && y >= 0.0f && y <= height) {
        return true;
    }
    x = pVerts[1].x;
    y = pVerts[1].y;
    if (x >= 0.0f && x <= width && y >= 0.0f && y <= height) {
        return true;
    }
    x = pVerts[2].x;
    y = pVerts[2].y;
    if (x >= 0.0f && x <= width && y >= 0.0f && y <= height) {
        return true;
    }
    x = pVerts[3].x;
    y = pVerts[3].y;
    if (x >= 0.0f && x <= width && y >= 0.0f && y <= height) {
        return true;
    }

    x = (pVerts->x + pVerts[2].x) * 0.5f;
    y = (pVerts->y + pVerts[2].y) * 0.5f;
    if (x >= 0.0f && x <= width && y >= 0.0f && y <= height) {
        return true;
    }
    return false;
}

/*
================
FontRenderChar
================
*/
f32 FontRenderChar(sFontStrChar *pChars, bool bRender, sFontCh currentChar, f32 x, f32 y)
{
    sFontClass *pFontVar = &gFontVar;
    sFontChar *pFontChar;
    sXSprite *pSpr;
    f32 charWidth;

    pSpr = &pFontVar->spr;

    UASSERT(646, currentChar <= pFontVar->pFont->numChars);

    pFontChar = &pFontVar->pFont->pCharacters[currentChar];

    if (bRender && pFontChar->height) {
        y += pFontChar->offsetY * pFontVar->zoom;

        if (pChars) {
            UASSERT(656, 0);
        } else {
            if (pFontVar->bNonProportional) {
                if (pFontChar->width < pFontVar->pFont->maxWidth) {
                    x += (pFontVar->pFont->maxWidth - pFontChar->width) * 0.5f;
                }
            }
            {
                f32 xWidZoomScale;
                f32 yHeightZoom;

                xWidZoomScale = pFontChar->width * pFontVar->zoom * pFontVar->widthScale + x + 0.5f;
                yHeightZoom = pFontChar->height * pFontVar->zoom + y + 0.5f;

                pSpr->pos[0].x = x - 0.5f;
                pSpr->pos[0].y = y - 0.5f;
                pSpr->pos[0].z = pFontVar->z;
                pSpr->pos[1].x = xWidZoomScale;
                pSpr->pos[1].y = y - 0.5f;
                pSpr->pos[1].z = pFontVar->z;
                pSpr->pos[2].x = xWidZoomScale;
                pSpr->pos[2].y = yHeightZoom;
                pSpr->pos[2].z = pFontVar->z;
                pSpr->pos[3].x = x - 0.5f;
                pSpr->pos[3].y = yHeightZoom;
                pSpr->pos[3].z = pFontVar->z;
            }

            pSpr->texture[0].x = pFontChar->u - 0.5f < 0.0f ? 0.0f : pFontChar->u - 0.5f;
            pSpr->texture[0].y = pFontChar->v + 0.5f;
            pSpr->texture[1].x = (float) pFontChar->u + pFontChar->width + 0.5f;
            pSpr->texture[1].y = pFontChar->v + 0.5f;
            pSpr->texture[2].x = pFontChar->u + pFontChar->width + 0.5f;
            pSpr->texture[2].y = pFontChar->v - pFontChar->height - 0.5f < 0.0f ? 0.0f
                    : pFontChar->v - pFontChar->height - 0.5f;
            pSpr->texture[3].x = pFontChar->u - 0.5f < 0.0f ? 0.0f : pFontChar->u - 0.5f;
            pSpr->texture[3].y = pFontChar->v - pFontChar->height - 0.5f < 0.0f ? 0.0f
                    : pFontChar->v - pFontChar->height - 0.5f;

            if (FontCharOnScreen((sVec3 *) pSpr)) {
                XSprite(pSpr);
            }
        }
    }

    charWidth = pFontVar->bNonProportional ? pFontVar->pFont->maxWidth : pFontChar->width;
    charWidth += pFontVar->horizSpacing;
    charWidth *= pFontVar->zoom * pFontVar->widthScale;

    return charWidth;
}

/*
================
FontRenderLine
================
*/
u32 FontRenderLine(sFontStrChar *pChars, bool bRender, sFontCh *pString, s32 line)
{
    sFontClass *pFontVar = &gFontVar;
    f32 x;
    f32 y;
    s32 idx;
    s32 charsToRender;
    f32 lineWidth;
    bool bFinishedString;

    bFinishedString = false;

    UASSERT(743, pFontVar->bInitialised);
    UASSERT(744, pString);

    y = (float) line * (pFontVar->pFont->height + pFontVar->vertSpacing) * pFontVar->zoom;

    FontLineWidth(pString, &lineWidth, &charsToRender);

    switch (pFontVar->horizJustify) {
    case FONT_JUSTIFY_NONE:
    case FONT_JUSTIFY_LEFT:
        x = pFontVar->x;
        break;
    case FONT_JUSTIFY_CENTRE:
        x = (int) ((pFontVar->boxRight - pFontVar->boxLeft - lineWidth) * 0.5f);
        x += pFontVar->x;
        break;
    case FONT_JUSTIFY_RIGHT:
        x = pFontVar->boxRight - lineWidth;
        break;
    default:
        UASSERT(770, 0);
        break;
    }

    y += pFontVar->y;

    x += pFontVar->offset.x;

    for (idx = 0; idx < charsToRender; idx++) {
        u16 currentChar;

        currentChar = pString[idx];
        if (currentChar == 0x4000) {
            bFinishedString = true;
            break;
        } else {
            if (currentChar == 16403) {
                break;
            }
        }

        x += FontRenderChar(pChars, bRender, currentChar, x, y);
    }

    if (bFinishedString) {
        return 0;
    } else {
        return charsToRender;
    }
}

/*
================
FontStrCreate
================
*/
sFontStr *FontStrCreate(f32 x, f32 y, sFontCh *pString)
{
    sFontClass *pFontVar = &gFontVar;
    sFontStr *pFontStr = NULL;
    sFontStrChar *pChars;
    u32 i;

    i = 0;

    UASSERT(817, pFontVar->bInitialised);

    MemDEBUGBlockAllocLo((memHandle *) &pFontStr, 28, __FILE__, 819);
    MemDEBUGBlockAllocLo((memHandle *) &pChars, pFontStr->numChars * 28, __FILE__, 820);

    pFontStr->x = x;
    pFontStr->y = y;
    pFontStr->colour = pFontVar->colour;
    pFontStr->numChars = 0;

    pFontStr->pTexture = pFontVar->pFont->pTexture;
    pFontStr->pFontStrChars = pChars;
    pFontStr->yOffset = 0.0f;

    while (i < pFontStr->numChars) {
        pChars->colour = 0xFFFFFFFF;

        i++;
        pChars++;
    }

    return pFontStr;
}

/*
================
FontStrCreatef
================
*/
sFontStr *FontStrCreatef(f32 x, f32 y, sFontCh *pString, ...)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(847, pFontVar->bInitialised);

    UASSERT(849, 0);
    return NULL;
}

/*
================
FontStrDelete
================
*/
void FontStrDelete(sFontStr **ppFontStr)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(857, pFontVar->bInitialised);

    UASSERT(859, 0);
}

/*
================
FontStrUpdateCol
================
*/
void FontStrUpdateCol(sFontStr *pFontStr, u32 colour)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(866, pFontVar->bInitialised);

    UASSERT(868, 0);
}

/*
================
FontStrUpdateColour
================
*/
void FontStrUpdateColour(sFontStr *pFontStr, u8 r, u8 g, u8 b, u8 a)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(875, pFontVar->bInitialised);

    UASSERT(877, 0);
}

/*
================
FontStrUpdatePos
================
*/
void FontStrUpdatePos(sFontStr *pFontStr, f32 x, f32 y)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(884, pFontVar->bInitialised);

    UASSERT(886, 0);
}

/*
================
FontStrRender
================
*/
void FontStrRender(sFontStr *pFontStr)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(893, pFontVar->bInitialised);

    UASSERT(895, 0);
}

/*
================
FontGetTexWidth
================
*/
u16 FontGetTexWidth(void)
{
    sFontClass *pFontVar = &gFontVar;

    if (pFontVar->pFont) {
        return pFontVar->pFont->texWidth;
    } else {
        return 1;
    }
}

/*
================
FontGetTexHeight
================
*/
u16 FontGetTexHeight(void)
{
    sFontClass *pFontVar = &gFontVar;

    if (pFontVar->pFont) {
        return pFontVar->pFont->texHeight;
    } else {
        return 1;
    }
}

/*
================
FontSetOffset
================
*/
void FontSetOffset(f32 x, f32 y)
{
    sFontClass *pFontVar = &gFontVar;

    UASSERT(928, pFontVar->bInitialised);

    pFontVar->offset.x = x;
    pFontVar->offset.y = y;
}

/*
================
FontUpdateScrollIdx
================
*/
bool FontUpdateScrollIdx(f32 xSpeed, f32 ySpeed, f32 *pXOffset, f32 *pYOffset, sFontCh *pString)
{
    sFontClass *pFontVar = &gFontVar;
    f32 extent;
    bool bScrollComplete;

    bScrollComplete = false;

    UASSERT(945, pFontVar->bInitialised);
    UASSERT(946, pString);

    if (ySpeed != 0.0f) {
        extent = FontPrintIdx(0.0f, 0.0f, false, pString);

        *pYOffset += ySpeed;

        if (ySpeed > 0.0f) {
            if (*pYOffset > pFontVar->boxBottom - pFontVar->boxTop) {
                *pYOffset = -extent;
                bScrollComplete = true;
            }
        } else {
            if (*pYOffset < -extent) {
                *pYOffset = pFontVar->boxBottom - pFontVar->boxTop;
                bScrollComplete = true;
            }
        }
    }

    if (xSpeed != 0.0f) {
        FontLineWidth(pString, &extent, NULL);

        *pXOffset += xSpeed;

        if (xSpeed > 0.0f) {
            if (*pXOffset > pFontVar->boxRight - pFontVar->boxLeft) {
                *pXOffset = -extent;
                bScrollComplete = true;
            }
        } else {
            if (*pXOffset < -(extent + 4.0f)) {
                *pXOffset = pFontVar->boxRight - pFontVar->boxLeft;
                bScrollComplete = true;
            }
        }
    }

    return bScrollComplete;
}

/*
================
FontUpdateScrollAsc
================
*/
bool FontUpdateScrollAsc(f32 xSpeed, f32 ySpeed, f32 *pXOffset, f32 *pYOffset, char *pString)
{
    sFontClass *pFontVar = &gFontVar;
    sFontCh *pNewString = NULL;
    s32 len;
    s32 i;
    s32 chIdx;
    unsigned char *pUString;
    bool bScrollComplete;

    pUString = pString;

    if (!pFontVar->pFont) {
        return false;
    }
    UASSERT(1028, pUString);
    UASSERT(1029, pUString[0] != '\0');

    len = strlen(pUString);

    MemDEBUGBlockAllocLo((memHandle *) &pNewString, (len + 1) * 2, __FILE__, 1033);
    UASSERT(1034, pNewString);

    for (i = 0; i <= len; i++) {
        switch (pUString[i]) {
        case 0:
            pNewString[i] = 0x4000;
            break;
        case 13:
            pNewString[i] = 16403;
            break;
        case 10:
            pNewString[i] = 16403;
            break;
        case 32:
            pNewString[i] = pFontVar->pFont->numChars;
            break;
        default:
            chIdx = pUString[i];
            chIdx = pFontVar->pFont->pASCIITable[chIdx];
            if (chIdx == 255) {
                chIdx = FontGetMissingCharAlt(pUString[i]);
            }

            pNewString[i] = chIdx;
            break;
        }
    }

    bScrollComplete = FontUpdateScrollIdx(xSpeed, ySpeed, pXOffset, pYOffset, pNewString);

    MemDEBUGBlockFree((memHandle *) &pNewString, __FILE__, 1067);

    return bScrollComplete;
}
