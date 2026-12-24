// stream_ps2.c -- streams files and sound through the I/O processor

#include "common.h"

char *gStreamStateNames[] = {
    "STREAM_IDLE", "STREAM_ERROR_SOURCE_NOT_FOUND", "STREAM_ERROR_READ_FAIL", "STREAM_ERROR_BAD_SOURCE",
    "STREAM_ERROR_NO_SUCH_FILE", "STREAM_ERROR_NOT_IDLE", "STREAM_ERROR_READING", "STREAM_ERROR_DMA",
    "STREAM_ERROR_BAD_STREAM"
};
static sceSifClientData gStreamsifData;
static eStreamSource gSource;

/*
================
StreamGetStateName
================
*/
char *StreamGetStateName(eStreamState state)
{
    return gStreamStateNames[-state];
}

/*
================
StreamFilenameCopy
================
*/
void StreamFilenameCopy(char *output, char *input)
{
    char c;

    c = *input;
    if (gSource == STREAM_NET) {
        if (c == '/' || c == '\\') {
            input++;
        }
    } else {
        if (gSource == STREAM_CD) {
            if (c != '/' && c != '\\') {
                *output++ = '\\';
            }
        }
    }
    while ((c = *input++) != 0) {
        if (c == '/') {
            c = '\\';
        } else {
            if (c >= 'a' && c <= 'z') {
                c -= 32;
            }
        }
        *output++ = c;
    }
    *output = '\0';
}

/*
================
StreamInit
================
*/
s32 StreamInit(s32 numStreams, s32 numSources, eStreamSource source)
{
    sStreamIRXInitDesc id;

    printf("Initialise the streaming IOP RPC interface\n");

    while (1) {
        if (sceSifBindRpc(&gStreamsifData, 0x80015689, 0) < 0) {
            printf("Could not bind the RPC interface for streaming\n");
            UASSERT(106, 0);
            return -1;
        }
        if (gStreamsifData.serve) {
            break;
        }
    }
    printf("Initialised the streaming IOP RPC interface\n");

    id.streams = numStreams;
    id.sources = numSources;
    id.filesource = source;

    gSource = source;

    sceSifCallRpc(&gStreamsifData, 0, 0, &id, 16, &id, 16, NULL, NULL);

    if (id.streams != numStreams) {
        UASSERT(128, 0);
        return -1;
    }

    return numStreams;
}

/*
================
StreamCreateStream
================
*/
s32 StreamCreateStream(s32 stream, s32 source, s32 size, eStreamType type)
{
    sStreamIRXStreamDesc sd;

    UASSERT(146, 1);    // the compiler worked out the test, so its text is lost

    sd.stream = stream;
    sd.source = source;
    sd.type = type;
    sd.size = size;

    sceSifCallRpc(&gStreamsifData, 1, 0, &sd, 16, &sd, 16, NULL, NULL);

    if (sd.stream < 0) {
        UASSERT(161, 0);
        return -1;
    }

    printf("created stream %d\n", stream);

    return sd.stream;
}

/*
================
StreamDestroyStream
================
*/
s32 StreamDestroyStream(s32 stream)
{
    sStreamIRXStreamNoDesc snd;

    UASSERT(180, 1);    // the compiler worked out the test, so its text is lost

    snd.stream = stream;

    sceSifCallRpc(&gStreamsifData, 2, 0, &snd, 16, &snd, 16, NULL, NULL);

    if (snd.stream < 0) {
        UASSERT(193, 0);
        return -1;
    }

    return snd.stream;
}

/*
================
StreamOpenSource
================
*/
s32 StreamOpenSource(s32 stream, char *pFilename)
{
    sStreamIRXOpenSource os;

    UASSERT(210, 1);    // the compiler worked out the test, so its text is lost

    UASSERTTEXT(214, strlen(pFilename) < STREAM_RPC_PATH_MAX, "Filename too long. See STREAM_RPC_PATH_MAX.");

    os.stream = stream;

    StreamFilenameCopy(os.filename, pFilename);

    sceSifCallRpc(&gStreamsifData, 10, 0, &os, 80, &os, 80, NULL, NULL);

    if (os.stream < 0) {
        UASSERT(229, 0);
        return -1;
    }

    return os.stream;
}

/*
================
StreamCloseSource
================
*/
s32 StreamCloseSource(s32 stream)
{
    sStreamIRXStreamNoDesc snd;

    UASSERT(246, 1);    // the compiler worked out the test, so its text is lost

    snd.stream = stream;

    sceSifCallRpc(&gStreamsifData, 11, 0, &snd, 16, &snd, 16, NULL, NULL);

    if (snd.stream < 0) {
        UASSERT(258, 0);
        return -1;
    }

    return snd.stream;
}

