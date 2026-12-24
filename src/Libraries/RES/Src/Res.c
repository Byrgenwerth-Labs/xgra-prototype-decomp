// Res.c -- resource blocks: loads and checks them, hands each resource to its constructor, and streams the large ones

#include "common.h"

static inline void ResChainInsertTop(sResStreamHeader *pStreamHeader);
static inline void ResChainRemove(sResStreamHeader *pStreamHeader);

/*
================
ResInit
================
*/
void ResInit(eResPlatform platform, char *pResDirectory)
{
    sResClass *pResVar = &gResVar;

    UASSERT(97, pResVar->bInitialised == FALSE);

    pResVar->bInitialised = true;
    pResVar->flags = 0xFFFFFFFF;

    pResVar->platform = platform;

    switch (platform) {
    case RES_PLATFORM_GB:
        pResVar->pPlatformName = "GB";
        break;
    case RES_PLATFORM_PC:
        pResVar->pPlatformName = "PC";
        break;
    case RES_PLATFORM_AGB:
        pResVar->pPlatformName = "AGB";
        break;
    case RES_PLATFORM_GBC:
        pResVar->pPlatformName = "GBC";
        break;
    case RES_PLATFORM_PS2:
        pResVar->pPlatformName = "PS2";
        break;
    case RES_PLATFORM_PSX:
        pResVar->pPlatformName = "PSX";
        break;
    case RES_PLATFORM_XBOX:
        pResVar->pPlatformName = "XBox";
        break;
    case RES_PLATFORM_GAMECUBE:
        pResVar->pPlatformName = "GameCube";
        break;
    default:
        UASSERT(151, 0);
        break;
    }

    strcpy(pResVar->resDirectory, pResDirectory);
}

/*
================
ResTerm
================
*/
void ResTerm(void)
{
    sResClass *pResVar = &gResVar;

    UASSERT(177, pResVar->bInitialised == TRUE);

    pResVar->bInitialised = false;
}

/*
================
ResDEBUGSetFlags
================
*/
void ResDEBUGSetFlags(u32 flags)
{
    sResClass *pResVar = &gResVar;

    pResVar->flags = flags;
}

/*
================
ResRegisterConstructDaemons
================
*/
void ResRegisterConstructDaemons(sResConstructor *constructorTable, u32 numConstructors)
{
    sResClass *pResVar = &gResVar;

    UASSERT(225, pResVar->bInitialised == TRUE);

    UASSERT(228, constructorTable != NULL);

    UASSERT(231, numConstructors > 0);
    {
        u32 i;
        char *pType;

        pType = "@@@";

        for (i = 0; i < numConstructors; i++) {
            UASSERT(245, strlen(constructorTable[i].type) == 3);

            UASSERT(248, (constructorTable[i].type[0] >= 'A') && (constructorTable[i].type[0] <= 'Z'));
            UASSERT(249, (constructorTable[i].type[1] >= 'A') && (constructorTable[i].type[1] <= 'Z'));
            UASSERT(250, (constructorTable[i].type[2] >= 'A') && (constructorTable[i].type[2] <= 'Z'));

            UASSERT(253, constructorTable[i].pFnConstructDaemon != NULL);

            UASSERT(256, strcmp(constructorTable[i].type, pType) > 0);

            pType = constructorTable[i].type;
        }
    }

    pResVar->pConstructors = constructorTable;
    pResVar->numConstructors = numConstructors;
}

/*
================
ResDispatchConstructDaemon
================
*/
void ResDispatchConstructDaemon(sResIndex *pIndex)
{
    sResClass *pResVar = &gResVar;
    u32 i;

    UASSERT(292, pIndex != NULL);

    UASSERT(295, !((u32)pIndex->pResource & RES_INDEX_NOT_LOADED));

    UASSERT(298, (u32)pIndex->pResource & RES_INDEX_NOT_CONSTRUCTED);

    UASSERT(301, strlen(pIndex->type) == 3);

    if (pResVar->numConstructors == 0) {
        pIndex->pResource = (u32 *) ((int) pIndex->pResource & 0xFFFFFFFD);
    } else {
        for (i = 0; i < pResVar->numConstructors; i++) {
            if (*(int *) pIndex->type == *(int *) pResVar->pConstructors[i].type) {
                UASSERT(318, pResVar->pConstructors[i].version == pIndex->version);

                if (pResVar->pConstructors[i].pFnConstructDaemon) {
                    pIndex->pResource =
                            pResVar->pConstructors[i].pFnConstructDaemon((u32 *) ((int) pIndex->pResource & 0xFFFFFFFC));
                }

                return;
            }
        }

        pIndex->pResource = (u32 *) ((int) pIndex->pResource & 0xFFFFFFFD);
        return;
    }
}

