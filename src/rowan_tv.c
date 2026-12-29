#include "global.h"
#include "bg.h"
#include "dma3.h"
#include "fieldmap.h"
#include "field_screen_effect.h"
#include "gpu_regs.h"
#include "main.h"
#include "malloc.h"
#include "palette.h"
#include "rowan_tv.h"
#include "scanline_effect.h"
#include "sprite.h"
#include "script.h"
#include "sound.h"
#include "task.h"
#include "text.h"
#include "constants/characters.h"
#include "constants/songs.h"
#include "gba/io_reg.h"

extern const u8 TwinleafTown_PlayersHouse_2F_EventScript_RowanTvOutro[];

#define ROWAN_TV_BG_SCANLINES          1
#define ROWAN_TV_BG_FRAME              2
#define ROWAN_TV_BG_PICTURE            3

#define ROWAN_TV_TILEMAP_WIDTH        32
#define ROWAN_TV_TILEMAP_HEIGHT       32
#define ROWAN_TV_TILEMAP_SIZE         0x800

#define ROWAN_TV_IMAGE_WIDTH_TILES    30
#define ROWAN_TV_IMAGE_HEIGHT_TILES   20
#define ROWAN_TV_IMAGE_TILE_COUNT     (ROWAN_TV_IMAGE_WIDTH_TILES * ROWAN_TV_IMAGE_HEIGHT_TILES)

#define ROWAN_TV_TEXT_COLUMNS         4
#define ROWAN_TV_TEXT_ROWS            4
#define ROWAN_TV_TEXT_SPRITE_COUNT    (ROWAN_TV_TEXT_COLUMNS * ROWAN_TV_TEXT_ROWS)
#define ROWAN_TV_TEXT_SPRITE_SIZE     0x400
#define ROWAN_TV_TEXT_SPRITE_TILES    (ROWAN_TV_TEXT_SPRITE_SIZE / 32)
#define ROWAN_TV_TEXT_SPRITE_LEFT     32
#define ROWAN_TV_TEXT_SPRITE_TOP      (ROWAN_TV_TEXT_TOP + 16)
#define ROWAN_TV_TEXT_SPRITE_WIDTH    64
#define ROWAN_TV_TEXT_SPRITE_HEIGHT   32

#define ROWAN_TV_SCREEN_LEFT          13
#define ROWAN_TV_TEXT_LEFT            (ROWAN_TV_SCREEN_LEFT + 2)
#define ROWAN_TV_TEXT_TOP             20
#define ROWAN_TV_TEXT_LINE_HEIGHT     16
#define ROWAN_TV_DISMISS_DELAY_FRAMES  (8 * 60)

static const u32 sRowanTvSandgemTiles[] =
    INCBIN_U32("graphics/rowan_tv/sandgem_town.4bpp");
static const u16 sRowanTvSandgemPalette[] =
    INCBIN_U16("graphics/rowan_tv/sandgem_town.gbapal");

static const u32 sRowanTvFrameTiles[] =
    INCBIN_U32("graphics/rowan_tv/tv_frame.4bpp");
static const u16 sRowanTvFramePalette[] =
    INCBIN_U16("graphics/rowan_tv/tv_frame.gbapal");

static const u32 sRowanTvScanlineTile[8] =
{
    0x11111111,
    0x11111111,
    0,
    0,
    0x11111111,
    0x11111111,
    0,
    0,
};

static const u16 sRowanTvScanlinePalette[16] =
{
    [0] = 0x0000,
    [1] = 0x294A,
};

static const u16 sRowanTvTextPalette[16] =
{
    [0] = 0x0000,
    [1] = 0x7FFF,
    [2] = 0x6318,
};

static const struct BgTemplate sRowanTvBgTemplates[] =
{
    {
        .bg = ROWAN_TV_BG_SCANLINES,
        .charBaseIndex = 0,
        .mapBaseIndex = 13,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 1,
        .baseTile = ROWAN_TV_IMAGE_TILE_COUNT,
    },
    {
        .bg = ROWAN_TV_BG_FRAME,
        .charBaseIndex = 2,
        .mapBaseIndex = 14,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0,
    },
    {
        .bg = ROWAN_TV_BG_PICTURE,
        .charBaseIndex = 0,
        .mapBaseIndex = 12,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 3,
        .baseTile = 0,
    },
};

static const struct OamData sRowanTvTextOam =
{
    .shape = ST_OAM_H_RECTANGLE,
    .size = ST_OAM_SIZE_3,
    .priority = 2,
    .paletteNum = 0,
};

