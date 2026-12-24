// FontScriptFn.c -- the scripts' functions for text

#include "common.h"
#include "maths/inc/vecmat.h"

/*
================
FontRegisterScripts
================
*/
void FontRegisterScripts(void)
{
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTPRINTSTRING, ScriptFnFontPrintString);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTPRINTTRANSLATION, ScriptFnFontPrintTranslation);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTSETDEFAULTS, ScriptFnFontSetDefaults);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTSETGROUPFONT, ScriptFnFontSetGroupFont);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTSETRESIDENTFONT, ScriptFnFontSetResidentFont);

    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTCOLOUR, ScriptFnFontColour);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTSETWIDTHSCALE, ScriptFnFontSetWidthScale);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTKERNING, ScriptFnFontKerning);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTNONPROPORTIONAL, ScriptFnFontNonProportional);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTSCISSOR, ScriptFnFontScissor);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTSETBOX, ScriptFnFontSetBox);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTJUSTIFY, ScriptFnFontJustify);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTSETZOOM, ScriptFnFontSetZoom);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTHORIZSPACING, ScriptFnFontHorizSpacing);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTVERTSPACING, ScriptFnFontVertSpacing);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTPRINTFLOAT, ScriptFnFontPrintFloat);
    ScriptRegisterFn(SCRIPT_FUNCTION_RES_FONTPRINTNUMBER, ScriptFnFontPrintNumber);
}

/*
================
ScriptFnFontInit
================
*/
void ScriptFnFontInit(sScriptParameters *pParams)
{
    UASSERT(135, pParams->numValidParams==0);

    // BUG: this ends the fonts; FontInit was probably meant
    FontTerm();
}

/*
================
ScriptFnFontTerm
================
*/
void ScriptFnFontTerm(sScriptParameters *pParams)
{
    UASSERT(142, pParams->numValidParams==0);

    FontTerm();
}

/*
================
ScriptFnFontPrintFloat
================
*/
void ScriptFnFontPrintFloat(sScriptParameters *pParams)
{
    f32 x = pParams->uParameters.scFloat[0];
    f32 y = pParams->uParameters.scFloat[1];
    f32 value = pParams->uParameters.scFloat[2];
    char buf[32];

    UASSERT(155, pParams->numValidParams==3);

    sprintf(buf, "%0.2f", value);
    if (x + y == 0.0f) {
        FontPrint(gFontVar.boxLeft, gFontVar.boxTop, true, buf);
    } else {
        FontPrint(x, y, true, buf);
    }
}

/*
================
ScriptFnFontPrintNumber
================
*/
void ScriptFnFontPrintNumber(sScriptParameters *pParams)
{
    f32 x = pParams->uParameters.scFloat[0];
    f32 y = pParams->uParameters.scFloat[1];
    s32 value = pParams->uParameters.scInt[2];
    char buf[32];

    UASSERT(172, pParams->numValidParams==3);

    sprintf(buf, "%d", value);
    if (x + y == 0.0f) {
        FontPrint(gFontVar.boxLeft, gFontVar.boxTop, true, buf);
    } else {
        FontPrint(x, y, true, buf);
    }
}

/*
================
ScriptFnFontPrintString
================
*/
f32 ScriptFnFontPrintString(sScriptParameters *pParams)
{
    f32 x = pParams->uParameters.scFloat[0];
    f32 y = pParams->uParameters.scFloat[1];
    char *pText = (char *) pParams->uParameters.scInt[2];

    UASSERT(187, pParams->numValidParams==3);

    if (!pText) {
        return 0.0f;
    }
    UASSERT(191, DebugIsValidPtr(pText));

    if (*pText == '\0') {
        return 0.0f;
    }
    if (x + y == 0.0f) {
        return FontPrint(gFontVar.boxLeft, gFontVar.boxTop, true, pText);
    } else {
        return FontPrint(x, y, true, pText);
    }
}

/*
================
ScriptFnFontPrintTranslation
================
*/
f32 ScriptFnFontPrintTranslation(sScriptParameters *pParams)
{
    f32 x = pParams->uParameters.scFloat[0];
    f32 y = pParams->uParameters.scFloat[1];
    s32 transCode = pParams->uParameters.scInt[2];
    char *pString;
    char pError[128];

    pString = NULL;

    UASSERT(211, pParams->numValidParams==3);

    pString = StringTableGetString(transCode);

    if (pString && *pString) {
        UASSERT(217, DebugIsValidPtr(pString));

        if (x + y == 0.0f) {
            return FontPrint(gFontVar.boxLeft, gFontVar.boxTop, true, pString);
        } else {
            return FontPrint(x, y, true, pString);
        }
    } else {
        sprintf(pError, "Error: Text %d not found", transCode);
        if (x + y == 0.0f) {
            return FontPrint(gFontVar.boxLeft, gFontVar.boxTop, true, pError);
        } else {
            return FontPrint(x, y, true, pError);
        }
    }
}

/*
================
ScriptFnFontSetDefaults
================
*/
void ScriptFnFontSetDefaults(sScriptParameters *pParams)
{
    UASSERT(237, pParams->numValidParams==0);

    FontSetDefaults();
}

/*
================
ScriptFnFontSetFont
================
*/
void ScriptFnFontSetFont(sScriptParameters *pParams)
{
    sFont *pFont = (sFont *) pParams->uParameters.scInt[0];

    UASSERT(246, pParams->numValidParams==1);
    UASSERT(247, DebugIsValidPtr(pFont));

    UASSERT(250, (pFont->height > 0) && (pFont->height < 480));
    UASSERT(251, (pFont->height > 0) && (pFont->height < 480));
    UASSERT(252, (pFont->maxWidth > 0) && (pFont->maxWidth < 480));
    UASSERT(253, (pFont->maxWidth > 0) && (pFont->maxWidth < 480));

    FontSetFont(pFont);
}