/*
================
ResProcessSection
================
*/
bool ResProcessSection(sResIndex *pIndex, sResSection *pSection, u32 resId)
{
    sResClass *pResVar = &gResVar;
    sResFixup *pResFixups;
    sResFixup *pParentFixups;
    sResFixup *pIntFixups;
    u32 i;
    u32 *pFixup;
    u32 resource;
    u32 checksum;
    u8 *pResource;

    pResource = pSection->pDataStart;

    checksum = ResCalcChecksum(0, (u32 *) pResource, pSection->length);
    if (checksum != pSection->checksum) {
        return false;
    }

    pResFixups = (sResFixup *) pResource;
    pParentFixups = &pResFixups[pSection->numResFixups];
    pIntFixups = &pParentFixups[pSection->numParentFixups];
    pResource = &pResource[pSection->headerLength];

    pResVar->pIndex = pIndex;

    for (i = 0; i < pSection->numIntFixups; i++) {
        pFixup = (u32 *) &pResource[pIntFixups[i].offset];

        *pFixup = (int) pFixup + *pFixup;
    }

    if (pSection->flags & RES_FLAGS_DISCARDABLE) {
        for (i = resId + pSection->numResources; i > resId; i--) {
            ResDispatchConstructDaemon(&pIndex[i - 1]);
        }
    }

    if (!(pSection->flags & RES_FLAGS_DISCARDABLE)) {
        for (i = resId + pSection->numResources; i > resId; i--) {
            if ((int) pIndex[i - 1].pResource & 2) {
                ResDispatchConstructDaemon(&pIndex[i - 1]);
            }
        }
    }

    for (i = 0; i < pSection->numResFixups; i++) {
        pFixup = (u32 *) &pResource[pResFixups[i].offset];

        resource = *pFixup;

        *pFixup = (u32) pIndex[resource].pResource;
    }

    return true;
}

/*
================
ResLoadRBF
================
*/
bool ResLoadRBF(char *pResName, void **ppResLoaded)
{
    sFMFile *pFile = NULL;
    u32 length;
    sResBlock *pResBlock;

    pResBlock = NULL;

    UASSERT(458, pResName != NULL);

    UASSERT(461, strlen(pResName) > 0);

    UASSERT(464, ppResLoaded != NULL);

    UASSERT(467, (*ppResLoaded) == NULL);

    if (!FMOpen(&pFile, pResName, FM_PERMISSION_READ_ONLY)) {
        return false;
    }

    length = FMLength(pFile);
    if (length == 0) {
        FMClose(&pFile);

        return false;
    }

    if (!MemDEBUGBlockAllocHi((memHandle *) &pResBlock, length, __FILE__, 486)) {
        FMClose(&pFile);

        return false;
    }

    if (!FMRead(pFile, pResBlock, length)) {
        FMClose(&pFile);

        MemDEBUGBlockFree((memHandle *) pResBlock, __FILE__, 497);

        return false;
    }

    FMClose(&pFile);

    if (!ResFixupRBF(&pResBlock, ppResLoaded, length)) {
        MemDEBUGBlockFree((memHandle *) pResBlock, __FILE__, 506);

        return false;
    }

    return true;
}