static const struct SpriteFrameImage sRowanTvTextSpriteImage =
{
    .data = NULL,
    .size = ROWAN_TV_TEXT_SPRITE_SIZE,
};

static const struct SpriteTemplate sRowanTvTextSpriteTemplate =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_NONE,
    .oam = &sRowanTvTextOam,
    .images = &sRowanTvTextSpriteImage,
    .callback = SpriteCallbackDummy,
};

struct RowanTvTextLine
{
    const u8 *string;
    u8 spriteRow;
    u8 yOffset;
};

static const u8 sRowanTvTextLine0[] = _("“Pokémon are by our side, always.");
static const u8 sRowanTvTextLine1[] = _("I hope you will understand the meaning");
static const u8 sRowanTvTextLine2[] = _("of those words.”");
static const u8 sRowanTvTextLine3[] = _("That was the comment left by");
static const u8 sRowanTvTextLine4[] = _("Prof. Rowan, who has returned to");
static const u8 sRowanTvTextLine5[] = _("Sinnoh from the Kanto region.");

static const struct RowanTvTextLine sRowanTvTextLines[] =
{
    { .string = sRowanTvTextLine0, .spriteRow = 0, .yOffset = 0 },
    { .string = sRowanTvTextLine1, .spriteRow = 0, .yOffset = ROWAN_TV_TEXT_LINE_HEIGHT },
    { .string = sRowanTvTextLine2, .spriteRow = 1, .yOffset = 0 },
    { .string = sRowanTvTextLine3, .spriteRow = 2, .yOffset = 0 },
    { .string = sRowanTvTextLine4, .spriteRow = 2, .yOffset = ROWAN_TV_TEXT_LINE_HEIGHT },
    { .string = sRowanTvTextLine5, .spriteRow = 3, .yOffset = 0 },
};

static const u8 sRowanTvTextColors[] =
{
    TEXT_COLOR_TRANSPARENT,
    TEXT_COLOR_WHITE,
    TEXT_COLOR_DARK_GRAY,
};

static u16 *sRowanTvScanlineTilemap;
static u16 *sRowanTvFrameTilemap;
static u16 *sRowanTvPictureTilemap;

static void Task_RowanTvFadeIn(u8 taskId);
static void Task_RowanTvWait(u8 taskId);
static void Task_RowanTvFadeOut(u8 taskId);
static void Task_RowanTvOutro(u8 taskId);
static void RowanTvMainCallback(void);
static void RowanTvVBlankCallback(void);
static void CleanupRowanTvScene(void);
static void ReturnFromRowanTv(void);
static void (*sRowanTvReturnCallback)(void);

static void FreeRowanTvTilemaps(void)
{
    if (sRowanTvScanlineTilemap != NULL)
    {
        Free(sRowanTvScanlineTilemap);
        sRowanTvScanlineTilemap = NULL;
    }

    if (sRowanTvFrameTilemap != NULL)
    {
        Free(sRowanTvFrameTilemap);
        sRowanTvFrameTilemap = NULL;
    }

    if (sRowanTvPictureTilemap != NULL)
    {
        Free(sRowanTvPictureTilemap);
        sRowanTvPictureTilemap = NULL;
    }
}

static void CleanupRowanTvScene(void)
{
    SetVBlankCallback(NULL);
    ResetSpriteData();
    FreeAllSpritePalettes();
    FreeRowanTvTilemaps();
}

static void ReturnFromRowanTv(void)
{
    void (*returnCallback)(void) = sRowanTvReturnCallback;

    sRowanTvReturnCallback = NULL;
    SetMainCallback2(returnCallback);
}

static bool8 AllocRowanTvTilemaps(void)
{
    sRowanTvScanlineTilemap = AllocZeroed(ROWAN_TV_TILEMAP_SIZE);
    sRowanTvFrameTilemap = AllocZeroed(ROWAN_TV_TILEMAP_SIZE);
    sRowanTvPictureTilemap = AllocZeroed(ROWAN_TV_TILEMAP_SIZE);

    if (sRowanTvScanlineTilemap == NULL
     || sRowanTvFrameTilemap == NULL
     || sRowanTvPictureTilemap == NULL)
    {
        FreeRowanTvTilemaps();
        return FALSE;
    }

    return TRUE;
}

