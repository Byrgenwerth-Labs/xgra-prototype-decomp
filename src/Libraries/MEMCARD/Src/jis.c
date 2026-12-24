// jis.c -- converts text between ASCII and the Japanese code of the memory card's browser

#include "common.h"

static u16 gAsciiToJISTable[] = {
    33088, 33097, 33128, 33172, 33168, 33171, 33173, 33126, 33129, 33130, 33174, 33147, 33091, 33148, 33092, 33118,
    33359, 33360, 33361, 33362, 33363, 33364, 33365, 33366, 33367, 33368, 33094, 33095, 33137, 33153, 33138, 33096,
    33175, 33376, 33377, 33378, 33379, 33380, 33381, 33382, 33383, 33384, 33385, 33386, 33387, 33388, 33389, 33390,
    33391, 33392, 33393, 33394, 33395, 33396, 33397, 33398, 33399, 33400, 33401, 33133, 33167, 33134, 33103, 33105,
    33125, 33409, 33410, 33411, 33412, 33413, 33414, 33415, 33416, 33417, 33418, 33419, 33420, 33421, 33422, 33423,
    33424, 33425, 33426, 33427, 33428, 33429, 33430, 33431, 33432, 33433, 33434, 33135, 33122, 33136, 33104, 0
};

/*
================
JISStringToASCII
================
*/
void JISStringToASCII(u16 *pJIS, char *pASCII, s32 asciiLength)
{
    u8 *pString = (u8 *) pJIS;
    u8 character;
    u16 jis;
    s32 space;

    UASSERT(199, asciiLength > 0);

    space = asciiLength;

    do {
        if (space-- >= 2) {
            character = *pString;
        } else {
            character = 0;
        }

        if (character > 0x80) {
            jis = (character << 8) | pString[1];

            *pASCII++ = JISToASCII(jis);

            pString += 2;
        } else {
            *pASCII++ = character;

            pString++;
        }
    } while (character);

    if (space > 0) {
        *pASCII = '\0';
    }
}

/*
================
ASCIIStringToJISPadded
================
*/
void ASCIIStringToJISPadded(char *pASCII, u16 *pJIS, s32 jisLength)
{
    s32 space;
    u16 jis;

    UASSERT(263, jisLength > 0);

    space = jisLength;

    while (*pASCII && space) {
        jis = ASCIIToJIS(*pASCII++);
        jis = ((jis & 0xFF) << 8) | ((jis & 0xFF00) >> 8);
        *pJIS++ = jis;
        space--;
    }

    jis = ASCIIToJIS(' ');
    jis = ((jis & 0xFF) << 8) | ((jis & 0xFF00) >> 8);
    while (space) {
        *pJIS++ = jis;
        space--;
    }
}

/*
================
ASCIIStringToJIS
================
*/
void ASCIIStringToJIS(char *pASCII, u16 *pJIS, s32 jisLength)
{
    u16 jis;
    s32 space;

    UASSERT(309, jisLength > 0);

    space = jisLength;

    while (*pASCII && space) {
        jis = ASCIIToJIS(*pASCII++);
        jis = ((jis & 0xFF) << 8) | ((jis & 0xFF00) >> 8);
        *pJIS++ = jis;
        space--;
    }

    if (space > 0) {
        *pJIS = 0;
    }
}

/*
================
JISToASCII
================
*/
char JISToASCII(u16 jis)
{
    u16 *p;
    char ascii;

    p = gAsciiToJISTable;
    ascii = ' ';

    while (*p) {
        if (*p == jis) {
            UASSERT(369, jis == ASCIIToJIS(ascii));

            return ascii;
        }
        ascii++;
        p++;
    }

    return '?';
}

/*
================
ASCIIToJIS
================
*/
u16 ASCIIToJIS(u8 asciiCode)
{
    if (asciiCode >= ' ' && asciiCode < 0x80) {
        return gAsciiToJISTable[asciiCode - ' '];
    } else {
        return 0;
    }
}