/*
================
ResFixupRBF
================
*/
bool ResFixupRBF(sResBlock **ppResBlock, void **ppResLoaded, u32 length)
{
    sResClass *pResVar = &gResVar;
    sRBFHeader *pHeader;
    sResBlock *pResBlock;
    u32 i;
    u32 checksum;
    u32 compress;

    compress = 0;

    UASSERT(540, ppResBlock != NULL);

    UASSERT(543, (*ppResBlock) != NULL);

    UASSERT(546, ppResLoaded != NULL);

    UASSERT(549, (*ppResLoaded) == NULL);

    pResBlock = *ppResBlock;

    if (pResBlock->magic != 1178751488) {
        if (pResVar->flags & 1) {
            UASSERT(560, 0);
        }

        return false;
    }

    checksum = ResCalcChecksum(0, (u32 *) pResBlock, 8);
    if (checksum != pResBlock->checksum) {
        if (pResVar->flags & 1) {
            UASSERT(574, 0);
        }

        return false;
    }

    pHeader = (sRBFHeader *) (pResBlock + 1);

    checksum = ResCalcChecksum(0, (u32 *) pHeader, 32);
    if (checksum != pHeader->checksum) {
        if (pResVar->flags & 1) {
            UASSERT(591, 0);
        }

        return false;
    }

    checksum = ResCalcChecksum(0, (u32 *) pHeader, length - 16);
    if (checksum != pResBlock->resChecksum) {
        if (pResVar->flags & 1) {
            UASSERT(605, 0);
        }

        return false;
    }
    {
        sResFixup *pResFixups;
        sResFixup *pParentFixups;
        sResFixup *pIntFixups;
        char *pString;
        char *pStringTable;
        u32 *pFixup;
        u32 numStrings;
        u8 *pResource;

        pResFixups = (sResFixup *) (pHeader + 1);
        pParentFixups = &pResFixups[pHeader->numResFixups];
        pIntFixups = &pParentFixups[pHeader->numParentFixups];
        pStringTable = (char *) &pIntFixups[pHeader->numIntFixups];
        pResource = (u8 *) ((int) pResBlock + pHeader->offsetToResource);

        for (i = 0; i < pHeader->numIntFixups; i++) {
            pFixup = (u32 *) &pResource[pIntFixups[i].offset];
            *pFixup = (int) pFixup + *pFixup;
        }

        for (i = 0; i < pHeader->numResFixups; i++) {
            pFixup = (u32 *) &pResource[pResFixups[i].offset];

            pString = pStringTable;
            numStrings = 0;

            while (numStrings != *pFixup && pResource > pString + 3) {
                pString = &pString[strlen(pString) + 1];
                numStrings++;
            }

            *pFixup = (u32) pString;
        }
    }

    compress = pHeader->offsetToResource;

    MemDEBUGBlockCompress((memHandle *) ppResBlock, compress, "X:/Dev/Libraries/RES/Src/Res.C", 664);

    *ppResLoaded = *ppResBlock;

    return true;
}

/*
================
ResCheckHeaders
================
*/
static bool ResCheckHeaders(sResBlock *pResBlock)
{
    u32 checksum;

    if (pResBlock->magic != 1111642624) {
        UASSERTTEXT(694, 0, "Bad magic value in RBB");
        return false;
    }

    checksum = ResCalcChecksum(0, (u32 *) pResBlock, 8);
    if (checksum != pResBlock->checksum) {
        UASSERTTEXT(702, 0, "RBB block failed checksum");
        return false;
    }

    return true;
}

/*
================
ResDecompressBlock
================
*/
static sResBlock *ResDecompressBlock(sResBlock *pResBlock, u8 **ppRBB, u32 length)
{
    s32 error;
    u32 size;
    u32 uncompSize;
    u32 checksum;

    checksum = ResCalcChecksum(0, &pResBlock[1].magic, length - 16);
    if (checksum != pResBlock->resChecksum) {
        return NULL;
    }

    size = (length < pResBlock->size ? pResBlock->size : length) + 2048;

    if (!MemDEBUGBlockExpand((memHandle *) ppRBB, (size - length + 63) & 0xFFFFFFC0, __FILE__,
            731)) {
        UASSERTTEXT(734, 0, "Insufficient memory to expand compressed resource block");
        return (sResBlock *) 0x1;
    }

    MemDEBUGBlockMove32(*ppRBB, pResBlock, 16, __FILE__, 739);

    uncompSize = pResBlock->size;

    error = uncompress(&(*ppRBB)[16], &uncompSize, (Bytef const *) (pResBlock + 1), length - 16);

    pResBlock = (sResBlock *) *ppRBB;

    if (error || uncompSize != pResBlock->size - 16) {
        UASSERTTEXT(755, 0, "Decompression of resource block failed");

        UASSERT(757, error != Z_DATA_ERROR);
        return NULL;
    }

    return pResBlock;
}

/*
================
ResProcessResources
================
*/
static u32 ResProcessResources(sResHeader *pResHeader, sResSection *pResSection, sResIndex *pResIndex, bool *pbStream)
{
    sResBlock *pResBlock = (sResBlock *) pResHeader - 1;
    u32 resProcessed = 0;
    u32 compress;
    u32 i;
    u32 resource;

    for (i = 0; i < pResHeader->numSections; i++) {
        if (pResSection[i].flags & RES_FLAGS_STREAMABLE) {
            *pbStream = true;
        }

        for (resource = resProcessed; resource < resProcessed + pResSection[i].numResources; resource++) {
            pResIndex[resource].pResource =
                    (u32 *) ((int) pResBlock + (((int) pResIndex[resource].pResource & 0xFFFFFFFC) | 2));
        }

        compress = (u32) &pResSection[i].pDataStart[pResSection[i].headerLength];
        pResSection[i].pDataStart = (u8 *) ((int) pResBlock + (int) pResSection[i].pDataStart);

        if (!ResProcessSection(pResIndex, &pResSection[i], resProcessed)) {
            UASSERTTEXT(793, 0, "Failed processing resource");
            return 0;
        }

        resProcessed += pResSection[i].numResources;
    }

    UASSERT(801, resProcessed == pResHeader->numResources);

    if (pResSection[i - 1].flags & RES_FLAGS_DISCARDABLE) {
        compress = pResBlock->size;
    }

    return compress;
}