static void BuildRowanTvTilemaps(void)
{
    u16 *scanlineMap = sRowanTvScanlineTilemap;
    u16 *frameMap = sRowanTvFrameTilemap;
    u16 *pictureMap = sRowanTvPictureTilemap;
    u32 x, y;

    for (y = 0; y < ROWAN_TV_TILEMAP_HEIGHT; y++)
    {
        for (x = 0; x < ROWAN_TV_TILEMAP_WIDTH; x++)
        {
            scanlineMap[y * ROWAN_TV_TILEMAP_WIDTH + x] =
                ROWAN_TV_IMAGE_TILE_COUNT | (2 << 12);
        }
    }

    for (y = 0; y < ROWAN_TV_IMAGE_HEIGHT_TILES; y++)
    {
        for (x = 0; x < ROWAN_TV_IMAGE_WIDTH_TILES; x++)
        {
            u32 index = y * ROWAN_TV_TILEMAP_WIDTH + x;
            u16 tile = y * ROWAN_TV_IMAGE_WIDTH_TILES + x;

            frameMap[index] = tile | (1 << 12);
            pictureMap[index] = tile;
        }
    }
}

static bool8 CreateRowanTvTextSprites(void)
{
    u8 spriteIds[ROWAN_TV_TEXT_SPRITE_COUNT];
    u32 x, y, i;

    if (!CanAllocSpriteTiles(ROWAN_TV_TEXT_SPRITE_COUNT * ROWAN_TV_TEXT_SPRITE_TILES))
        return FALSE;

    LoadPalette(sRowanTvTextPalette, OBJ_PLTT_ID(0), sizeof(sRowanTvTextPalette));

    for (y = 0; y < ROWAN_TV_TEXT_ROWS; y++)
    {
        for (x = 0; x < ROWAN_TV_TEXT_COLUMNS; x++)
        {
            u32 index = y * ROWAN_TV_TEXT_COLUMNS + x;
            s16 spriteX = ROWAN_TV_TEXT_SPRITE_LEFT + x * ROWAN_TV_TEXT_SPRITE_WIDTH;
            s16 spriteY = ROWAN_TV_TEXT_SPRITE_TOP + y * ROWAN_TV_TEXT_SPRITE_HEIGHT;
            u32 spriteId = CreateSprite(&sRowanTvTextSpriteTemplate, spriteX, spriteY, 0);

            if (spriteId == MAX_SPRITES)
                return FALSE;

            spriteIds[index] = spriteId;

            DmaFill32(3, 0,
                (void *)((u8 *)OBJ_VRAM0 + gSprites[spriteId].oam.tileNum * 32),
                ROWAN_TV_TEXT_SPRITE_SIZE);
        }
    }

    SetupSpritesForTextPrinting(spriteIds, NULL,
        ROWAN_TV_TEXT_COLUMNS, ROWAN_TV_TEXT_ROWS);

    for (i = 0; i < ARRAY_COUNT(sRowanTvTextLines); i++)
    {
        u32 firstSprite = sRowanTvTextLines[i].spriteRow * ROWAN_TV_TEXT_COLUMNS;

        AddSpriteTextPrinterParameterized4(
            spriteIds[firstSprite],
            FONT_NORMAL,
            ROWAN_TV_TEXT_LEFT,
            sRowanTvTextLines[i].yOffset,
            0,
            0,
            sRowanTvTextColors,
            TEXT_SKIP_DRAW,
            sRowanTvTextLines[i].string);
    }

    return TRUE;
}

