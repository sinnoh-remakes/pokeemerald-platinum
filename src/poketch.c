#include "global.h"
#include "bg.h"
#include "event_data.h"
#include "field_screen_effect.h"
#include "field_weather.h"
#include "gpu_regs.h"
#include "international_string_util.h"
#include "main.h"
#include "menu.h"
#include "menu_helpers.h"
#include "overworld.h"
#include "palette.h"
#include "poketch.h"
#include "rtc.h"
#include "scanline_effect.h"
#include "script.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "window.h"
#include "constants/characters.h"
#include "constants/flags.h"
#include "constants/rgb.h"
#include "constants/songs.h"

#define SCREEN_TILES_WIDE       30
#define HEADER_TILES_HIGH       3
#define CONTENT_TILES_HIGH      17
#define HEADER_BASE_BLOCK       1
#define CONTENT_BASE_BLOCK      (HEADER_BASE_BLOCK + SCREEN_TILES_WIDE * HEADER_TILES_HIGH)

#define HEADER_TEXT_Y           4
#define WATCH_TEXT_Y            60
#define REDRAW_INTERVAL_FRAMES  30

#define tRedrawTimer data[0]

enum PoketchWindow
{
    WIN_HEADER,
    WIN_CONTENT,
};

enum LcdColor
{
    LCD_COLOR_BACKDROP,
    LCD_COLOR_LIGHT,
    LCD_COLOR_DARK,
    LCD_COLOR_SHADOW,
};

struct PoketchAppInfo
{
    const u8 *name;
    u16 flag;
    void (*printContent)(u8 windowId);
};

static EWRAM_DATA u8 sCurrentApp = 0;

static const u16 sLcdPalette[] =
{
    [LCD_COLOR_BACKDROP] = RGB_BLACK,
    [LCD_COLOR_LIGHT]    = RGB(21, 23, 16),
    [LCD_COLOR_DARK]     = RGB(5, 7, 3),
    [LCD_COLOR_SHADOW]   = RGB(13, 15, 9),
};

static const u8 sTextColors[] = { LCD_COLOR_LIGHT, LCD_COLOR_DARK, LCD_COLOR_SHADOW };

static const struct BgTemplate sBgTemplates[] =
{
    {
        .bg = 0,
        .charBaseIndex = 0,
        .mapBaseIndex = 31,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0,
    },
};

static const struct WindowTemplate sWindowTemplates[] =
{
    [WIN_HEADER] =
    {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = 0,
        .width = SCREEN_TILES_WIDE,
        .height = HEADER_TILES_HIGH,
        .paletteNum = 0,
        .baseBlock = HEADER_BASE_BLOCK,
    },
    [WIN_CONTENT] =
    {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = HEADER_TILES_HIGH,
        .width = SCREEN_TILES_WIDE,
        .height = CONTENT_TILES_HIGH,
        .paletteNum = 0,
        .baseBlock = CONTENT_BASE_BLOCK,
    },
    DUMMY_WIN_TEMPLATE
};

static void PrintDigitalWatch(u8 windowId)
{
    u8 text[8];
    u8 *cursor;
    s32 x;

    RtcCalcLocalTime();
    cursor = ConvertIntToDecimalStringN(text, gLocalTime.hours, STR_CONV_MODE_LEADING_ZEROS, 2);
    *cursor++ = (gLocalTime.seconds % 2 == 0) ? CHAR_COLON : CHAR_SPACE;
    ConvertIntToDecimalStringN(cursor, gLocalTime.minutes, STR_CONV_MODE_LEADING_ZEROS, 2);

    x = GetStringCenterAlignXOffset(FONT_NORMAL, text, DISPLAY_WIDTH);
    AddTextPrinterParameterized3(windowId, FONT_NORMAL, x, WATCH_TEXT_Y, sTextColors, 0, text);
}