/*
================
ResPrepareStreamedData
================
*/
static void ResPrepareStreamedData(u8 *pRBB, bool bStream, char *pResName, u32 streamId, sStreamedRes *pStreamData)
{
    sResStreamHeader *pStreamHeader;

    pStreamHeader = (sResStreamHeader *) pRBB;
    pStreamHeader->pLastFileRequested = NULL;
    pStreamHeader->lastRequestAddress = 0;

    if (bStream) {
        char streamName[128];

        pStreamHeader->pStreamData = pStreamData;
        pStreamHeader->streamNumber = streamId;

        strcpy(streamName, pResName);
        streamName[strlen(streamName) - 3] = 'S';
        StreamCreateStream(streamId, streamId, 0x40000, STREAM_DATA);

        StreamOpenSource(streamId, streamName);

        while (pStreamData->dataOffset != 0xFFFFFFFF) {
            pStreamData->dataOffset = pStreamData->dataOffset + (u32) (pRBB + 32);
            pStreamData++;
        }
        pStreamHeader->busy = 0;
    } else {
        pStreamHeader->pStreamData = NULL;
        pStreamHeader->streamNumber = -1;
    }
}

/*
================
ResFindStreamEntry
================
*/
static sStreamedRes *ResFindStreamEntry(u32 pRes, sResStreamHeader *pStreamHeader)
{
    sStreamedRes *pStreamData;

    pStreamData = pStreamHeader->pStreamData;
    while (pStreamData->dataOffset != 0xFFFFFFFF) {
        if (pStreamData->dataOffset == pRes) {
            return pStreamData;
        }

        pStreamData++;
    }
    UASSERTTEXT(873, 0, "Failed to find streamed resource in list");
    return NULL;
}

/*
================
ResLoadBlock
================
*/
static bool ResLoadBlock(char *pResName, void **ppResLoaded, u32 streamId)
{
    sResClass *pResVar = &gResVar;
    sResBlock *pResBlock;
    sResHeader *pResHeader;
    sResSection *pResSection;
    sResIndex *pResIndex;
    sStreamedRes *pStreamData;
    sFMFile *pFile;
    bool bCompressed;
    bool bStream;
    u32 length;
    u32 checksum;
    u32 compress;
    u32 retryCount;
    u8 *pRBB;

    pFile = NULL;

    bCompressed = false;
    bStream = false;

    compress = 0;
    retryCount = 0;

    pRBB = NULL;

    UASSERT(912, pResVar->bInitialised == TRUE);

    *ppResLoaded = NULL;

    if (!FMOpen(&pFile, pResName, FM_PERMISSION_READ_ONLY)) {
        UASSERT(921, 0);
        return false;
    }

    length = FMLength(pFile);
    if (length == 0) {
        UASSERT(930, 0);
        FMClose(&pFile);
        return false;
    }

retry:
    if (!MemDEBUGBlockAllocHiAlign((memHandle *) &pRBB, length, 2048, "X:/Dev/Libraries/RES/Src/Res.C", 943)) {
        UASSERTTEXT(946, 0, "No memory available to load resource");
        FMClose(&pFile);
        return false;
    }

    if (!FMSeek(pFile, 0, FM_SEEK_MODE_FROM_START)) {
        UASSERT(956, 0);
        goto failed;
    }

    if (!FMReadDirect(pFile, pRBB, length)) {
        UASSERT(964, 0);
        goto failed;
    }

    pResBlock = (sResBlock *) pRBB;

    if (!ResCheckHeaders(pResBlock)) {
        goto failed;
    }

    if (pResBlock->size != length) {
        bCompressed = true;
    }

    if (bCompressed) {
        pResBlock = ResDecompressBlock(pResBlock, &pRBB, length);
        if (!((int) pResBlock & 0xFFFFFFFE)) {
            if (!pResBlock) {
                goto failed;
            } else {
                MemDEBUGBlockFree((memHandle *) &pRBB, "X:/Dev/Libraries/RES/Src/Res.C", 996);
                return false;
            }
        }
    }

    pResHeader = (sResHeader *) (pResBlock + 1);
    pResSection = (sResSection *) (pResHeader + 1);
    pResIndex = (sResIndex *) &pResSection[pResHeader->numSections];

    if (bCompressed == false) {
        checksum = ResCalcChecksum(0, (u32 *) pResHeader, (u32) (pResSection->pDataStart - 16));
        if (checksum != pResBlock->resChecksum) {
            UASSERT(1019, 0);
            goto failed;
        }
    }

    checksum = ResCalcChecksum(0, (u32 *) pResHeader, 16);
    if (checksum != pResHeader->checksum) {
        UASSERT(1028, 0);
        goto failed;
    }

    compress = ResProcessResources(pResHeader, pResSection, pResIndex, &bStream);
    if (compress == 0) {
        goto failed;
    }

    FMClose(&pFile);
    goto loaded;

failed:
    MemDEBUGBlockFree((memHandle *) &pRBB, "X:/Dev/Libraries/RES/Src/Res.C", 1047);
    retryCount++;
    if (retryCount % 6 == 0) {
        if (pResVar->pFnRetryCallback) {
            pResVar->pFnRetryCallback();
        }
    }
    goto retry;

loaded:
    if (pResBlock->size == compress) {
        MemDEBUGBlockFree((memHandle *) &pRBB, "X:/Dev/Libraries/RES/Src/Res.C", 1068);
        *ppResLoaded = NULL;
    } else {
        pStreamData =
                (sStreamedRes *) &pResSection[pResHeader->numSections
                - 1].pDataStart[pResSection[pResHeader->numSections - 1].length];

        compress -= 32;

        MemDEBUGBlockCompress((memHandle *) &pRBB, compress, "X:/Dev/Libraries/RES/Src/Res.C", 1078);

        *ppResLoaded = pRBB + 32;

        ResPrepareStreamedData(pRBB, bStream, pResName, streamId, pStreamData);
    }

    return true;
}