static void InitRowanTvGraphics(void)
{
    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0);

    SetGpuReg(REG_OFFSET_BG3CNT, 0);
    SetGpuReg(REG_OFFSET_BG2CNT, 0);
    SetGpuReg(REG_OFFSET_BG1CNT, 0);
    SetGpuReg(REG_OFFSET_BG0CNT, 0);

    SetGpuReg(REG_OFFSET_BG3HOFS, 0);
    SetGpuReg(REG_OFFSET_BG3VOFS, 0);
    SetGpuReg(REG_OFFSET_BG2HOFS, 0);
    SetGpuReg(REG_OFFSET_BG2VOFS, 0);
    SetGpuReg(REG_OFFSET_BG1HOFS, 0);
    SetGpuReg(REG_OFFSET_BG1VOFS, 0);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);

    DmaFill16(3, 0, VRAM, VRAM_SIZE);
    DmaFill32(3, 0, OAM, OAM_SIZE);
    DmaFill16(3, 0, PLTT, PLTT_SIZE);

    ScanlineEffect_Stop();
    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    FreeAllSpritePalettes();

    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sRowanTvBgTemplates, ARRAY_COUNT(sRowanTvBgTemplates));

    SetBgTilemapBuffer(ROWAN_TV_BG_SCANLINES, sRowanTvScanlineTilemap);
    SetBgTilemapBuffer(ROWAN_TV_BG_FRAME, sRowanTvFrameTilemap);
    SetBgTilemapBuffer(ROWAN_TV_BG_PICTURE, sRowanTvPictureTilemap);

    LoadPalette(sRowanTvSandgemPalette, BG_PLTT_ID(0), sizeof(sRowanTvSandgemPalette));
    LoadPalette(sRowanTvFramePalette, BG_PLTT_ID(1), sizeof(sRowanTvFramePalette));
    LoadPalette(sRowanTvScanlinePalette, BG_PLTT_ID(2), sizeof(sRowanTvScanlinePalette));

    LoadBgTiles(ROWAN_TV_BG_PICTURE,
        sRowanTvSandgemTiles, sizeof(sRowanTvSandgemTiles), 0);
    LoadBgTiles(ROWAN_TV_BG_FRAME,
        sRowanTvFrameTiles, sizeof(sRowanTvFrameTiles), 0);
    LoadBgTiles(ROWAN_TV_BG_SCANLINES,
        sRowanTvScanlineTile, sizeof(sRowanTvScanlineTile), 0);

    BuildRowanTvTilemaps();

    CopyBgTilemapBufferToVram(ROWAN_TV_BG_SCANLINES);
    CopyBgTilemapBufferToVram(ROWAN_TV_BG_FRAME);
    CopyBgTilemapBufferToVram(ROWAN_TV_BG_PICTURE);

    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    ShowBg(ROWAN_TV_BG_SCANLINES);
    ShowBg(ROWAN_TV_BG_FRAME);
    ShowBg(ROWAN_TV_BG_PICTURE);

    SetGpuReg(REG_OFFSET_BLDCNT,
        BLDCNT_TGT1_BG1
      | BLDCNT_TGT2_OBJ
      | BLDCNT_TGT2_BG3
      | BLDCNT_EFFECT_BLEND);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(4, 12));
    SetGpuReg(REG_OFFSET_BLDY, 0);

    ChangeBgY(ROWAN_TV_BG_SCANLINES, 0, BG_COORD_SET);
}

static void RowanTvVBlankCallback(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void RowanTvMainCallback(void)
{
    RunTasks();
    ChangeBgY(ROWAN_TV_BG_SCANLINES, 0x2C, BG_COORD_ADD);
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void Task_RowanTvFadeIn(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        gTasks[taskId].data[0] = 0;
        gTasks[taskId].func = Task_RowanTvWait;
    }
}

static void Task_RowanTvWait(u8 taskId)
{
    if (gTasks[taskId].data[0] < ROWAN_TV_DISMISS_DELAY_FRAMES)
    {
        gTasks[taskId].data[0]++;
        return;
    }

    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        FadeOutBGM(4);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, 0);
        gTasks[taskId].func = Task_RowanTvFadeOut;
    }
}

static void Task_RowanTvFadeOut(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        DestroyTask(taskId);
        CleanupRowanTvScene();
        ReturnFromRowanTv();
    }
}

static void Task_RowanTvOutro(u8 taskId)
{
    if (gTasks[taskId].data[0] == 0)
    {
        if (!ArePlayerFieldControlsLocked())
        {
            ScriptContext_SetupScript(TwinleafTown_PlayersHouse_2F_EventScript_RowanTvOutro);
            gTasks[taskId].data[0] = 1;
        }
    }
    else if (!ArePlayerFieldControlsLocked())
    {
        // messageautoscroll changes these flags for the final timed message.
        gTextFlags.autoScroll = FALSE;
        gTextFlags.forceMidTextSpeed = FALSE;
        DestroyTask(taskId);
    }
}

void FieldCB_RowanTvOutro(void)
{
    // Keep the usual room-entry fade and movement, then start the broadcast outro.
    FieldCB_DefaultWarpExit();
    CreateTask(Task_RowanTvOutro, 0x50);
}

static void CB2_ShowRowanTV(void)
{
    if (!AllocRowanTvTilemaps())
    {
        ReturnFromRowanTv();
        return;
    }

    InitRowanTvGraphics();

    if (!CreateRowanTvTextSprites())
    {
        BlendPalettes(PALETTES_ALL, 16, 0);
        CleanupRowanTvScene();
        ReturnFromRowanTv();
        return;
    }

    PlayBGM(MUS_PL_TV_BROADCAST);

    BlendPalettes(PALETTES_ALL, 16, 0);
    BeginNormalPaletteFade(PALETTES_ALL, 1, 16, 0, 0);

    SetVBlankCallback(RowanTvVBlankCallback);
    SetMainCallback2(RowanTvMainCallback);
    CreateTask(Task_RowanTvFadeIn, 0);
}

void StartRowanTV(void (*returnCallback)(void))
{
    sRowanTvReturnCallback = returnCallback;
    SetMainCallback2(CB2_ShowRowanTV);
}
