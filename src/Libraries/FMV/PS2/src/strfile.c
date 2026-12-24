// strfile.c -- reads the file of a movie through stream 13

#include "common.h"

static int isStrFileInit = 0;
static int nonBlockReadReq = 0;
static StrFile infile;

/*
================
strFileOpen
================
*/
int strFileOpen(char *filename)
{
    u32 streamNum;
    eStreamState state;

    streamNum = StreamCreateStream(13, 13, 0x40000, STREAM_AUDIO);
    UASSERT(69, 1);    // the compiler worked out the test, so its text is lost

    if (StreamOpenSource(13, filename) == -1) {
        UASSERTTEXT(73, 1==2, filename);
        printf(filename);
        return 0;
    }

    state = StreamGetState(13, 1, NULL);
    if (state) {
        UASSERTTEXT(81, 1==2, filename);
        printf(filename);
        return 0;
    }

    StreamPlay(13, 0);

    return 1;
}

/*
================
strFileClose
================
*/
int strFileClose(void)
{
    StreamStop(13);
    StreamCloseSource(13);
    StreamDestroyStream(13);
    printf("close stream 13\n");
    return 1;
}

/*
================
strFileRead
================
*/
int strFileRead(void *buff, int size)
{
    eStreamState state;    // unused in the original as well: the debug info and the stack frame have it
    s32 count;

    count = StreamPullAudio(13, size, buff);
    if (count == -1) {
        UASSERT(118, 0);
        printf("read failed\n");
        return 0;
    }

    return count;
}