/*
================
ResLoad
================
*/
bool ResLoad(char *pResName, void **ppResLoaded, u32 streamId)
{
    sResClass *pResVar = &gResVar;
    char resPath[256];

    UASSERT(1107, pResVar->bInitialised == TRUE);

    UASSERT(1110, pResName != NULL);

    UASSERT(1113, strlen(pResName) > 0);

    UASSERT(1116, ppResLoaded != NULL);

    UASSERT(1119, strlen(pResVar->resDirectory) < RES_MAX_PATH);
    strcpy(resPath, pResVar->resDirectory);

    UASSERT(1123, (strlen(resPath) + strlen(pResName)) < RES_MAX_PATH);
    strcat(resPath, pResName);

    if (gResVar.pPlatformName == "GameCube") {
        UASSERT(1129, (strlen(resPath) + sizeof(RES_GAMECUBE_SUBDIRECTORY)) < RES_MAX_PATH);
        strcat(resPath, "/RBB/");
    } else {
        UASSERT(1135, (strlen(resPath) + sizeof(RES_SUBDIRECTORY)) < RES_MAX_PATH);
        strcat(resPath, "\\RBB\\");
    }

    UASSERT(1140, (strlen(resPath) + strlen(pResVar->pPlatformName)) < RES_MAX_PATH);
    strcat(resPath, pResVar->pPlatformName);

    if (gResVar.pPlatformName == "GameCube") {
        UASSERT(1146, (strlen(resPath) + sizeof("/")) < RES_MAX_PATH);
        strcat(resPath, "/");
    } else {
        UASSERT(1153, (strlen(resPath) + sizeof("\\")) < RES_MAX_PATH);
        strcat(resPath, "\\");
    }

    UASSERT(1158, (strlen(resPath) + strlen(pResName)) < RES_MAX_PATH);
    strcat(resPath, pResName);

    UASSERT(1162, resPath[(strlen(resPath) - 4)] == '.');
    strcpy(&resPath[strlen(resPath) - 3], "RBB");

    return ResLoadBlock(resPath, ppResLoaded, streamId);
}