/*
================
ScriptFnFontSetGroupFont
================
*/
void ScriptFnFontSetGroupFont(sScriptParameters *pParams)
{
    sFontGroup *pFontGroup = (sFontGroup *) pParams->uParameters.scInt[0];
    u32 fontIdx = pParams->uParameters.scInt[1];

    UASSERT(264, pParams->numValidParams==2);

    UASSERT(266, fontIdx < 64);

    UASSERT(269, DebugIsValidPtr(pFontGroup));
    UASSERT(270, pFontGroup->numFonts > 0);
    UASSERT(271, pFontGroup->numFonts < 64);
    UASSERT(272, DebugIsValidPtr(pFontGroup->ppFontList));
    UASSERT(273, DebugIsValidPtr(pFontGroup->ppFontList[fontIdx]));

    FontSetGroupFont(pFontGroup, fontIdx);
}

/*
================
ScriptFnFontSetResidentFont
================
*/
void ScriptFnFontSetResidentFont(sScriptParameters *pParams)
{
    u32 fontIdx = pParams->uParameters.scInt[0];

    UASSERT(282, pParams->numValidParams==1);

    FontSetResidentFont(fontIdx);
}

/*
================
ScriptFnFontColour
================
*/
void ScriptFnFontColour(sScriptParameters *pParams)
{
    u32 colour = pParams->uParameters.scInt[0];

    UASSERT(291, pParams->numValidParams==1);

    FontSetColour(colour);
}

/*
================
ScriptFnFontSetWidthScale
================
*/
void ScriptFnFontSetWidthScale(sScriptParameters *pParams)
{
    f32 widthScale = pParams->uParameters.scFloat[0];

    UASSERT(300, pParams->numValidParams==1);

    UASSERT(302, widthScale > 50.0f);
    UASSERT(303, widthScale < 500.0f);

    FontSetWidthScale(widthScale);
}

/*
================
ScriptFnFontKerning
================
*/
void ScriptFnFontKerning(sScriptParameters *pParams)
{
    bool bKerning = pParams->uParameters.scInt[0];

    UASSERT(312, pParams->numValidParams==1);

    UASSERT(314, (bKerning == 0) || (bKerning == 1));

    FontSetKerning(bKerning);
}

/*
================
ScriptFnFontNonProportional
================
*/
void ScriptFnFontNonProportional(sScriptParameters *pParams)
{
    bool bNonProportional = pParams->uParameters.scInt[0];

    UASSERT(323, pParams->numValidParams==1);

    UASSERT(325, (bNonProportional == 0) || (bNonProportional == 1));

    FontSetNonProportional(bNonProportional);
}

/*
================
ScriptFnFontScissor
================
*/
void ScriptFnFontScissor(sScriptParameters *pParams)
{
    bool bScissor = pParams->uParameters.scInt[0];

    UASSERT(334, pParams->numValidParams==1);

    UASSERT(336, (bScissor == 0) || (bScissor == 1));

    FontSetScissor(bScissor);
}

/*
================
ScriptFnFontSetBox
================
*/
void ScriptFnFontSetBox(sScriptParameters *pParams)
{
    s32 left = pParams->uParameters.scInt[0];
    s32 top = pParams->uParameters.scInt[1];
    s32 right = pParams->uParameters.scInt[2];
    s32 bottom = pParams->uParameters.scInt[3];

    UASSERT(348, pParams->numValidParams==4);

    UASSERT(351, (left > -1024) && (left < 1024));
    UASSERT(352, (right > -1024) && (right < 1024));
    UASSERT(353, (top > -1024) && (top < 1024));
    UASSERT(354, (bottom > -1024) && (bottom < 1024));

    FontSetBox(left, top, right, bottom);
}

/*
================
ScriptFnFontJustify
================
*/
void ScriptFnFontJustify(sScriptParameters *pParams)
{
    s32 horizJustify = pParams->uParameters.scInt[0];
    s32 vertJustify = pParams->uParameters.scInt[1];

    UASSERT(364, pParams->numValidParams==2);

    UASSERT(367, horizJustify >= 0);
    UASSERT(368, horizJustify < FONT_JUSTIFY_MAX);
    UASSERT(369, vertJustify >= 0);
    UASSERT(370, vertJustify < FONT_V_MAX);

    FontSetJustify(horizJustify, vertJustify);
}

/*
================
ScriptFnFontSetZoom
================
*/
void ScriptFnFontSetZoom(sScriptParameters *pParams)
{
    f32 zoom = pParams->uParameters.scFloat[0];

    UASSERT(379, pParams->numValidParams==1);

    UASSERT(381, zoom > 0.0f);
    UASSERT(382, zoom < 500.0f);

    FontSetZoom(zoom);
}

/*
================
ScriptFnFontHorizSpacing
================
*/
void ScriptFnFontHorizSpacing(sScriptParameters *pParams)
{
    // BUG: a copy of ScriptFnFontSetWidthScale, so the scripts can\'t set the spacing
    f32 widthScale = pParams->uParameters.scFloat[0];

    UASSERT(391, pParams->numValidParams==1);

    UASSERT(393, widthScale > 50.0f);
    UASSERT(394, widthScale < 500.0f);

    FontSetWidthScale(widthScale);
}

/*
================
ScriptFnFontVertSpacing
================
*/
void ScriptFnFontVertSpacing(sScriptParameters *pParams)
{
    s32 vertCharSpacing = pParams->uParameters.scInt[0];

    UASSERT(403, pParams->numValidParams==1);

    UASSERT(405, vertCharSpacing > -100);
    UASSERT(406, vertCharSpacing < 100);

    FontSetVertSpacing(vertCharSpacing);
}