/*
================
StreamGetState
================
*/
eStreamState StreamGetState(s32 stream, s32 block, s32 *percentage)
{
    sStreamIRXStreamState ss;

    UASSERT(274, 1);    // the compiler worked out the test, so its text is lost

    ss.stream = stream;
    ss.block = block;

    sceSifCallRpc(&gStreamsifData, 5, 0, &ss, 16, &ss, 16, NULL, NULL);

    if (ss.stream < 0) {
        UASSERT(288, 0);
        return STREAM_ERROR_SOURCE_NOT_FOUND;
    }

    if (percentage) {
        *percentage = ss.percentage;
    }

    return ss.state;
}

/*
================
StreamGetSize
================
*/
s32 StreamGetSize(s32 stream, char *filename)
{
    sStreamIRXGetSize gs;

    UASSERT(311, 1);    // the compiler worked out the test, so its text is lost

    gs.stream = stream;
    strcpy(gs.filename, filename);

    sceSifCallRpc(&gStreamsifData, 13, 0, &gs, 48, &gs, 48, NULL, NULL);

    if (gs.stream < 0) {
        UASSERT(324, 0);
        return -1;
    }

    return gs.size;
}

/*
================
StreamGetEntrySize
================
*/
s32 StreamGetEntrySize(s32 stream, u32 entry)
{
    sStreamIRXGetEntrySize gs;

    UASSERT(341, 1);    // the compiler worked out the test, so its text is lost

    gs.stream = stream;
    gs.entry = entry;

    sceSifCallRpc(&gStreamsifData, 53, 0, &gs, 16, &gs, 16, NULL, NULL);

    if (gs.stream < 0) {
        UASSERT(354, 0);
        return -1;
    }

    return gs.size;
}

/*
================
StreamReadSource
================
*/
s32 StreamReadSource(s32 stream, char *filename, void *pDst)
{
    sStreamIRXReadSource r;

    UASSERT(369, 1);    // the compiler worked out the test, so its text is lost

    UASSERT(372, MEM_ALIGNED_128BIT(pDst));

    FlushCache(0);

    r.stream = stream;
    strcpy(r.filename, filename);
    r.eeMemLocation = (u32) pDst;

    sceSifCallRpc(&gStreamsifData, 12, 0, &r, 48, &r, 48, NULL, NULL);

    if (r.stream < 0) {
        UASSERT(389, 0);
        return -1;
    }

    return r.stream;
}

/*
================
StreamReadEntrySource
================
*/
s32 StreamReadEntrySource(s32 stream, u32 entry, void *pDst)
{
    sStreamIRXReadEntrySource re;

    UASSERT(404, 1);    // the compiler worked out the test, so its text is lost

    UASSERT(407, MEM_ALIGNED_128BIT(pDst));

    FlushCache(0);

    re.stream = stream;
    re.entry = entry;
    re.eeMemLocation = (u32) pDst;

    sceSifCallRpc(&gStreamsifData, 52, 0, &re, 16, &re, 16, NULL, NULL);

    if (re.stream < 0) {
        UASSERT(424, 0);
        return -1;
    }

    return re.stream;
}

/*
================
StreamOpenFile
================
*/
s32 StreamOpenFile(s32 stream, char *filename)
{
    sStreamIRXOpenSource os;

    UASSERT(441, 1);    // the compiler worked out the test, so its text is lost

    UASSERTTEXT(445, strlen(filename) < STREAM_RPC_PATH_MAX, "Filename too long. See STREAM_RPC_PATH_MAX");

    os.stream = stream;

    StreamFilenameCopy(os.filename, filename);

    printf("sending request for file : %s\n", os.filename);

    sceSifCallRpc(&gStreamsifData, 15, 0, &os, 80, &os, 80, NULL, NULL);

    if (os.stream < 0) {
        UASSERT(462, 0);
        return -1;
    }

    return os.stream;
}

/*
================
StreamCloseFile
================
*/
s32 StreamCloseFile(s32 stream)
{
    sStreamIRXStreamNoDesc snd;

    UASSERT(479, 1);    // the compiler worked out the test, so its text is lost

    snd.stream = stream;

    sceSifCallRpc(&gStreamsifData, 16, 0, &snd, 16, &snd, 16, NULL, NULL);

    if (snd.stream < 0) {
        UASSERT(491, 0);
        return -1;
    }

    return snd.stream;
}

/*
================
StreamReadFile
================
*/
s32 StreamReadFile(s32 stream, u32 start, u32 count, void *pDst)
{
    sStreamIRXReadFile rf;

    UASSERT(508, 1);    // the compiler worked out the test, so its text is lost

    FlushCache(0);

    rf.stream = stream;
    rf.start = start;
    rf.count = count;
    rf.eeMemLocation = (u32) pDst;

    sceSifCallRpc(&gStreamsifData, 17, 0, &rf, 32, &rf, 32, NULL, NULL);

    if (rf.stream < 0) {
        UASSERT(529, 0);
        return -1;
    }

    return rf.stream;
}