/*
================
ResStreamLoad
================
*/
bool ResStreamLoad(void *pParent, void **ppResLoaded, u8 *pRBB)
{
    sResClass *pResVar = &gResVar;
    sResBlock *pResBlock;
    sResHeader *pResHeader;
    sResSection *pResSection;
    sResIndex *pResIndex;
    sResStreamHeader *pStreamHeader;
    eStreamState eState;
    sFMFile *pFile;
    bool bCompressed;
    bool bStream;
    bool bAlloc;
    u32 length;
    u32 checksum;
    u32 compress;
    u32 retryCount;
    u32 streamEntry;

    pFile = NULL;

    bCompressed = false;
    bStream = false;
    bAlloc = false;

    compress = 0;
    retryCount = 0;

    UASSERT(1243, pResVar->bInitialised == TRUE);

    streamEntry = (u32) *ppResLoaded;

    pStreamHeader = (sResStreamHeader *) ((int) pParent - 32);

    eState = StreamGetState(pStreamHeader->streamNumber, 0, NULL);

    switch (streamEntry & 3) {
    case 0:
        return true;
    case 1:
        if (pStreamHeader->busy) {
            return false;
        }
        if (eState) {
            return false;
        }

        *ppResLoaded = (void *) ((streamEntry & 0xFFFFFFFC) | 2);

        streamEntry >>= 2;

        if (!pRBB) {
            length = StreamGetEntrySize(pStreamHeader->streamNumber, streamEntry);

            if (!MemDEBUGBlockAllocHiAlign((memHandle *) &pRBB, length, 2048, "X:/Dev/Libraries/RES/Src/Res.C", 1287)) {
                UASSERTTEXT(1290, 0, "No memory available to load streamed resource");
                *ppResLoaded = (void *) ((streamEntry << 2) | 1);
                return false;
            }
            bAlloc = true;
        }

        pStreamHeader->length = length;

        if (StreamReadEntrySource(pStreamHeader->streamNumber, streamEntry, pRBB) == -1) {
            UASSERTTEXT(1307, 0, "Failed to start stream load");
            *ppResLoaded = (void *) ((streamEntry << 2) | 1);
            goto failed;
        }

        pStreamHeader->pLastFileRequested = ResFindStreamEntry((u32) ppResLoaded, pStreamHeader);
        UASSERT(1313, pStreamHeader->pLastFileRequested);
        pStreamHeader->lastRequestAddress = (s32) pRBB;
        pStreamHeader->allocated = bAlloc;

        ResChainInsertTop(pStreamHeader);
        pStreamHeader->busy = 1;
        break;
    case 2:
        if (eState < STREAM_IDLE) {
            UASSERTTEXT(1331, 0, "Error reading stream");
            *ppResLoaded = (void *) ((streamEntry & 0xFFFFFFFC) | 1);
            return false;
        }

        bAlloc = pStreamHeader->allocated != 0;

        if (eState == STREAM_IDLE) {
            UASSERT(1342, pStreamHeader->pLastFileRequested);
            if (pStreamHeader->pLastFileRequested->dataOffset != ppResLoaded) {
                UASSERTTEXT(1345, 0, "Found loading wrong entry !");
                if (!pRBB) {
                    pRBB = (u8 *) pStreamHeader->lastRequestAddress;
                }
                goto failed;
            }

            if (pRBB) {
                if (pRBB != pStreamHeader->lastRequestAddress) {
                    UASSERTTEXT(1360, 0, "Found loading to different address !");
                    pRBB = (u8 *) pStreamHeader->lastRequestAddress;
                    goto failed;
                }
            } else {
                pRBB = (u8 *) pStreamHeader->lastRequestAddress;
            }

            pResBlock = (sResBlock *) pRBB;

            if (!ResCheckHeaders(pResBlock)) {
                goto failed;
            }

            pResHeader = (sResHeader *) (pResBlock + 1);
            pResSection = (sResSection *) (pResHeader + 1);
            pResIndex = (sResIndex *) &pResSection[pResHeader->numSections];

            checksum = ResCalcChecksum(0, (u32 *) pResHeader, (u32) (pResSection->pDataStart - 16));
            if (checksum != pResBlock->resChecksum) {
                UASSERT(1398, 0);
                goto failed;
            }

            checksum = ResCalcChecksum(0, (u32 *) pResHeader, 16);
            if (checksum != pResHeader->checksum) {
                UASSERT(1406, 0);
                goto failed;
            }

            compress = ResProcessResources(pResHeader, pResSection, pResIndex, &bStream);
            if (compress == 0) {
                goto failed;
            }

            if (pResSection[pResHeader->numSections - 1].numParentFixups) {
                u32 numParentFixups;
                sResFixup *pFixup;
                u32 *pPtr;

                pResSection = &pResSection[pResHeader->numSections - 1];
                numParentFixups = pResSection->numParentFixups;
                pFixup = (sResFixup *) pResSection->pDataStart;
                pFixup = &pFixup[pResSection->numResFixups];

                while (numParentFixups--) {
                    pPtr = (u32 *) (pResSection->pDataStart + pFixup->offset + pResSection->headerLength);
                    *pPtr += (u32) pParent;
                    pFixup++;
                }
            }

            compress -= 32;
            if (bAlloc) {
                MemDEBUGBlockCompress((memHandle *) &pRBB, compress, "X:/Dev/Libraries/RES/Src/Res.C", 1441);
                *ppResLoaded = pRBB + 32;
            } else {
                *ppResLoaded = pRBB + compress + 32;
            }

            ResChainRemove(pStreamHeader);
            pStreamHeader->busy = 0;

            pStreamHeader = (sResStreamHeader *) pRBB;
            pStreamHeader->allocated = bAlloc;
        }

        break;
    }

    return true;

failed:
    if (bAlloc) {
        MemDEBUGBlockFree((memHandle *) &pRBB, "X:/Dev/Libraries/RES/Src/Res.C", 1465);
    }
    *ppResLoaded = (void *) ((streamEntry & 0xFFFFFFFC) | 1);
    return false;
}

