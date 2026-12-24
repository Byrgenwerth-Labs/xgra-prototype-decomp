// names.h -- constants and macros of the original that no debug record has
//
// Written by hand. The asserts have the text of their conditions, and the code has the values: a name in one is the original's own, and its value is
// proven where the function matches. The headers they stood in aren't known. Add a name here when an assert shows one; don't make one up.

#ifndef HH_NAMES_H
#define HH_NAMES_H

#define TRUE 1
#define FALSE 0

// Memory (Libraries/MEM)
#define MEM_ALIGNED(x) (((u32) (x) & 0xF) == 0)
#define MEM_ALIGNED_32BIT(x) (((u32) (x) & 3) == 0)
#define MEM_ALIGNED_128BIT(x) (((u32) (x) & 0xF) == 0)
#define MEM_ALIGNED_VALUE(x, alignment) (((u32) (x) & ((alignment) - 1)) == 0)
#define MEM_CONTEXT_TYPE_STRING gpMemContextTypeString
#define MEM_TYPE_STRING gpMemTypeString
#define MEM_SIZE_CONTEXT 48                                // sizeof(sMemContext), 44, up to the next multiple of 16
#define MEM_POOL_MIN_SIZE (((pMemVar->minSlack + 15) & ~0xF) + 64)
#define MEM_DEBUG_BLOCK_LOCKED 1
#define MEM_DEBUG_WIPE_FREE 2
#define MEM_DEBUG_WIPE_SLACK 4
#define MEM_DEBUG_CHECK_FREE 0x10
#define MEM_DEBUG_CHECK_SLACK 0x20
#define MEM_DEBUG_WIPE_FREE_VALUE 0xFFFFFFFF
#define MEM_DEBUG_WIPE_INIT_VALUE 0xC7C7C7C7
#define MEM_DEBUG_WIPE_SLACK_VALUE 0xABABABAB
#define MEMFRAG_BLOCK_TYPE_STRING pMemFragBlockTypeStringG
#define MEMFRAG_POOL_TYPE_STRING pMemFragPoolTypeStringG

// Resources, scripts, texts (Libraries/RES, SCRIPT, StringTable, Font, Console, FMV, STREAM, MEMCARD)
#define RES_MAX_PATH 256
#define RES_SUBDIRECTORY "\\RBB\\"
#define RES_GAMECUBE_SUBDIRECTORY "/RBB/"
#define RES_INDEX_NOT_LOADED 1
#define RES_INDEX_NOT_CONSTRUCTED 2
#define SCRIPT_ALIGNED_32BIT(x) (((u32) (x) & 3) == 0)
#define SCRIPT_MAX_STACK_SIZE 40
#define LANGUAGE_ENGLISH 0
#define LANGUAGE_JAPANESE 4
#define LANGUAGE_MAX 5
#define FONT_STATIC_STRING_BUFFER_SIZE 2048
#define CONSOLE_MAGIC 3787
#define CONSOLE_CHAR_BLOCK_SIZE 512                        // a third of it is 170, and Console.c allocates 512
#define FMV_MAX_PATH_CHARS 128
#define STREAM_RPC_PATH_MAX 60
#define MEMCARD_MAX_CARDS 2
#define Z_DATA_ERROR -3                                    // zlib's

// Controllers (Libraries/INPUT). Sony's libpad and Logitech's library have the names in capitals and small letters
#define PAD_MAX_PADS 4
#define PS2_TYPE_ANALOGUE 7
#define InfoModeCurExID 2
#define USBKB_OK 0
#define LG_SUCCESS 0
#define LG_NEW_EFFECTID 0
#define LGERR_DEVICE_LOST 0x80000006
#define LGASYNC_MODE_NOWAIT 1

// Graphics (Libraries/X, Particle, WorldRender)
#define GIF_STAT ((volatile u32 *) 0x10003020)             // the graphics interface's status register; Sony's name
#define LIGHTING_MAX_DYNAMIC_LIGHTS 100
#define LIGHTING_MAX_LIGHTS_IN_NODE 100
#define PARTICLE_XMD_MAX 12
#define PSYS_PSD_MAX 100
#define SHADOW_MAX_VERTS 3000
#define SHADOW_START_TYPE_STRING gpShadowStartTypeString
#define SHADOW_END_TYPE_STRING gpShadowEndTypeString
#define SORTENTRY_START_TYPE_STRING gpSortEntryStartTypeString
#define SORTENTRY_END_TYPE_STRING gpSortEntryEndTypeString
#define WORLDRENDER_START_TYPE_STRING gpWorldRenderStartTypeString
#define WORLDRENDER_END_TYPE_STRING gpWorldRenderEndTypeString
#define WORLD_SORT_MAX_ITEMS 10000
#define SPLINE_ANIM_FLAGS_PAUSED 2
#define MAX_BOIDS_IN_FLOCK 60

// The game (XG4)
#define MAX_CYCLES 4
#define MAX_CONTROL_ATXS 255
#define MAX_REPLAY_CAMERAS 100
#define MAX_SPLITTIMES 4
#define NUM_RIDERS 12
#define NUM_STATS 3
#define AI_MAX_AINODE_BRANCHES 10
#define BIKE_LOD_HIGH 2
#define CYCLE_ANIM_MAX 7
#define CYCLE_START_TYPE_STRING gpCycleStartTypeString
#define CYCLE_END_TYPE_STRING gpCycleEndTypeString
#define COLX_PIP_FAILED 2
#define VEFFECT_POOL_MAX 480
#define VPT_MAX_TEXTURES 4
#define VPT_SEQUENCES_MAX 12
#define WEAPON_LOCKON_TARGETS 18
#define WEAPONSUB_CONTROL_PARENT 0
#define WEAPONSUB_CONTROL_AUTONOMOUS 1

#endif
