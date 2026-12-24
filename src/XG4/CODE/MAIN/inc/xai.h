// xai.h -- the AI's nodes on the track

#ifndef XAI_H
#define XAI_H

/*
================
XAINodeGetFlaggedNode
================
*/
static inline sAINode *XAINodeGetFlaggedNode(int flags)
{
    int i;
    sAINodes *pAINodes;
    sAINode *pAINodeFound;

    pAINodeFound = NULL;

    pAINodes = gAIVar.pAINodes;

    for (i = 0; i < pAINodes->numberOfNodes; i++) {
        sAINode *pAINode;

        pAINode = pAINodes->pAINodeList[i];

        if (pAINode->flags == flags) {
            pAINodeFound = pAINode;
            break;
        }
    }

    if (!pAINodeFound) {
        UASSERT(683, pAINodeFound);

        // no node has these flags: one of two fixed ones stands in
        if (flags == 1) {
            return pAINodes->pAINodeList[62];
        }

        if (flags == 2) {
            return pAINodes->pAINodeList[63];
        }
    }

    return pAINodeFound;
}

#endif
