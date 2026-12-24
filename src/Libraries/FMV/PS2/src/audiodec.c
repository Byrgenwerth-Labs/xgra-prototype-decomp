// audiodec.c -- the movie player's audio: a ring buffer of samples that the IOP plays (from Sony's sample code)

#include "common.h"
#include "maths/inc/vecmat.h"

static void iopGetArea(int *pd0, int *d0, int *pd1, int *d1, AudioDec *ad, int pos);
static int sendToIOP2area(int pd0, int d0, int pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1);
static int sendToIOP(int dst, u_char *src, int size);
static void changeMasterVolume(u_int val);
static void changeInputVolume(u_int val);

/*
================
audioDecCreate
================
*/
int audioDecCreate(AudioDec *ad, u_char *buff, int buffSize, int iopBuff, int iopBuffSize, u_char *zeroBuff,
        int iopZeroBuff, int zeroBuffSize)
{
    ad->state = 0;
    ad->hdrCount = 0;
    ad->data = buff;
    ad->put = 0;
    ad->count = 0;
    ad->size = buffSize;
    ad->totalBytes = 0;
    ad->totalBytesSent = 0;

    ad->iopBuffSize = iopBuffSize;
    ad->iopLastPos = 0;
    ad->iopPausePos = 0;

    ad->iopBuff = iopBuff;

    ad->iopZero = iopZeroBuff;
    ad->iopZeroSize = zeroBuffSize;

    memset(zeroBuff, 0, zeroBuffSize);
    sendToIOP(ad->iopZero, zeroBuff, zeroBuffSize);

    changeMasterVolume(0x3FFF);

    return 1;
}

/*
================
audioDecDelete
================
*/
int audioDecDelete(AudioDec *ad)
{
    changeMasterVolume(0);

    return 1;
}

/*
================
audioDecPause
================
*/
void audioDecPause(AudioDec *ad)
{
    int ret;

    ad->state = 3;

    changeInputVolume(0);

    ret = sceSdRemote(1, 0x80E0, 0, 2, 0, 0) & 0xFFFFFF;

    ad->iopPausePos = ret - ad->iopBuff;

    sceSdRemote(1, 0x80D0, 0, 0, ad->iopZero, 0x4000, ad->iopZeroSize);
}

/*
================
audioDecResume
================
*/
void audioDecResume(AudioDec *ad)
{
    changeInputVolume(0x7FFF);

    sceSdRemote(1, 0x80E0, 0, 19, ad->iopBuff, ad->iopBuffSize / 1024 * 1024, ad->iopBuff + ad->iopPausePos);

    ad->state = 2;
}

/*
================
audioDecStart
================
*/
void audioDecStart(AudioDec *ad)
{
    audioDecResume(ad);
}

/*
================
audioDecReset
================
*/
void audioDecReset(AudioDec *ad)
{
    audioDecPause(ad);

    ad->state = 0;
    ad->hdrCount = 0;
    ad->put = 0;
    ad->count = 0;
    ad->totalBytes = 0;
    ad->totalBytesSent = 0;
    ad->iopLastPos = 0;
    ad->iopPausePos = 0;
}

/*
================
audioDecBeginPut
================
*/
void audioDecBeginPut(AudioDec *ad, u_char **ptr0, int *len0, u_char **ptr1, int *len1)
{
    int len;

    if (ad->state == 0) {
        *ptr0 = ad->sshd.id + ad->hdrCount;
        *len0 = 40 - ad->hdrCount;
        *ptr1 = ad->data;
        *len1 = ad->size;
    } else {
        len = ad->size - ad->count;

        if (len <= ad->size - ad->put) {
            *ptr0 = &ad->data[ad->put];
            *len0 = len;
            *ptr1 = NULL;
            *len1 = 0;
        } else {
            *ptr0 = &ad->data[ad->put];
            *len0 = ad->size - ad->put;
            *ptr1 = ad->data;
            *len1 = len - (ad->size - ad->put);
        }
    }
}

/*
================
audioDecEndPut
================
*/
void audioDecEndPut(AudioDec *ad, int size)
{
    if (ad->state == 0) {
        int hdr_add = (unsigned int) (40 - ad->hdrCount) > size ? size : 40 - ad->hdrCount;

        ad->hdrCount += hdr_add;

        if (ad->hdrCount >= 40U) {
            ad->state = 1;

            printf("-------- audio information --------------------\n");
            printf("[%c%c%c%c]\nheader size:                            %d\ntype(0:PCM big, 1:PCM little, 2:ADPCM): %d\nsampling rate:                          %dHz\nchannels:                               %d\ninterleave size:                        %d\ninterleave start block address:         %d\ninterleave end block address:           %d\n", ad->sshd.id[0], ad->sshd.id[1], ad->sshd.id[2], ad->sshd.id[3], ad->sshd.size, ad->sshd.type, ad->sshd.rate, ad->sshd.ch, ad->sshd.interSize, ad->sshd.loopStart, ad->sshd.loopEnd);

            printf("[%c%c%c%c]\ndata size:                              %d\n", ad->ssbd.id[0], ad->ssbd.id[1],
                    ad->ssbd.id[2], ad->ssbd.id[3], ad->ssbd.size);
        }

        size -= hdr_add;
    }
    ad->put = (ad->put + size) % ad->size;
    ad->count += size;
    ad->totalBytes += size;
}