#define POKETCH_APP(id, appName, printFunc) \
    [POKETCH_APP_##id] =                    \
    {                                       \
        .name = COMPOUND_STRING(appName),   \
        .flag = FLAG_POKETCH_APP_##id,      \
        .printContent = printFunc,          \
    }

static const struct PoketchAppInfo sPoketchApps[POKETCH_APP_COUNT] =
{
    POKETCH_APP(DIGITAL_WATCH, "Digital Watch", PrintDigitalWatch),
    POKETCH_APP(CALCULATOR, "Calculator", NULL),
    POKETCH_APP(MEMO_PAD, "Memo Pad", NULL),
    POKETCH_APP(PEDOMETER, "Pedometer", NULL),
    POKETCH_APP(POKEMON_LIST, "Pokémon List", NULL),
    POKETCH_APP(FRIENDSHIP_CHECKER, "Friendship Checker", NULL),
    POKETCH_APP(DOWSING_MACHINE, "Dowsing Machine", NULL),
    POKETCH_APP(BERRY_SEARCHER, "Berry Searcher", NULL),
    POKETCH_APP(DAYCARE_CHECKER, "Daycare Checker", NULL),
    POKETCH_APP(POKEMON_HISTORY, "Pokémon History", NULL),
    POKETCH_APP(COUNTER, "Counter", NULL),
    POKETCH_APP(ANALOG_WATCH, "Analog Watch", NULL),
    POKETCH_APP(MARKING_MAP, "Marking Map", NULL),
    POKETCH_APP(LINK_SEARCHER, "Link Searcher", NULL),
    POKETCH_APP(COIN_TOSS, "Coin Toss", NULL),
    POKETCH_APP(MOVE_TESTER, "Move Tester", NULL),
    POKETCH_APP(CALENDAR, "Calendar", NULL),
    POKETCH_APP(DOT_ARTIST, "Dot Artist", NULL),
    POKETCH_APP(ROULETTE, "Roulette", NULL),
    POKETCH_APP(TRAINER_COUNTER, "Trainer Counter", NULL),
    POKETCH_APP(KITCHEN_TIMER, "Kitchen Timer", NULL),
    POKETCH_APP(COLOR_CHANGER, "Color Changer", NULL),
    POKETCH_APP(MATCHUP_CHECKER, "Matchup Checker", NULL),
    POKETCH_APP(STOPWATCH, "Stopwatch", NULL),
    POKETCH_APP(ALARM_CLOCK, "Alarm Clock", NULL),
};

#undef POKETCH_APP

bool32 IsPoketchAppInstalled(enum PoketchApp app)
{
    return FlagGet(sPoketchApps[app].flag);
}

static enum PoketchApp GetAdjacentInstalledApp(enum PoketchApp app, s32 step)
{
    u32 i;

    for (i = 0; i < POKETCH_APP_COUNT; i++)
    {
        app = (app + step + POKETCH_APP_COUNT) % POKETCH_APP_COUNT;
        if (IsPoketchAppInstalled(app))
            return app;
    }

    return app;
}

static void DrawHeader(enum PoketchApp app)
{
    const u8 *name = sPoketchApps[app].name;
    s32 x = GetStringCenterAlignXOffset(FONT_NORMAL, name, DISPLAY_WIDTH);

    FillWindowPixelBuffer(WIN_HEADER, PIXEL_FILL(LCD_COLOR_LIGHT));
    AddTextPrinterParameterized3(WIN_HEADER, FONT_NORMAL, x, HEADER_TEXT_Y, sTextColors, 0, name);
    CopyWindowToVram(WIN_HEADER, COPYWIN_FULL);
}

static void DrawContent(enum PoketchApp app)
{
    FillWindowPixelBuffer(WIN_CONTENT, PIXEL_FILL(LCD_COLOR_LIGHT));
    if (sPoketchApps[app].printContent != NULL)
        sPoketchApps[app].printContent(WIN_CONTENT);
    CopyWindowToVram(WIN_CONTENT, COPYWIN_FULL);
}

static void VBlankCB_Poketch(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void CB2_Poketch(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    DoScheduledBgTilemapCopiesToVram();
    UpdatePaletteFade();
}

static void Task_UnlockFieldControls(u8 taskId)
{
    if (gPaletteFade.active)
        return;

    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

static void FieldCB_ReturnFromPoketch(void)
{
    FadeInFromBlack();
    CreateTask(Task_UnlockFieldControls, 80);
}

static void Task_ExitToField(u8 taskId)
{
    if (gPaletteFade.active)
        return;

    FreeAllWindowBuffers();
    DestroyTask(taskId);
    gFieldCallback = FieldCB_ReturnFromPoketch;
    SetMainCallback2(CB2_ReturnToField);
}

static void Task_Poketch(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (gPaletteFade.active)
        return;

    if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_PC_OFF);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        gTasks[taskId].func = Task_ExitToField;
        return;
    }

    if (JOY_NEW(L_BUTTON | R_BUTTON))
    {
        sCurrentApp = GetAdjacentInstalledApp(sCurrentApp, JOY_NEW(R_BUTTON) ? 1 : -1);
        PlaySE(SE_SELECT);
        DrawHeader(sCurrentApp);
        DrawContent(sCurrentApp);
        tRedrawTimer = REDRAW_INTERVAL_FRAMES;
        return;
    }

    if (--tRedrawTimer <= 0)
    {
        DrawContent(sCurrentApp);
        tRedrawTimer = REDRAW_INTERVAL_FRAMES;
    }
}

static void ResetGraphicsState(void)
{
    DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);
    SetVBlankCallback(NULL);
    SetHBlankCallback(NULL);
    ClearScheduledBgCopiesToVram();
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    ScanlineEffect_Stop();
    FreeAllSpritePalettes();
    ResetPaletteFade();
    ResetSpriteData();
    ResetTasks();
}

static void InitBackgroundsAndWindows(void)
{
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
    ResetAllBgsCoordinates();
    InitWindows(sWindowTemplates);
    DeactivateAllTextPrinters();
    PutWindowTilemap(WIN_HEADER);
    PutWindowTilemap(WIN_CONTENT);
    ShowBg(0);
}

static void CB2_InitPoketch(void)
{
    u8 taskId;

    ResetGraphicsState();
    InitBackgroundsAndWindows();
    LoadPalette(sLcdPalette, BG_PLTT_ID(0), sizeof(sLcdPalette));
    DrawHeader(sCurrentApp);
    DrawContent(sCurrentApp);

    taskId = CreateTask(Task_Poketch, 0);
    gTasks[taskId].tRedrawTimer = REDRAW_INTERVAL_FRAMES;

    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetVBlankCallback(VBlankCB_Poketch);
    SetMainCallback2(CB2_Poketch);
}

static void Task_FadeOutToPoketch(u8 taskId)
{
    if (gPaletteFade.active)
        return;

    PlayRainStoppingSoundEffect();
    CleanupOverworldWindowsAndTilemaps();
    DestroyTask(taskId);
    SetMainCallback2(CB2_InitPoketch);
}

bool32 TryOpenPoketch(void)
{
    if (!FlagGet(FLAG_SYS_POKETCH_GET))
        return FALSE;

    if (!IsPoketchAppInstalled(sCurrentApp))
        sCurrentApp = GetAdjacentInstalledApp(sCurrentApp, 1);
    if (!IsPoketchAppInstalled(sCurrentApp))
        return FALSE;

    PlaySE(SE_WIN_OPEN);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    CreateTask(Task_FadeOutToPoketch, 80);
    return TRUE;
}

#undef tRedrawTimer