/*
================
ResStreamFree
================
*/
bool ResStreamFree(void *pParent, void **ppResLoaded)
{
    sResStreamHeader *pStreamHeader;
    sResStreamHeader *pStreamHeader2;
    sStreamedRes *pStreamData;
    eStreamState eState;
    bool bAlloc;
    u32 streamEntry;

    streamEntry = (u32) *ppResLoaded;

    pStreamHeader = (sResStreamHeader *) ((int) pParent - 32);
    pStreamHeader2 = (sResStreamHeader *) (*ppResLoaded - 32);

    pStreamData = ResFindStreamEntry((u32) ppResLoaded, pStreamHeader);

    UASSERTTEXT(1500, pStreamData, "Streamed resource item not found to free");

    eState = StreamGetState(pStreamHeader->streamNumber, 0, NULL);

    switch (streamEntry & 3) {
    case 2:
        if (eState) {
            return false;
        }
        pStreamHeader->busy = 0;
        ResChainRemove(pStreamHeader);
        // fall through
    case 0:
        bAlloc = pStreamHeader2->allocated != 0;

        if (bAlloc) {
            MemDEBUGBlockFree((memHandle *) &pStreamHeader2, __FILE__, 1527);
        }
        *ppResLoaded = (void *) pStreamData->original;

        return true;
    case 1:
        return true;
    }

    return true;
}

/*
================
ResFree
================
*/
void ResFree(void **ppResBlock)
{
    void **trouble = NULL;
    sResStreamHeader *pStreamHeader;
    eStreamState eState;

    pStreamHeader = *ppResBlock;
    pStreamHeader--;

    if (pStreamHeader->streamNumber != -1) {
        sStreamedRes *pStreamData = pStreamHeader->pStreamData;

        while (pStreamData->dataOffset != 0xFFFFFFFF) {
            u32 pStreamedItem = *(u32 *) pStreamData->dataOffset;

            if (!(pStreamedItem & 3)) {
                if (!ResStreamFree(*ppResBlock, (void **) pStreamData->dataOffset)) {
                    UASSERT(1579, trouble == NULL);
                    trouble = (void **) pStreamData->dataOffset;
                }
            }
            pStreamData++;
        }
    }

    if (trouble) {
        eState = StreamGetState(pStreamHeader->streamNumber, 1, NULL);
        ResStreamFree(*ppResBlock, trouble);
    }

    if (pStreamHeader->streamNumber != -1) {
        StreamCloseSource(pStreamHeader->streamNumber);
        StreamDestroyStream(pStreamHeader->streamNumber);
    }

    MemDEBUGBlockFree((memHandle *) &pStreamHeader, "X:/Dev/Libraries/RES/Src/Res.C", 1602);
    *ppResBlock = NULL;
}

/*
================
ResFixup
================
*/
void *ResFixup(u32 indexNum)
{
    sResClass *pResVar = &gResVar;
    sResIndex *pIndex;

    pIndex = &pResVar->pIndex[indexNum];

    UASSERT(1627, !((u32)pIndex->pResource & RES_INDEX_NOT_LOADED));

    if ((int) pIndex->pResource & 2) {
        ResDispatchConstructDaemon(pIndex);
    }

    return pIndex->pResource;
}

/*
================
ResCalcChecksum
================
*/
u32 ResCalcChecksum(u32 currentCheckSum, u32 *pData, u32 size)
{
    u32 i;
    u32 loop;

    UASSERT(1656, pData != NULL);

    UASSERT(1659, size > 0);

    UASSERT(1662, MEM_ALIGNED_32BIT(size));

    loop = size >> 2;

    for (i = 0; i < loop; i++) {
        currentCheckSum ^= *pData;

        pData++;
    }

    return currentCheckSum;
}