/*
================
audioDecIsPreset
================
*/
int audioDecIsPreset(AudioDec *ad)
{
    return ad->totalBytesSent >= ad->iopBuffSize;
}

/*
================
audioDecSendToIOP
================
*/
int audioDecSendToIOP(AudioDec *ad)
{
    int pd0;
    int pd1;
    int d0;
    int d1;
    u_char *ps0;
    u_char *ps1;
    int s0;
    int s1;
    int count_sent;
    int countAdj;
    int pos;

    count_sent = 0;

    pos = 0;

    switch (ad->state) {
    case 0:
        return 0;
        break;
    case 1:
        pd0 = ad->iopBuff + ad->totalBytesSent % ad->iopBuffSize;
        d0 = ad->iopBuffSize - ad->totalBytesSent;
        pd1 = 0;
        d1 = 0;
        break;
    case 2:
        pos = (sceSdRemote(1, 0x8100, 0) & 0xFFFFFF) - ad->iopBuff;

        iopGetArea(&pd0, &d0, &pd1, &d1, ad, pos);
        break;
    case 3:
        return 0;
        break;
    }
    ps0 = &ad->data[(ad->put - ad->count + ad->size) % ad->size];
    ps1 = ad->data;

    countAdj = ad->count / 1024 * 1024;

    s0 = MIN(countAdj, &ad->data[ad->size] - ps0);
    s1 = countAdj - s0;

    if (d0 + d1 >= 1024 && s0 + s1 >= 1024) {
        count_sent = sendToIOP2area(pd0, d0, pd1, d1, ps0, s0, ps1, s1);
    }

    ad->count -= count_sent;

    ad->totalBytesSent += count_sent;
    ad->iopLastPos = (ad->iopLastPos + count_sent) % ad->iopBuffSize;

    return count_sent;
}

/*
================
iopGetArea
================
*/
static void iopGetArea(int *pd0, int *d0, int *pd1, int *d1, AudioDec *ad, int pos)
{
    int len = (pos + ad->iopBuffSize - ad->iopLastPos - 1024) % ad->iopBuffSize;
    int diff;

    diff = pos - ad->iopLastPos;

    if (diff >= 0 && diff < 1024) {
        *pd0 = ad->iopBuff;
        *d0 = 0;
        *pd1 = ad->iopBuff;
        *d1 = 0;
    } else {
        len = len / 1024 * 1024;

        if (len <= ad->iopBuffSize - ad->iopLastPos) {
            *pd0 = ad->iopBuff + ad->iopLastPos;
            *d0 = len;
            *pd1 = 0;
            *d1 = 0;
        } else {
            *pd0 = ad->iopBuff + ad->iopLastPos;
            *d0 = ad->iopBuffSize - ad->iopLastPos;
            *pd1 = ad->iopBuff;
            *d1 = len - (ad->iopBuffSize - ad->iopLastPos);
        }
    }
}

/*
================
sendToIOP2area
================
*/
static int sendToIOP2area(int pd0, int d0, int pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1)
{
    if (d0 + d1 < s0 + s1) {
        int diff = s0 + s1 - (d0 + d1);

        if (diff >= s1) {
            s0 -= diff - s1;
            s1 = 0;
        } else {
            s1 -= diff;
        }
    }

    if (s0 >= d0) {
        sendToIOP(pd0, ps0, d0);
        sendToIOP(pd1, &ps0[d0], s0 - d0);
        sendToIOP(pd1 + s0 - d0, ps1, s1);
    } else {
        if (s1 >= d0 - s0) {
            sendToIOP(pd0, ps0, s0);
            sendToIOP(pd0 + s0, ps1, d0 - s0);
            sendToIOP(pd1, &ps1[d0] - s0, s1 - (d0 - s0));
        } else {
            sendToIOP(pd0, ps0, s0);
            sendToIOP(pd0 + s0, ps1, s1);
        }
    }
    return s0 + s1;
}

/*
================
sendToIOP
================
*/
static int sendToIOP(int dst, u_char *src, int size)
{
    sceSifDmaData transData;
    int did;

    if (size <= 0) {
        return 0;
    }

    transData.data = src;
    transData.addr = dst;
    transData.size = size;
    transData.mode = 0;
    FlushCache(0);

    did = sceSifSetDma(&transData, 1);

    while (sceSifDmaStat(did) >= 0) {
    }

    return size;
}

/*
================
changeMasterVolume
================
*/
static void changeMasterVolume(u_int val)
{
    int i;

    for (i = 0; i < 2; i++) {
        sceSdRemote(1, 0x8010, i | 0x980, val);
        sceSdRemote(1, 0x8010, i | 0xA80, val);
    }
}

/*
================
changeInputVolume
================
*/
static void changeInputVolume(u_int val)
{
    sceSdRemote(1, 0x8010, 3968, val);
    sceSdRemote(1, 0x8010, 0x1080, val);
}