/*
================
StreamContinue
================
*/
s32 StreamContinue(s32 stream, u32 count, void *pDst)
{
    sStreamIRXReadFile rf;

    UASSERT(545, 1);    // the compiler worked out the test, so its text is lost

    FlushCache(0);

    rf.stream = stream;
    rf.start = 0;
    rf.count = count;
    rf.eeMemLocation = (u32) pDst;

    sceSifCallRpc(&gStreamsifData, 19, 0, &rf, 32, &rf, 32, NULL, NULL);

    if (rf.stream < 0) {
        UASSERT(566, 0);
        return -1;
    }

    return rf.stream;
}

/*
================
StreamGetFileSize
================
*/
s32 StreamGetFileSize(s32 stream)
{
    sStreamIRXGetFileSize gfs;

    UASSERT(582, 1);    // the compiler worked out the test, so its text is lost

    gfs.stream = stream;

    sceSifCallRpc(&gStreamsifData, 18, 0, &gfs, 16, &gfs, 16, NULL, NULL);

    if (gfs.stream < 0) {
        UASSERT(594, 0);
        return -1;
    }

    return gfs.size;
}

/*
================
StreamGobbleAudio
================
*/
s32 StreamGobbleAudio(s32 stream, s32 bytes)
{
    sStreamIRXGobbleAudio ga;

    UASSERT(612, 1);    // the compiler worked out the test, so its text is lost

    ga.stream = stream;
    ga.bytes = bytes;
    ga.eeMemLocation = 0;

    sceSifCallRpc(&gStreamsifData, 100, 0, &ga, 16, &ga, 16, NULL, NULL);

    if (ga.stream < 0) {
        UASSERT(626, 0);
        return -1;
    }

    return ga.stream;
}

/*
================
StreamPullAudio
================
*/
s32 StreamPullAudio(s32 stream, s32 bytes, void *pData)
{
    sStreamIRXGobbleAudio ga;

    UASSERT(646, 1);    // the compiler worked out the test, so its text is lost

    FlushCache(0);

    ga.stream = stream;
    ga.bytes = bytes;
    ga.eeMemLocation = (u32) pData;

    sceSifCallRpc(&gStreamsifData, 100, 0, &ga, 16, &ga, 16, NULL, NULL);

    if (ga.stream < 0) {
        UASSERT(663, 0);
        return -1;
    }

    return ga.bytes;
}

/*
================
StreamOpenFromBank
================
*/
s32 StreamOpenFromBank(s32 stream, char *filename, u32 *samples, u16 *channels, u16 *rate)
{
    sStreamIRXOpenSource os;

    UASSERT(679, 1);    // the compiler worked out the test, so its text is lost

    UASSERTTEXT(683, strlen(filename) < STREAM_RPC_PATH_MAX, "Filename too long. See STREAM_RPC_PATH_MAX.");

    os.stream = stream;
    strcpy(os.filename, filename);

    sceSifCallRpc(&gStreamsifData, 22, 0, &os, 80, &os, 80, NULL, NULL);

    if (os.stream < 0) {
        printf("STRM: Gobble failed\n");
        __asm__("break 1");

        UASSERT(700, 0);
        return -1;
    }

    if (samples) {
        *samples = os.samples;
    }
    if (channels) {
        *channels = os.channels;
    }
    if (rate) {
        *rate = os.rate;
    }

    return os.stream;
}

/*
================
StreamPlay
================
*/
s32 StreamPlay(s32 stream, s32 loop)
{
    sStreamIRXPlay p;

    UASSERT(722, 1);    // the compiler worked out the test, so its text is lost

    p.stream = stream;
    p.loop = loop;

    sceSifCallRpc(&gStreamsifData, 28, 0, &p, 16, &p, 16, NULL, NULL);

    if (p.stream < 0) {
        UASSERT(734, 0);
        return -1;
    }

    return p.stream;
}

/*
================
StreamStop
================
*/
s32 StreamStop(s32 stream)
{
    sStreamIRXStreamNoDesc snd;

    UASSERT(750, 1);    // the compiler worked out the test, so its text is lost

    snd.stream = stream;

    sceSifCallRpc(&gStreamsifData, 29, 0, &snd, 16, &snd, 16, NULL, NULL);

    if (snd.stream < 0) {
        UASSERT(761, 0);
        return -1;
    }

    return snd.stream;
}

/*
================
StreamGetToc
================
*/
s32 StreamGetToc(s32 stream, sStreamEntry *pEntries)
{
    sStreamIRXReadSource r;

    UASSERT(777, 1);    // the compiler worked out the test, so its text is lost

    UASSERT(780, MEM_ALIGNED_128BIT(pEntries));

    FlushCache(0);

    r.stream = stream;
    r.eeMemLocation = (u32) pEntries;

    sceSifCallRpc(&gStreamsifData, 14, 0, &r, 48, &r, 48, NULL, NULL);

    if (r.stream < 0) {
        UASSERT(796, 0);
        return -1;
    }

    return r.stream;
}
