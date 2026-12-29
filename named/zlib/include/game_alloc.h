/* Memory manager declarations from the game headers. */
typedef enum { false = 0, true = 1 } bool;
typedef unsigned int u32;
typedef void *memHandle;
bool MemDEBUGBlockAllocLo(memHandle *pHandle, u32 size, char *pFilename, u32 lineNum);
void MemDEBUGBlockFree(memHandle *pHandle, char *pFilename, u32 lineNum);