/*
================
ResInstallBlock
================
*/
bool ResInstallBlock(u8 *pRes, u32 length, void **ppResLoaded)
{
    sResClass *pResVar = &gResVar;
    sResBlock *pResBlock;
    sResHeader *pResHeader;
    sResSection *pResSection;
    sResIndex *pResIndex;
    bool bCompressed;
    bool bStream;
    u32 checksum;
    u32 compress;
    u32 retryCount;
    u8 *pRBB;

    compress = 0;
    retryCount = 0;

    pRBB = NULL;

    UASSERT(1709, pResVar->bInitialised == TRUE);

    *ppResLoaded = NULL;

retry:
    if (!MemDEBUGBlockAllocHiAlign((memHandle *) &pRBB, length, 2048, "X:/Dev/Libraries/RES/Src/Res.C", 1721)) {
        UWarningMsg("MemAllocHiAlign failed - aborting", "X:/Dev/Libraries/RES/Src/Res.C", 1723);

        return false;
    }

    memcpy(pRBB, pRes, length);

    pResBlock = (sResBlock *) pRBB;

    if (!ResCheckHeaders(pResBlock)) {
        goto failed;
    }

    if (pResBlock->size != length) {
        bCompressed = true;
    } else {
        bCompressed = false;
    }

    if (bCompressed) {
        pResBlock = ResDecompressBlock(pResBlock, &pRBB, length);
        if (!((int) pResBlock & 0xFFFFFFFE)) {
            if (!pResBlock) {
                goto failed;
            } else {
                MemDEBUGBlockFree((memHandle *) &pRBB, "X:/Dev/Libraries/RES/Src/Res.C", 1763);
                return false;
            }
        }
    }

    pResHeader = (sResHeader *) (pResBlock + 1);
    pResSection = (sResSection *) (pResHeader + 1);
    pResIndex = (sResIndex *) &pResSection[pResHeader->numSections];

    if (bCompressed == false) {
        checksum = ResCalcChecksum(0, (u32 *) pResHeader, (u32) (pResSection->pDataStart - 16));
        if (checksum != pResBlock->resChecksum) {
            UWarningMsg("Block checksum failed - retrying", "X:/Dev/Libraries/RES/Src/Res.C", 1786);

            MemDEBUGBlockFree((memHandle *) &pRBB, "X:/Dev/Libraries/RES/Src/Res.C", 1788);
            goto failed;
        }
    }

    checksum = ResCalcChecksum(0, (u32 *) pResHeader, 16);
    if (checksum != pResHeader->checksum) {
        UWarningMsg("Resource header checksum failed - retrying", "X:/Dev/Libraries/RES/Src/Res.C", 1798);

        MemDEBUGBlockFree((memHandle *) &pRBB, "X:/Dev/Libraries/RES/Src/Res.C", 1800);
        goto failed;
    }

    compress = ResProcessResources(pResHeader, pResSection, pResIndex, &bStream);
    if (compress == 0) {
        goto failed;
    }

    goto loaded;

failed:
    MemDEBUGBlockFree((memHandle *) &pRBB, "X:/Dev/Libraries/RES/Src/Res.C", 1818);
    retryCount++;
    if (retryCount % 6 == 0) {
        if (pResVar->pFnRetryCallback) {
            pResVar->pFnRetryCallback();
        }
    }
    goto retry;

loaded:
    if (pResBlock->size == compress) {
        MemDEBUGBlockFree((memHandle *) &pRBB, "X:/Dev/Libraries/RES/Src/Res.C", 1838);
    } else {
        compress -= 32;

        MemDEBUGBlockCompress((memHandle *) &pRBB, compress, "X:/Dev/Libraries/RES/Src/Res.C", 1844);
    }

    *ppResLoaded = pRBB + 32;
    {
        sResStreamHeader *pStreamHeader;

        pStreamHeader = (sResStreamHeader *) pRBB;
        pStreamHeader->pLastFileRequested = NULL;
        pStreamHeader->lastRequestAddress = 0;
        pStreamHeader->pStreamData = NULL;
        pStreamHeader->streamNumber = -1;
    }

    return true;
}

sResClass gResVar;

/*
================
ResChainInsertTop
================
*/
static inline void ResChainInsertTop(sResStreamHeader *pStreamHeader)
{
    sResClass *pResVar = &gResVar;

    if (pResVar->pPendingChain) {
        pResVar->pPendingChain->pPrev = pStreamHeader;
    }
    pStreamHeader->pNext = pResVar->pPendingChain;
    pStreamHeader->pPrev = NULL;
    pResVar->pPendingChain = pStreamHeader;
    pStreamHeader->inChain = 1;
}

/*
================
ResChainRemove
================
*/
static inline void ResChainRemove(sResStreamHeader *pStreamHeader)
{
    sResClass *pResVar = &gResVar;
    sResStreamHeader *pNext = pStreamHeader->pNext;
    sResStreamHeader *pPrev = pStreamHeader->pPrev;

    if (pStreamHeader->inChain == 0) {
        return;
    }
    if (pNext) {
        pNext->pPrev = pPrev;
    }
    if (pPrev) {
        pPrev->pNext = pNext;
    } else {
        pResVar->pPendingChain = pNext;
    }
    pStreamHeader->inChain = 0;
}
