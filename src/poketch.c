#include "global.h"
#include "pokemon_icon.h"
#include "item.h"
#include "bg.h"
#include "event_data.h"
#include "dma3.h"
#include "field_screen_effect.h"
#include "field_weather.h"
#include "gpu_regs.h"
#include "international_string_util.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "menu_helpers.h"
#include "overworld.h"
#include "palette.h"
#include "poketch.h"
#include "pokedex.h"
#include "pokemon.h"
#include "sound.h"
#include "constants/pokedex.h"
#include "graphics/poketch/poketch_palettes.h"
#include "rtc.h"
#include "scanline_effect.h"
#include "script.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "window.h"
#include "constants/characters.h"
#include "constants/flags.h"
#include "constants/rgb.h"
#include "constants/songs.h"

#define POKETCH_DIGIT_TILE_BASE    600
#define POKETCH_DIGIT_TILE_WIDTH   4
#define POKETCH_DIGIT_TILE_HEIGHT  8
#define POKETCH_ART_TILES_WIDE 30
#define POKETCH_CALC_FONT_TILE_BASE 600
#define POKETCH_CALC_HIGHLIGHT_RESTORE_INDEX 5
#define POKETCH_CALC_DYNAMIC_TILE_BASE 680
#define POKETCH_CALC_DYNAMIC_TILE_COUNT 36

#define POKETCH_CALC_DISPLAY_TILE_COUNT 16
#define POKETCH_CALC_DISPLAY_TILE_TOTAL 36
#define POKETCH_CALC_DISPLAY_TILE_LEFT 6
#define POKETCH_CALC_OPERATOR_TILE_LEFT 5
#define POKETCH_CALC_DISPLAY_TILE_BASE 644
#define POKETCH_CALC_FONT_ATLAS_TILE_WIDTH 22
#define POKETCH_CALC_FONT_GLYPH_WIDTH 10
#define POKETCH_CALC_FONT_GLYPH_HEIGHT 11

#define POKETCH_TEAM_PREVIEW_TILE_BASE 600
#define POKETCH_TEAM_PREVIEW_TILE_LEFT 4
#define POKETCH_TEAM_PREVIEW_TILE_TOP 1
#define POKETCH_TEAM_PREVIEW_TILE_WIDTH 20
#define POKETCH_TEAM_PREVIEW_TILE_HEIGHT 18
#define POKETCH_TEAM_PREVIEW_TILE_COUNT (POKETCH_TEAM_PREVIEW_TILE_WIDTH * POKETCH_TEAM_PREVIEW_TILE_HEIGHT)
#define POKETCH_TEAM_PREVIEW_HP_BAR_WIDTH 66
#define POKETCH_TEAM_PREVIEW_HP_BAR_HEIGHT 10


#define POKETCH_PEDOMETER_FONT_TILE_BASE 600
#define POKETCH_PEDOMETER_DISPLAY_TILE_BASE 680
#define POKETCH_PEDOMETER_DISPLAY_TILE_COUNT 55
#define POKETCH_PEDOMETER_BUTTON_TILE_BASE 735
#define POKETCH_PEDOMETER_BUTTON_TILE_COUNT 72

#define POKETCH_SIDE_BUTTON_PALETTE 3
#define POKETCH_SIDE_BUTTON_NONE 0
#define POKETCH_SIDE_BUTTON_UPPER 1
#define POKETCH_SIDE_BUTTON_LOWER 2
#define POKETCH_TILEMAP_WIDTH      32
#define POKETCH_CLOCK_TILE_X       3
#define POKETCH_CLOCK_TILE_Y       6
#define REDRAW_INTERVAL_FRAMES     30

#define POKETCH_TRANSITION_STEPS    8
#define POKETCH_TRANSITION_LEFT     21
#define POKETCH_TRANSITION_RIGHT    199
#define POKETCH_TRANSITION_TOP      15
#define POKETCH_TRANSITION_BOTTOM   148

enum PoketchTransitionState
{
    POKETCH_TRANSITION_CLOSING = 1,
    POKETCH_TRANSITION_OPENING,
    POKETCH_TRANSITION_WAITING_FOR_SELECTOR,
    POKETCH_TRANSITION_SELECTING_APP,
};

// Briefly wait after closing so a shoulder-button press can request the selector.
#define POKETCH_SELECTOR_INPUT_FRAMES 12
// Open the highlighted app after half a second without another press.
#define POKETCH_SELECTOR_IDLE_FRAMES 30
#define POKETCH_SELECTOR_SPRITE_SIZE (32 * 32 / 2)
#define TAG_POKETCH_SELECTOR_PALETTE 0xF0E0

// The opening slide reuses BG0 after the overworld has been frozen.
#define POKETCH_SLIDE_FRAMES      16
#define POKETCH_SLIDE_CHAR_BASE   2
#define POKETCH_SLIDE_MAP_BASE    31
#define POKETCH_SLIDE_PALETTE     14

#define tRedrawTimer data[0]
#define tPoketchSelectorIndex data[13]
#define tPoketchSelectorTimer data[14]
// data[15] keeps a closing-phase press separate from the selector timer in data[14].
#define tPoketchTransitionDirection data[15]

enum PoketchCalculatorButton
{
    CALC_BTN_ZERO,
    CALC_BTN_ONE,
    CALC_BTN_TWO,
    CALC_BTN_THREE,
    CALC_BTN_FOUR,
    CALC_BTN_FIVE,
    CALC_BTN_SIX,
    CALC_BTN_SEVEN,
    CALC_BTN_EIGHT,
    CALC_BTN_NINE,
    CALC_BTN_DECIMAL,
    CALC_BTN_MINUS,
    CALC_BTN_PLUS,
    CALC_BTN_TIMES,
    CALC_BTN_DIVIDE,
    CALC_BTN_EQUALS,
    CALC_BTN_CLEAR,
    CALC_BTN_COUNT,
};

enum PoketchCalculatorDirection
{
    CALC_DIR_LEFT,
    CALC_DIR_RIGHT,
    CALC_DIR_UP,
    CALC_DIR_DOWN,
};

enum PoketchTeamPreviewPass
{
    POKETCH_PREVIEW_PASS_HP_BAR,
    POKETCH_PREVIEW_PASS_ICON,
    POKETCH_PREVIEW_PASS_ITEM,
};

struct PoketchCalculatorButtonRect
{
    u8 x;
    u8 y;
    u8 width;
    u8 height;
};


struct PoketchCalcValue
{
    u64 significand;
    u8 decimalPlaces;
    bool8 negative;
};


static EWRAM_DATA u8 sCurrentApp = 0;
static EWRAM_DATA u8 sCurrentTheme = 0;
static EWRAM_DATA bool8 sPoketchSlideHandoff = FALSE;
static EWRAM_DATA u8 sPoketchAppSelectorSpriteId;
// Keep selector uploads separate from the Pedometer buffer, which may still be queued for DMA.
static EWRAM_DATA u8 sPoketchAppSelectorTiles[POKETCH_SELECTOR_SPRITE_SIZE];
// Cached artwork in the LCD area of the slide charblock.
static EWRAM_DATA const u8 *sPoketchLcdArt = NULL;
static EWRAM_DATA bool8 sClockArtworkLoaded = FALSE;
static EWRAM_DATA bool8 sCalculatorArtworkLoaded = FALSE;
static EWRAM_DATA u8 sPoketchPressedSideButton = POKETCH_SIDE_BUTTON_NONE;
static EWRAM_DATA u8 sCalcSelectedButton = 0;
static EWRAM_DATA u8 sCalcPressedTimer = 0;
static EWRAM_DATA struct PoketchCalcValue sCalcCurrent;
static EWRAM_DATA struct PoketchCalcValue sCalcAccumulator;
static EWRAM_DATA u8 sCalcPendingOperator;
static EWRAM_DATA bool8 sCalcHasPendingOperation;
static EWRAM_DATA bool8 sCalcAwaitingOperand;
static EWRAM_DATA bool8 sCalcDecimalActive;
static EWRAM_DATA bool8 sCalcStartNewEntry;
static EWRAM_DATA bool8 sCalcError;
static EWRAM_DATA u8 sPoketchCalcHighlightTiles[POKETCH_CALC_DYNAMIC_TILE_COUNT * 32];
static EWRAM_DATA u8 sPoketchCalcDisplayTiles[POKETCH_CALC_DISPLAY_TILE_TOTAL * 32];

static EWRAM_DATA u8 sPoketchPokemonListTiles[POKETCH_TEAM_PREVIEW_TILE_COUNT * 32];


static EWRAM_DATA bool8 sPedometerArtworkLoaded = FALSE;
static EWRAM_DATA u8 sPedometerPressedTimer = 0;
static EWRAM_DATA u8 sPoketchPedometerDisplayTiles[POKETCH_PEDOMETER_DISPLAY_TILE_COUNT * 32];
static EWRAM_DATA u8 sPoketchPedometerButtonTiles[POKETCH_PEDOMETER_BUTTON_TILE_COUNT * 32];

#define POKETCH_STEP_COUNT_MAX 99999

static u32 GetPoketchStepCount(void)
{
    u8 *bytes = gSaveBlock1Ptr->poketchStepCount;

    return (u32)bytes[0]
         | ((u32)bytes[1] << 8)
         | ((u32)bytes[2] << 16)
         | ((u32)bytes[3] << 24);
}

static void SetPoketchStepCount(u32 count)
{
    u8 *bytes = gSaveBlock1Ptr->poketchStepCount;

    bytes[0] = count;
    bytes[1] = count >> 8;
    bytes[2] = count >> 16;
    bytes[3] = count >> 24;
}

void PoketchIncrementStepCount(void)
{
    u32 count = GetPoketchStepCount();

    // Reset out-of-range save data before displaying the counter.
    if (count >= POKETCH_STEP_COUNT_MAX)
        count = 0;
    else
        count++;

    SetPoketchStepCount(count);
}


// Platinum Sinnoh Pokédex order: Sinnoh number -> National Pokédex number.
static const enum NationalDexOrder sPoketchSinnohDexOrder[] =
{
    // #001-#010
    NATIONAL_DEX_TURTWIG, NATIONAL_DEX_GROTLE, NATIONAL_DEX_TORTERRA,
    NATIONAL_DEX_CHIMCHAR, NATIONAL_DEX_MONFERNO, NATIONAL_DEX_INFERNAPE,
    NATIONAL_DEX_PIPLUP, NATIONAL_DEX_PRINPLUP, NATIONAL_DEX_EMPOLEON,
    NATIONAL_DEX_STARLY,

    // #011-#020
    NATIONAL_DEX_STARAVIA, NATIONAL_DEX_STARAPTOR, NATIONAL_DEX_BIDOOF,
    NATIONAL_DEX_BIBAREL, NATIONAL_DEX_KRICKETOT, NATIONAL_DEX_KRICKETUNE,
    NATIONAL_DEX_SHINX, NATIONAL_DEX_LUXIO, NATIONAL_DEX_LUXRAY,
    NATIONAL_DEX_ABRA,

    // #021-#030
    NATIONAL_DEX_KADABRA, NATIONAL_DEX_ALAKAZAM, NATIONAL_DEX_MAGIKARP,
    NATIONAL_DEX_GYARADOS, NATIONAL_DEX_BUDEW, NATIONAL_DEX_ROSELIA,
    NATIONAL_DEX_ROSERADE, NATIONAL_DEX_ZUBAT, NATIONAL_DEX_GOLBAT,
    NATIONAL_DEX_CROBAT,

    // #031-#040
    NATIONAL_DEX_GEODUDE, NATIONAL_DEX_GRAVELER, NATIONAL_DEX_GOLEM,
    NATIONAL_DEX_ONIX, NATIONAL_DEX_STEELIX, NATIONAL_DEX_CRANIDOS,
    NATIONAL_DEX_RAMPARDOS, NATIONAL_DEX_SHIELDON, NATIONAL_DEX_BASTIODON,
    NATIONAL_DEX_MACHOP,

    // #041-#050
    NATIONAL_DEX_MACHOKE, NATIONAL_DEX_MACHAMP, NATIONAL_DEX_PSYDUCK,
    NATIONAL_DEX_GOLDUCK, NATIONAL_DEX_BURMY, NATIONAL_DEX_WORMADAM,
    NATIONAL_DEX_MOTHIM, NATIONAL_DEX_WURMPLE, NATIONAL_DEX_SILCOON,
    NATIONAL_DEX_BEAUTIFLY,

    // #051-#060
    NATIONAL_DEX_CASCOON, NATIONAL_DEX_DUSTOX, NATIONAL_DEX_COMBEE,
    NATIONAL_DEX_VESPIQUEN, NATIONAL_DEX_PACHIRISU, NATIONAL_DEX_BUIZEL,
    NATIONAL_DEX_FLOATZEL, NATIONAL_DEX_CHERUBI, NATIONAL_DEX_CHERRIM,
    NATIONAL_DEX_SHELLOS,

    // #061-#070
    NATIONAL_DEX_GASTRODON, NATIONAL_DEX_HERACROSS, NATIONAL_DEX_AIPOM,
    NATIONAL_DEX_AMBIPOM, NATIONAL_DEX_DRIFLOON, NATIONAL_DEX_DRIFBLIM,
    NATIONAL_DEX_BUNEARY, NATIONAL_DEX_LOPUNNY, NATIONAL_DEX_GASTLY,
    NATIONAL_DEX_HAUNTER,

    // #071-#080
    NATIONAL_DEX_GENGAR, NATIONAL_DEX_MISDREAVUS, NATIONAL_DEX_MISMAGIUS,
    NATIONAL_DEX_MURKROW, NATIONAL_DEX_HONCHKROW, NATIONAL_DEX_GLAMEOW,
    NATIONAL_DEX_PURUGLY, NATIONAL_DEX_GOLDEEN, NATIONAL_DEX_SEAKING,
    NATIONAL_DEX_BARBOACH,

    // #081-#090
    NATIONAL_DEX_WHISCASH, NATIONAL_DEX_CHINGLING, NATIONAL_DEX_CHIMECHO,
    NATIONAL_DEX_STUNKY, NATIONAL_DEX_SKUNTANK, NATIONAL_DEX_MEDITITE,
    NATIONAL_DEX_MEDICHAM, NATIONAL_DEX_BRONZOR, NATIONAL_DEX_BRONZONG,
    NATIONAL_DEX_PONYTA,

    // #091-#100
    NATIONAL_DEX_RAPIDASH, NATIONAL_DEX_BONSLY, NATIONAL_DEX_SUDOWOODO,
    NATIONAL_DEX_MIME_JR, NATIONAL_DEX_MR_MIME, NATIONAL_DEX_HAPPINY,
    NATIONAL_DEX_CHANSEY, NATIONAL_DEX_BLISSEY, NATIONAL_DEX_CLEFFA,
    NATIONAL_DEX_CLEFAIRY,

    // #101-#110
    NATIONAL_DEX_CLEFABLE, NATIONAL_DEX_CHATOT, NATIONAL_DEX_PICHU,
    NATIONAL_DEX_PIKACHU, NATIONAL_DEX_RAICHU, NATIONAL_DEX_HOOTHOOT,
    NATIONAL_DEX_NOCTOWL, NATIONAL_DEX_SPIRITOMB, NATIONAL_DEX_GIBLE,
    NATIONAL_DEX_GABITE,

    // #111-#120
    NATIONAL_DEX_GARCHOMP, NATIONAL_DEX_MUNCHLAX, NATIONAL_DEX_SNORLAX,
    NATIONAL_DEX_UNOWN, NATIONAL_DEX_RIOLU, NATIONAL_DEX_LUCARIO,
    NATIONAL_DEX_WOOPER, NATIONAL_DEX_QUAGSIRE, NATIONAL_DEX_WINGULL,
    NATIONAL_DEX_PELIPPER,

    // #121-#130
    NATIONAL_DEX_GIRAFARIG, NATIONAL_DEX_HIPPOPOTAS, NATIONAL_DEX_HIPPOWDON,
    NATIONAL_DEX_AZURILL, NATIONAL_DEX_MARILL, NATIONAL_DEX_AZUMARILL,
    NATIONAL_DEX_SKORUPI, NATIONAL_DEX_DRAPION, NATIONAL_DEX_CROAGUNK,
    NATIONAL_DEX_TOXICROAK,

    // #131-#140
    NATIONAL_DEX_CARNIVINE, NATIONAL_DEX_REMORAID, NATIONAL_DEX_OCTILLERY,
    NATIONAL_DEX_FINNEON, NATIONAL_DEX_LUMINEON, NATIONAL_DEX_TENTACOOL,
    NATIONAL_DEX_TENTACRUEL, NATIONAL_DEX_FEEBAS, NATIONAL_DEX_MILOTIC,
    NATIONAL_DEX_MANTYKE,

    // #141-#150
    NATIONAL_DEX_MANTINE, NATIONAL_DEX_SNOVER, NATIONAL_DEX_ABOMASNOW,
    NATIONAL_DEX_SNEASEL, NATIONAL_DEX_WEAVILE, NATIONAL_DEX_UXIE,
    NATIONAL_DEX_MESPRIT, NATIONAL_DEX_AZELF, NATIONAL_DEX_DIALGA,
    NATIONAL_DEX_PALKIA,

    // #151-#160
    NATIONAL_DEX_MANAPHY, NATIONAL_DEX_ROTOM, NATIONAL_DEX_GLIGAR,
    NATIONAL_DEX_GLISCOR, NATIONAL_DEX_NOSEPASS, NATIONAL_DEX_PROBOPASS,
    NATIONAL_DEX_RALTS, NATIONAL_DEX_KIRLIA, NATIONAL_DEX_GARDEVOIR,
    NATIONAL_DEX_GALLADE,

    // #161-#170
    NATIONAL_DEX_LICKITUNG, NATIONAL_DEX_LICKILICKY, NATIONAL_DEX_EEVEE,
    NATIONAL_DEX_VAPOREON, NATIONAL_DEX_JOLTEON, NATIONAL_DEX_FLAREON,
    NATIONAL_DEX_ESPEON, NATIONAL_DEX_UMBREON, NATIONAL_DEX_LEAFEON,
    NATIONAL_DEX_GLACEON,

    // #171-#180
    NATIONAL_DEX_SWABLU, NATIONAL_DEX_ALTARIA, NATIONAL_DEX_TOGEPI,
    NATIONAL_DEX_TOGETIC, NATIONAL_DEX_TOGEKISS, NATIONAL_DEX_HOUNDOUR,
    NATIONAL_DEX_HOUNDOOM, NATIONAL_DEX_MAGNEMITE, NATIONAL_DEX_MAGNETON,
    NATIONAL_DEX_MAGNEZONE,

    // #181-#190
    NATIONAL_DEX_TANGELA, NATIONAL_DEX_TANGROWTH, NATIONAL_DEX_YANMA,
    NATIONAL_DEX_YANMEGA, NATIONAL_DEX_TROPIUS, NATIONAL_DEX_RHYHORN,
    NATIONAL_DEX_RHYDON, NATIONAL_DEX_RHYPERIOR, NATIONAL_DEX_DUSKULL,
    NATIONAL_DEX_DUSCLOPS,

    // #191-#200
    NATIONAL_DEX_DUSKNOIR, NATIONAL_DEX_PORYGON, NATIONAL_DEX_PORYGON2,
    NATIONAL_DEX_PORYGON_Z, NATIONAL_DEX_SCYTHER, NATIONAL_DEX_SCIZOR,
    NATIONAL_DEX_ELEKID, NATIONAL_DEX_ELECTABUZZ, NATIONAL_DEX_ELECTIVIRE,
    NATIONAL_DEX_MAGBY,

    // #201-#210
    NATIONAL_DEX_MAGMAR, NATIONAL_DEX_MAGMORTAR, NATIONAL_DEX_SWINUB,
    NATIONAL_DEX_PILOSWINE, NATIONAL_DEX_MAMOSWINE, NATIONAL_DEX_SNORUNT,
    NATIONAL_DEX_GLALIE, NATIONAL_DEX_FROSLASS, NATIONAL_DEX_ABSOL,
    NATIONAL_DEX_GIRATINA,
};

static const u8 ALIGNED(4) sPoketchBgTiles[] =
    INCBIN_U8("graphics/poketch/poketch_bg.4bpp");

static const u8 sPoketchTeamPreviewItemTiles[] =
    INCBIN_U8("graphics/poketch/item_16x16.4bpp");
static const u8 sPoketchBgNoClockTiles[] =
    INCBIN_U8("graphics/poketch/poketch_bg_no_clock.4bpp");
static const u8 sPoketchCalculatorTiles[] =
    INCBIN_U8("graphics/poketch/poketch_calculator_bg.4bpp");
static const u8 sPoketchDigitTiles[] =
    INCBIN_U8("graphics/poketch/poketch_digits.4bpp");
static const u8 sPoketchCalcFontTiles[] =
    INCBIN_U8("graphics/poketch/poketch_calc_font.4bpp");
static const u8 sPoketchPedometerTiles[] =
    INCBIN_U8("graphics/poketch/poketch_bg_pedometer.4bpp");
static const u8 sPoketchPedometerFontTiles[] =
    INCBIN_U8("graphics/poketch/poketch_pedometer_font.4bpp");
static const u16 sPoketchBgTilemap[] =
    INCBIN_U16("graphics/poketch/poketch_bg.bin");
static const u16 sPoketchBgPalette[] =
    INCBIN_U16("graphics/poketch/poketch_bg.gbapal");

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

// The slide uses charblock 2 and screenblock 31. The normal Poketch can then
// use charblock 0 without overwriting the device image.
static const struct BgTemplate sPoketchSlideBgTemplate =
{
    .bg = 0,
    .charBaseIndex = POKETCH_SLIDE_CHAR_BASE,
    .mapBaseIndex = POKETCH_SLIDE_MAP_BASE,
    .screenSize = 0,
    .paletteMode = 0,
    .priority = 0,
    .baseTile = 0,
};

#define POKETCH_APP(id) \
    [POKETCH_APP_##id] = FLAG_POKETCH_APP_##id

// Keep this table in sync with enum PoketchApp; unset flags hide their apps.
static const u16 sPoketchAppFlags[POKETCH_APP_COUNT] =
{
    POKETCH_APP(DIGITAL_WATCH),
    POKETCH_APP(CALCULATOR),
    POKETCH_APP(MEMO_PAD),
    POKETCH_APP(PEDOMETER),
    POKETCH_APP(POKEMON_LIST),
    POKETCH_APP(FRIENDSHIP_CHECKER),
    POKETCH_APP(DOWSING_MACHINE),
    POKETCH_APP(BERRY_SEARCHER),
    POKETCH_APP(DAYCARE_CHECKER),
    POKETCH_APP(POKEMON_HISTORY),
    POKETCH_APP(COUNTER),
    POKETCH_APP(ANALOG_WATCH),
    POKETCH_APP(MARKING_MAP),
    POKETCH_APP(LINK_SEARCHER),
    POKETCH_APP(COIN_TOSS),
    POKETCH_APP(MOVE_TESTER),
    POKETCH_APP(CALENDAR),
    POKETCH_APP(DOT_ARTIST),
    POKETCH_APP(ROULETTE),
    POKETCH_APP(TRAINER_COUNTER),
    POKETCH_APP(KITCHEN_TIMER),
    POKETCH_APP(COLOR_CHANGER),
    POKETCH_APP(MATCHUP_CHECKER),
    POKETCH_APP(STOPWATCH),
    POKETCH_APP(ALARM_CLOCK),
};

#undef POKETCH_APP

bool32 IsPoketchAppInstalled(enum PoketchApp app)
{
    if ((u32)app >= POKETCH_APP_COUNT)
        return FALSE;

    return FlagGet(sPoketchAppFlags[app]);
}

static u8 GetInstalledPoketchAppCount(void)
{
    u8 app;
    u8 count = 0;

    for (app = 0; app < POKETCH_APP_COUNT; app++)
    {
        if (IsPoketchAppInstalled(app))
            count++;
    }

    return count;
}

static u8 GetInstalledPoketchAppIndex(enum PoketchApp selectedApp)
{
    u8 app;
    u8 index = 0;

    for (app = 0; app < POKETCH_APP_COUNT; app++)
    {
        if (IsPoketchAppInstalled(app))
        {
            if (app == selectedApp)
                return index;
            index++;
        }
    }

    return 0;
}

static enum PoketchApp GetInstalledPoketchAppByIndex(u8 index)
{
    u8 app;

    for (app = 0; app < POKETCH_APP_COUNT; app++)
    {
        if (IsPoketchAppInstalled(app))
        {
            if (index == 0)
                return app;
            index--;
        }
    }

    return POKETCH_APP_DIGITAL_WATCH;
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

static u16 AdjustPoketchColor(u16 color, s8 adjustment)
{
    s16 red = color & 31;
    s16 green = (color >> 5) & 31;
    s16 blue = (color >> 10) & 31;

    red += adjustment;
    green += adjustment;
    blue += adjustment;

    if (red < 0) red = 0;
    if (green < 0) green = 0;
    if (blue < 0) blue = 0;
    if (red > 31) red = 31;
    if (green > 31) green = 31;
    if (blue > 31) blue = 31;

    return RGB(red, green, blue);
}


static void LoadPoketchSideButtonPalette(void)
{
    u16 genderAccentColor =
        (gSaveBlock2Ptr->playerGender == FEMALE)
        ? POKETCH_FEMALE_ACCENT_COLOR
        : POKETCH_MALE_ACCENT_COLOR;

    // Restore the base palette before applying the current theme.
    LoadPalette(
        sPoketchBgPalette,
        BG_PLTT_ID(POKETCH_SIDE_BUTTON_PALETTE),
        PLTT_SIZE_4BPP);

    LoadPalette(
        sPoketchThemePalettes[sCurrentTheme],
        BG_PLTT_ID(POKETCH_SIDE_BUTTON_PALETTE) + 1,
        sizeof(sPoketchThemePalettes[0]));

    LoadPalette(
        &genderAccentColor,
        BG_PLTT_ID(POKETCH_SIDE_BUTTON_PALETTE) + 10,
        sizeof(genderAccentColor));

    // Keep the original pink used by the side-button artwork.
    LoadPalette(
        &sPoketchBgPalette[15],
        BG_PLTT_ID(POKETCH_SIDE_BUTTON_PALETTE) + 9,
        sizeof(sPoketchBgPalette[15]));
}

static void LoadPoketchTheme(void)
{
    u16 genderAccentColor;

    LoadPalette(
        sPoketchThemePalettes[sCurrentTheme],
        BG_PLTT_ID(0) + 1,
        sizeof(sPoketchThemePalettes[0]));

    genderAccentColor = (gSaveBlock2Ptr->playerGender == FEMALE)
        ? POKETCH_FEMALE_ACCENT_COLOR
        : POKETCH_MALE_ACCENT_COLOR;

    LoadPalette(&genderAccentColor, BG_PLTT_ID(0) + 10, sizeof(genderAccentColor));

    LoadPoketchSideButtonPalette();
}

static void DrawClockGlyph(u8 glyph, u8 tileX)
{
    u16 *tilemap = GetBgTilemapBuffer(0);
    u16 firstTile = POKETCH_DIGIT_TILE_BASE
        + glyph * POKETCH_DIGIT_TILE_WIDTH * POKETCH_DIGIT_TILE_HEIGHT;
    u8 row;
    u8 col;

    for (row = 0; row < POKETCH_DIGIT_TILE_HEIGHT; row++)
    {
        for (col = 0; col < POKETCH_DIGIT_TILE_WIDTH; col++)
        {
            u32 mapOffset = (POKETCH_CLOCK_TILE_Y + row) * POKETCH_TILEMAP_WIDTH
                + tileX + col;

            tilemap[mapOffset] = firstTile
                + row * POKETCH_DIGIT_TILE_WIDTH
                + col;
        }
    }
}

static void DrawDigitalWatch(void)
{
    RtcCalcLocalTime();

    DrawClockGlyph(gLocalTime.hours / 10, POKETCH_CLOCK_TILE_X);
    DrawClockGlyph(gLocalTime.hours % 10, POKETCH_CLOCK_TILE_X + 4);
    DrawClockGlyph(10, POKETCH_CLOCK_TILE_X + 8);
    DrawClockGlyph(gLocalTime.minutes / 10, POKETCH_CLOCK_TILE_X + 12);
    DrawClockGlyph(gLocalTime.minutes % 10, POKETCH_CLOCK_TILE_X + 16);
}

// Calculator button hit boxes use screen pixel coordinates.
static const struct PoketchCalculatorButtonRect sPoketchCalcButtonRects[CALC_BTN_COUNT] =
{
    [CALC_BTN_ZERO]    = {  41, 117, 53, 22 },
    [CALC_BTN_ONE]     = {  41,  93, 25, 22 },
    [CALC_BTN_TWO]     = {  68,  93, 26, 22 },
    [CALC_BTN_THREE]   = {  95,  93, 26, 22 },
    [CALC_BTN_FOUR]    = {  41,  69, 25, 22 },
    [CALC_BTN_FIVE]    = {  68,  69, 26, 22 },
    [CALC_BTN_SIX]     = {  95,  69, 26, 22 },
    [CALC_BTN_SEVEN]   = {  41,  45, 25, 22 },
    [CALC_BTN_EIGHT]   = {  68,  45, 26, 22 },
    [CALC_BTN_NINE]    = {  95,  45, 26, 22 },
    [CALC_BTN_DECIMAL] = {  95, 117, 26, 22 },
    [CALC_BTN_MINUS]   = { 150,  69, 25, 22 },
    [CALC_BTN_PLUS]    = { 122,  69, 26, 22 },
    [CALC_BTN_TIMES]   = { 122,  93, 26, 22 },
    [CALC_BTN_DIVIDE]  = { 150,  93, 25, 22 },
    [CALC_BTN_EQUALS]  = { 122, 117, 53, 22 },
    [CALC_BTN_CLEAR]   = { 122,  45, 53, 22 },
};


static const u8 sPoketchCalcNavigation[CALC_BTN_COUNT][4] =
{
    [CALC_BTN_ZERO]    = { CALC_BTN_ZERO, CALC_BTN_DECIMAL, CALC_BTN_ONE, CALC_BTN_ZERO },
    [CALC_BTN_ONE]     = { CALC_BTN_ONE, CALC_BTN_TWO, CALC_BTN_FOUR, CALC_BTN_ZERO },
    [CALC_BTN_TWO]     = { CALC_BTN_ONE, CALC_BTN_THREE, CALC_BTN_FIVE, CALC_BTN_DECIMAL },
    [CALC_BTN_THREE]   = { CALC_BTN_TWO, CALC_BTN_TIMES, CALC_BTN_SIX, CALC_BTN_DECIMAL },
    [CALC_BTN_FOUR]    = { CALC_BTN_FOUR, CALC_BTN_FIVE, CALC_BTN_SEVEN, CALC_BTN_ONE },
    [CALC_BTN_FIVE]    = { CALC_BTN_FOUR, CALC_BTN_SIX, CALC_BTN_EIGHT, CALC_BTN_TWO },
    [CALC_BTN_SIX]     = { CALC_BTN_FIVE, CALC_BTN_PLUS, CALC_BTN_NINE, CALC_BTN_THREE },
    [CALC_BTN_SEVEN]   = { CALC_BTN_SEVEN, CALC_BTN_EIGHT, CALC_BTN_SEVEN, CALC_BTN_FOUR },
    [CALC_BTN_EIGHT]   = { CALC_BTN_SEVEN, CALC_BTN_NINE, CALC_BTN_EIGHT, CALC_BTN_FIVE },
    [CALC_BTN_NINE]    = { CALC_BTN_EIGHT, CALC_BTN_CLEAR, CALC_BTN_NINE, CALC_BTN_SIX },
    [CALC_BTN_DECIMAL] = { CALC_BTN_ZERO, CALC_BTN_EQUALS, CALC_BTN_TWO, CALC_BTN_DECIMAL },
    [CALC_BTN_MINUS]   = { CALC_BTN_PLUS, CALC_BTN_MINUS, CALC_BTN_CLEAR, CALC_BTN_DIVIDE },
    [CALC_BTN_PLUS]    = { CALC_BTN_SIX, CALC_BTN_MINUS, CALC_BTN_CLEAR, CALC_BTN_TIMES },
    [CALC_BTN_TIMES]   = { CALC_BTN_THREE, CALC_BTN_DIVIDE, CALC_BTN_PLUS, CALC_BTN_EQUALS },
    [CALC_BTN_DIVIDE]  = { CALC_BTN_TIMES, CALC_BTN_DIVIDE, CALC_BTN_MINUS, CALC_BTN_EQUALS },
    [CALC_BTN_EQUALS]  = { CALC_BTN_DECIMAL, CALC_BTN_EQUALS, CALC_BTN_TIMES, CALC_BTN_EQUALS },
    [CALC_BTN_CLEAR]   = { CALC_BTN_NINE, CALC_BTN_CLEAR, CALC_BTN_CLEAR, CALC_BTN_MINUS },
};


static u8 PoketchCalcCountDigits(u64 value)
{
    u8 count = 1;

    while (value >= 10)
    {
        value /= 10;
        count++;
    }

    return count;
}

static u8 PoketchCalcDisplayLength(const struct PoketchCalcValue *value, bool8 decimalActive)
{
    u8 digits = PoketchCalcCountDigits(value->significand);
    u8 length;

    if (value->decimalPlaces != 0)
    {
        if (digits <= value->decimalPlaces)
            length = 2 + value->decimalPlaces;
        else
            length = digits + 1;
    }
    else
    {
        length = digits + decimalActive;
    }

    if (value->negative)
        length++;

    return length;
}

static u8 PoketchCalcFormatValue(
    const struct PoketchCalcValue *value,
    bool8 decimalActive,
    bool8 error,
    u8 *dest)
{
    u8 reversed[24];
    u8 digitCount = 0;
    u8 out = 0;
    u64 number = value->significand;
    u8 i;

    if (error)
    {
        for (i = 0; i < 10; i++)
            dest[out++] = '?';
        dest[out] = EOS;
        return out;
    }

    do
    {
        reversed[digitCount++] = '0' + number % 10;
        number /= 10;
    } while (number != 0 && digitCount < ARRAY_COUNT(reversed));

    if (value->negative)
        dest[out++] = '-';

    if (value->decimalPlaces == 0)
    {
        for (i = digitCount; i > 0; i--)
            dest[out++] = reversed[i - 1];

        if (decimalActive)
            dest[out++] = '.';
    }
    else if (digitCount <= value->decimalPlaces)
    {
        dest[out++] = '0';
        dest[out++] = '.';

        for (i = 0; i < value->decimalPlaces - digitCount; i++)
            dest[out++] = '0';

        for (i = digitCount; i > 0; i--)
            dest[out++] = reversed[i - 1];
    }
    else
    {
        for (i = digitCount; i > value->decimalPlaces; i--)
            dest[out++] = reversed[i - 1];

        dest[out++] = '.';

        for (i = value->decimalPlaces; i > 0; i--)
            dest[out++] = reversed[i - 1];
    }

    dest[out] = EOS;
    return out;
}

static bool8 PoketchCalcNormalize(struct PoketchCalcValue *value)
{
    u8 integerDigits;

    while (value->decimalPlaces != 0 && value->significand % 10 == 0)
    {
        value->significand /= 10;
        value->decimalPlaces--;
    }

    // Platinum truncates fractional digits until the result fits.
    while (PoketchCalcDisplayLength(value, FALSE) > 10 && value->decimalPlaces != 0)
    {
        value->significand /= 10;
        value->decimalPlaces--;

        while (value->decimalPlaces != 0 && value->significand % 10 == 0)
        {
            value->significand /= 10;
            value->decimalPlaces--;
        }
    }

    integerDigits = PoketchCalcCountDigits(value->significand);
    if (integerDigits > value->decimalPlaces)
        integerDigits -= value->decimalPlaces;
    else
        integerDigits = 1;

    if (integerDigits > 10 || PoketchCalcDisplayLength(value, FALSE) > 10)
        return FALSE;

    if (value->significand == 0)
        value->negative = FALSE;

    return TRUE;
}

static bool8 PoketchCalcScaleByTen(u64 *value, u8 places)
{
    u64 maxValue = ~(u64)0;

    while (places-- != 0)
    {
        if (*value > maxValue / 10)
            return FALSE;
        *value *= 10;
    }

    return TRUE;
}

static bool8 PoketchCalcAddValues(
    const struct PoketchCalcValue *a,
    const struct PoketchCalcValue *b,
    struct PoketchCalcValue *result)
{
    u8 places = (a->decimalPlaces > b->decimalPlaces) ? a->decimalPlaces : b->decimalPlaces;
    u64 left = a->significand;
    u64 right = b->significand;
    u64 maxValue = ~(u64)0;

    if (!PoketchCalcScaleByTen(&left, places - a->decimalPlaces)
        || !PoketchCalcScaleByTen(&right, places - b->decimalPlaces))
        return FALSE;

    result->decimalPlaces = places;

    if (a->negative == b->negative)
    {
        if (left > maxValue - right)
            return FALSE;

        result->significand = left + right;
        result->negative = a->negative;
    }
    else if (left >= right)
    {
        result->significand = left - right;
        result->negative = a->negative;
    }
    else
    {
        result->significand = right - left;
        result->negative = b->negative;
    }

    return PoketchCalcNormalize(result);
}

static bool8 PoketchCalcEvaluate(
    const struct PoketchCalcValue *left,
    const struct PoketchCalcValue *right,
    u8 operation,
    struct PoketchCalcValue *result)
{
    u64 maxValue = ~(u64)0;
    u64 numerator;
    u64 denominator;
    u64 remainder;
    u64 digit;
    u64 previous;
    u8 i;

    switch (operation)
    {
    case CALC_BTN_PLUS:
        return PoketchCalcAddValues(left, right, result);

    case CALC_BTN_MINUS:
    {
        struct PoketchCalcValue negated = *right;

        if (negated.significand != 0)
            negated.negative = !negated.negative;
        return PoketchCalcAddValues(left, &negated, result);
    }

    case CALC_BTN_TIMES:
        if (left->significand != 0 && right->significand > maxValue / left->significand)
            return FALSE;

        result->significand = left->significand * right->significand;
        result->decimalPlaces = left->decimalPlaces + right->decimalPlaces;
        result->negative = left->negative ^ right->negative;
        return PoketchCalcNormalize(result);

    case CALC_BTN_DIVIDE:
        if (right->significand == 0)
            return FALSE;

        numerator = left->significand;
        denominator = right->significand;

        if (left->decimalPlaces > right->decimalPlaces)
        {
            if (!PoketchCalcScaleByTen(&denominator, left->decimalPlaces - right->decimalPlaces))
                return FALSE;
        }
        else if (right->decimalPlaces > left->decimalPlaces)
        {
            if (!PoketchCalcScaleByTen(&numerator, right->decimalPlaces - left->decimalPlaces))
                return FALSE;
        }

        result->significand = numerator / denominator;
        result->decimalPlaces = 0;
        result->negative = left->negative ^ right->negative;

        if (PoketchCalcCountDigits(result->significand) > 10)
            return FALSE;

        remainder = numerator % denominator;

        // Add decimal digits until the result fills the display.
        for (i = 0; remainder != 0 && PoketchCalcDisplayLength(result, FALSE) < 10; i++)
        {
            if (remainder > maxValue / 10)
                break;

            remainder *= 10;
            digit = remainder / denominator;
            remainder %= denominator;

            if (result->significand > (maxValue - digit) / 10)
                break;

            previous = result->significand;
            result->significand = result->significand * 10 + digit;
            result->decimalPlaces++;

            if (PoketchCalcDisplayLength(result, FALSE) > 10)
            {
                result->significand = previous;
                result->decimalPlaces--;
                break;
            }
        }

        return PoketchCalcNormalize(result);
    }

    return FALSE;
}

static void PoketchCalcBeginEntry(void)
{
    sCalcCurrent.significand = 0;
    sCalcCurrent.decimalPlaces = 0;
    sCalcCurrent.negative = FALSE;
    sCalcDecimalActive = FALSE;
    sCalcAwaitingOperand = FALSE;
    sCalcStartNewEntry = FALSE;
    sCalcError = FALSE;
}

static void PoketchCalcReset(void)
{
    sCalcCurrent.significand = 0;
    sCalcCurrent.decimalPlaces = 0;
    sCalcCurrent.negative = FALSE;

    sCalcAccumulator = sCalcCurrent;
    sCalcPendingOperator = 0;
    sCalcHasPendingOperation = FALSE;
    sCalcAwaitingOperand = FALSE;
    sCalcDecimalActive = FALSE;
    sCalcStartNewEntry = TRUE;
    sCalcError = FALSE;
}

static void PoketchCalcPlayResultCry(void)
{
    u64 number = sCalcCurrent.significand;
    enum NationalDexOrder dexNum;
    enum Species species;
    u8 i;

    if (sCalcCurrent.negative)
        return;

    // Discard the fractional portion to round the result down.
    for (i = 0; i < sCalcCurrent.decimalPlaces; i++)
        number /= 10;

    if (number == 0)
        return;

    if (FlagGet(FLAG_SYS_NATIONAL_DEX))
    {
        // After the National Dex is unlocked, use National Dex numbers.
        if (number > NATIONAL_DEX_COUNT)
            return;

        dexNum = number;
    }
    else
    {
        // Before the National Dex is unlocked, use Platinum Sinnoh order.
        if (number > ARRAY_COUNT(sPoketchSinnohDexOrder))
            return;

        dexNum = sPoketchSinnohDexOrder[number - 1];
    }

    if (dexNum == NATIONAL_DEX_NONE || dexNum > NATIONAL_DEX_COUNT)
        return;

    // Only play a cry if the corresponding species has been seen.
    if (!GetSetPokedexFlag(dexNum, FLAG_GET_SEEN))
        return;

    species = NationalPokedexNumToSpecies(dexNum);
    if (species != SPECIES_NONE)
        PlayCry_Normal(species, 0);
}

static void PoketchCalcPressOperator(u8 operation)
{
    struct PoketchCalcValue result;

    if (sCalcError)
        return;

    if (sCalcHasPendingOperation && !sCalcAwaitingOperand)
    {
        if (!PoketchCalcEvaluate(
                &sCalcAccumulator,
                &sCalcCurrent,
                sCalcPendingOperator,
                &result))
        {
            sCalcError = TRUE;
            sCalcHasPendingOperation = FALSE;
            return;
        }

        sCalcCurrent = result;
        sCalcAccumulator = result;
    }
    else if (!sCalcHasPendingOperation)
    {
        sCalcAccumulator = sCalcCurrent;
    }

    sCalcPendingOperator = operation;
    sCalcHasPendingOperation = TRUE;
    sCalcAwaitingOperand = TRUE;
    sCalcStartNewEntry = TRUE;
    sCalcDecimalActive = FALSE;
}

static void PoketchCalcPressEquals(void)
{
    struct PoketchCalcValue right;
    struct PoketchCalcValue result;

    if (sCalcError || !sCalcHasPendingOperation)
        return;

    right = sCalcAwaitingOperand ? sCalcAccumulator : sCalcCurrent;

    if (!PoketchCalcEvaluate(
            &sCalcAccumulator,
            &right,
            sCalcPendingOperator,
            &result))
    {
        sCalcError = TRUE;
        sCalcHasPendingOperation = FALSE;
        return;
    }

    sCalcCurrent = result;
    sCalcAccumulator = result;
    sCalcHasPendingOperation = FALSE;
    sCalcAwaitingOperand = FALSE;
    sCalcStartNewEntry = TRUE;
    sCalcDecimalActive = FALSE;

    PoketchCalcPlayResultCry();
}

static void PoketchCalcHandleButton(u8 button)
{
    u8 digit;

    if (button <= CALC_BTN_NINE)
    {
        if (sCalcError || sCalcStartNewEntry || sCalcAwaitingOperand)
            PoketchCalcBeginEntry();

        if (PoketchCalcDisplayLength(&sCalcCurrent, sCalcDecimalActive) >= 10)
            return;

        digit = button;

        if (sCalcDecimalActive)
        {
            if (sCalcCurrent.significand > (~(u64)0) / 10 || sCalcCurrent.decimalPlaces >= 9)
                return;

            sCalcCurrent.significand = sCalcCurrent.significand * 10 + digit;
            sCalcCurrent.decimalPlaces++;
        }
        else if (sCalcCurrent.significand == 0)
        {
            sCalcCurrent.significand = digit;
        }
        else
        {
            if (sCalcCurrent.significand > (~(u64)0) / 10)
                return;
            sCalcCurrent.significand = sCalcCurrent.significand * 10 + digit;
        }

        return;
    }

    switch (button)
    {
    case CALC_BTN_DECIMAL:
        if (sCalcError || sCalcStartNewEntry || sCalcAwaitingOperand)
            PoketchCalcBeginEntry();

        if (!sCalcDecimalActive
            && PoketchCalcDisplayLength(&sCalcCurrent, FALSE) < 10)
            sCalcDecimalActive = TRUE;
        break;

    case CALC_BTN_CLEAR:
        PoketchCalcReset();
        break;

    case CALC_BTN_PLUS:
    case CALC_BTN_MINUS:
    case CALC_BTN_TIMES:
    case CALC_BTN_DIVIDE:
        PoketchCalcPressOperator(button);
        break;

    case CALC_BTN_EQUALS:
        PoketchCalcPressEquals();
        break;
    }
}

static u8 PoketchCalcGlyphIndex(u8 character)
{
    if (character >= '0' && character <= '9')
        return character - '0';
    if (character == '.')
        return 10;
    if (character == '-')
        return 11;
    if (character == '?')
        return 12;
    return 13;
}


static u8 GetPoketchCalcDisplayPixel(const u8 *tile, u8 x, u8 y)
{
    u8 packed = tile[y * 4 + (x >> 1)];

    return (x & 1) ? (packed >> 4) : (packed & 0x0F);
}

static void SetPoketchCalcDisplayPixel(u8 *tile, u8 x, u8 y, u8 pixel)
{
    u8 *packed = &tile[y * 4 + (x >> 1)];

    if (x & 1)
        *packed = (*packed & 0x0F) | (pixel << 4);
    else
        *packed = (*packed & 0xF0) | (pixel & 0x0F);
}


static u8 GetPoketchCalcFontPixel(u8 glyph, u8 x, u8 y)
{
    u16 atlasX = glyph * POKETCH_CALC_FONT_GLYPH_WIDTH + x;
    u16 tileIndex =
        (y / 8) * POKETCH_CALC_FONT_ATLAS_TILE_WIDTH + (atlasX / 8);
    const u8 *tile = &sPoketchCalcFontTiles[tileIndex * 32];

    return GetPoketchCalcDisplayPixel(tile, atlasX % 8, y % 8);
}

static void DrawCalculatorDisplay(void)
{
    u8 text[11];
    u8 length = PoketchCalcFormatValue(
        &sCalcCurrent,
        sCalcDecimalActive,
        sCalcError,
        text);
    u8 backgroundPixel = GetPoketchCalcFontPixel(13, 0, 0);
    u16 *tilemap = GetBgTilemapBuffer(0);
    u32 row = 3 * POKETCH_TILEMAP_WIDTH;
    u8 operatorGlyph = 13;
    u8 glyphWidth = POKETCH_CALC_FONT_GLYPH_WIDTH;
    u8 glyphAdvance;
    u8 i, x, y;
    u16 displayWidth = POKETCH_CALC_DISPLAY_TILE_COUNT * 8;
    u16 totalWidth;
    u16 firstGlyphX = 0;

    if (length > 10)
        length = 10;

    if (sCalcHasPendingOperation)
    {
        switch (sCalcPendingOperator)
        {
        case CALC_BTN_PLUS:   operatorGlyph = 14; break;
        case CALC_BTN_MINUS:  operatorGlyph = 11; break;
        case CALC_BTN_TIMES:  operatorGlyph = 15; break;
        case CALC_BTN_DIVIDE: operatorGlyph = 16; break;
        }
    }

    // Preserve the calculator artwork behind the expanded display area.
    for (i = 0; i < POKETCH_CALC_DISPLAY_TILE_COUNT; i++)
    {
        memcpy(
            &sPoketchCalcDisplayTiles[i * 32],
            &sPoketchCalculatorTiles[
                (3 * POKETCH_ART_TILES_WIDE
                 + POKETCH_CALC_DISPLAY_TILE_LEFT + i) * 32],
            32);

        memcpy(
            &sPoketchCalcDisplayTiles[
                (POKETCH_CALC_DISPLAY_TILE_COUNT + i) * 32],
            &sPoketchCalculatorTiles[
                (4 * POKETCH_ART_TILES_WIDE
                 + POKETCH_CALC_DISPLAY_TILE_LEFT + i) * 32],
            32);
    }

    // Reserve four tiles for the operator, left of the number display.
    memcpy(
        &sPoketchCalcDisplayTiles[2 * POKETCH_CALC_DISPLAY_TILE_COUNT * 32],
        &sPoketchCalculatorTiles[
            (3 * POKETCH_ART_TILES_WIDE
             + POKETCH_CALC_OPERATOR_TILE_LEFT) * 32],
        32);

    memcpy(
        &sPoketchCalcDisplayTiles[
            (2 * POKETCH_CALC_DISPLAY_TILE_COUNT + 1) * 32],
        &sPoketchCalculatorTiles[
            (3 * POKETCH_ART_TILES_WIDE
             + POKETCH_CALC_OPERATOR_TILE_LEFT + 1) * 32],
        32);

    memcpy(
        &sPoketchCalcDisplayTiles[
            (2 * POKETCH_CALC_DISPLAY_TILE_COUNT + 2) * 32],
        &sPoketchCalculatorTiles[
            (4 * POKETCH_ART_TILES_WIDE
             + POKETCH_CALC_OPERATOR_TILE_LEFT) * 32],
        32);

    memcpy(
        &sPoketchCalcDisplayTiles[
            (2 * POKETCH_CALC_DISPLAY_TILE_COUNT + 3) * 32],
        &sPoketchCalculatorTiles[
            (4 * POKETCH_ART_TILES_WIDE
             + POKETCH_CALC_OPERATOR_TILE_LEFT + 1) * 32],
        32);

    // Right-align the value and leave a two-pixel gap between glyphs.
    if (length != 0)
    {
        u16 availableWidth = displayWidth - ((length - 1) * 2);
        u8 maximumGlyphWidth = availableWidth / length;

        if (maximumGlyphWidth < glyphWidth)
            glyphWidth = maximumGlyphWidth;

        totalWidth = length * glyphWidth + ((length - 1) * 2);
        firstGlyphX = displayWidth - totalWidth;
    }

    glyphAdvance = glyphWidth + 2;

    for (i = 0; i < length; i++)
    {
        u8 glyph = PoketchCalcGlyphIndex(text[i]);
        u16 glyphX = firstGlyphX + (i * glyphAdvance);

        for (y = 0; y < POKETCH_CALC_FONT_GLYPH_HEIGHT; y++)
        {
            for (x = 0; x < glyphWidth; x++)
            {
                u8 sourceX =
                    ((x * 2 + 1) * POKETCH_CALC_FONT_GLYPH_WIDTH)
                    / (glyphWidth * 2);
                u8 pixel = GetPoketchCalcFontPixel(glyph, sourceX, y);

                if (pixel != backgroundPixel)
                {
                    u16 canvasX = glyphX + x;
                    u16 tileIndex =
                        (y / 8) * POKETCH_CALC_DISPLAY_TILE_COUNT
                        + (canvasX / 8);

                    SetPoketchCalcDisplayPixel(
                        &sPoketchCalcDisplayTiles[tileIndex * 32],
                        canvasX % 8,
                        y % 8,
                        pixel);
                }
            }
        }
    }

    // Draw the operator in its own four tiles.
    for (y = 0; y < POKETCH_CALC_FONT_GLYPH_HEIGHT; y++)
    {
        for (x = 0; x < POKETCH_CALC_FONT_GLYPH_WIDTH; x++)
        {
            u8 pixel = GetPoketchCalcFontPixel(operatorGlyph, x, y);

            if (pixel != backgroundPixel)
            {
                u16 tileIndex =
                    2 * POKETCH_CALC_DISPLAY_TILE_COUNT
                    + (y / 8) * 2 + (x / 8);

                SetPoketchCalcDisplayPixel(
                    &sPoketchCalcDisplayTiles[tileIndex * 32],
                    x % 8,
                    y % 8,
                    pixel);
            }
        }
    }

    LoadBgTiles(
        0,
        sPoketchCalcDisplayTiles,
        POKETCH_CALC_DISPLAY_TILE_TOTAL * 32,
        POKETCH_CALC_DISPLAY_TILE_BASE);

    // Map both rows of the number display to the generated tiles.
    for (i = 0; i < POKETCH_CALC_DISPLAY_TILE_COUNT; i++)
    {
        tilemap[row + POKETCH_CALC_DISPLAY_TILE_LEFT + i] =
            POKETCH_CALC_DISPLAY_TILE_BASE + i;

        tilemap[row + 32 + POKETCH_CALC_DISPLAY_TILE_LEFT + i] =
            POKETCH_CALC_DISPLAY_TILE_BASE
            + POKETCH_CALC_DISPLAY_TILE_COUNT + i;
    }

    tilemap[row + POKETCH_CALC_OPERATOR_TILE_LEFT] =
        POKETCH_CALC_DISPLAY_TILE_BASE
        + 2 * POKETCH_CALC_DISPLAY_TILE_COUNT;

    tilemap[row + POKETCH_CALC_OPERATOR_TILE_LEFT + 1] =
        POKETCH_CALC_DISPLAY_TILE_BASE
        + 2 * POKETCH_CALC_DISPLAY_TILE_COUNT + 1;

    tilemap[row + 32 + POKETCH_CALC_OPERATOR_TILE_LEFT] =
        POKETCH_CALC_DISPLAY_TILE_BASE
        + 2 * POKETCH_CALC_DISPLAY_TILE_COUNT + 2;

    tilemap[row + 32 + POKETCH_CALC_OPERATOR_TILE_LEFT + 1] =
        POKETCH_CALC_DISPLAY_TILE_BASE
        + 2 * POKETCH_CALC_DISPLAY_TILE_COUNT + 3;
}

static u8 GetPoketchTilePixel(const u8 *tile, u8 x, u8 y)
{
    u8 packed = tile[(y * 8 + x) >> 1];
    return (x & 1) ? packed >> 4 : packed & 0xF;
}

static void SetPoketchTilePixel(u8 *tile, u8 x, u8 y, u8 color)
{
    u8 *packed = &tile[(y * 8 + x) >> 1];

    if (x & 1)
        *packed = (*packed & 0x0F) | (color << 4);
    else
        *packed = (*packed & 0xF0) | color;
}

static u8 GetPoketchColorBrightness(u16 color)
{
    u32 red = color & 31;
    u32 green = (color >> 5) & 31;
    u32 blue = (color >> 10) & 31;

    return (red * 77 + green * 150 + blue * 29) >> 8;
}

static u8 GetPoketchTeamPreviewColorIndex(u16 color)
{
    u8 brightness = GetPoketchColorBrightness(color);

    if (brightness >= 24)
        return 1;
    if (brightness >= 16)
        return 2;
    if (brightness >= 8)
        return 3;
    return 4;
}

static void SetPoketchTeamPreviewPixel(u16 screenX, u16 screenY, u8 color)
{
    u16 tileX, tileY, tileIndex;

    if (screenX < POKETCH_TEAM_PREVIEW_TILE_LEFT * 8
     || screenX >= (POKETCH_TEAM_PREVIEW_TILE_LEFT + POKETCH_TEAM_PREVIEW_TILE_WIDTH) * 8
     || screenY < POKETCH_TEAM_PREVIEW_TILE_TOP * 8
     || screenY >= (POKETCH_TEAM_PREVIEW_TILE_TOP + POKETCH_TEAM_PREVIEW_TILE_HEIGHT) * 8)
        return;

    // The original list uses three shades; map the darkest source color to shade 3.
    if (color == 4)
        color = 3;

    tileX = screenX / 8 - POKETCH_TEAM_PREVIEW_TILE_LEFT;
    tileY = screenY / 8 - POKETCH_TEAM_PREVIEW_TILE_TOP;
    tileIndex = tileY * POKETCH_TEAM_PREVIEW_TILE_WIDTH + tileX;

    SetPoketchTilePixel(
        &sPoketchPokemonListTiles[tileIndex * 32],
        screenX % 8,
        screenY % 8,
        color);
}


static u8 GetPoketchPedometerFontPixel(u8 digit, u8 x, u8 y)
{
    // Font atlas order is 1-9, then 0.
    u8 glyph = (digit + 9) % 10;
    u16 atlasX = glyph * 16 + x;
    u16 tileIndex = (y / 8) * 20 + (atlasX / 8);

    return GetPoketchTilePixel(
        &sPoketchPedometerFontTiles[tileIndex * 32],
        atlasX % 8,
        y % 8);
}

static void DrawPedometerDisplay(void)
{
    u16 *tilemap = GetBgTilemapBuffer(0);
    u32 count = GetPoketchStepCount();
    u8 digits[5];
    u8 i, tileX, tileY, x, y, pixel;
    u16 mapOffset, sourceTile, screenX, screenY, displayTileIndex;

    if (tilemap == NULL)
        return;

    // Reset invalid save data rather than displaying an out-of-range count.
    if (count > POKETCH_STEP_COUNT_MAX)
    {
        count = 0;
        SetPoketchStepCount(0);
    }

    // Always render exactly five digits, including leading zeroes.
    for (i = 5; i > 0; i--)
    {
        digits[i - 1] = count % 10;
        count /= 10;
    }

    // Keep the original LCD shading behind the counter digits.
    for (tileY = 0; tileY < 5; tileY++)
    {
        for (tileX = 0; tileX < 11; tileX++)
        {
            mapOffset = (tileY + 4) * POKETCH_TILEMAP_WIDTH + tileX + 8;
            sourceTile = tilemap[mapOffset] & 0x03FF;

            memcpy(
                &sPoketchPedometerDisplayTiles[(tileY * 11 + tileX) * 32],
                &sPoketchPedometerTiles[sourceTile * 32],
                32);
        }
    }

    // Each 16-by-30 glyph is doubled horizontally across the display.
    for (i = 0; i < 5; i++)
    {
        for (y = 0; y < 30; y++)
        {
            for (x = 0; x < 16; x++)
            {
                pixel = GetPoketchPedometerFontPixel(digits[i], x, y);

                // Palette index 1 is the font atlas background.
                if (pixel == 1)
                    continue;

                screenX = 69 + i * 16 + x;
                screenY = 37 + y;
                displayTileIndex =
                    ((screenY / 8 - 4) * 11) + (screenX / 8 - 8);

                SetPoketchTilePixel(
                    &sPoketchPedometerDisplayTiles[displayTileIndex * 32],
                    screenX % 8,
                    screenY % 8,
                    pixel);
            }
        }
    }

    LoadBgTiles(
        0,
        sPoketchPedometerDisplayTiles,
        sizeof(sPoketchPedometerDisplayTiles),
        POKETCH_PEDOMETER_DISPLAY_TILE_BASE);

    // Map the LCD to the generated digit tiles.
    for (tileY = 0; tileY < 5; tileY++)
    {
        for (tileX = 0; tileX < 11; tileX++)
        {
            mapOffset = (tileY + 4) * POKETCH_TILEMAP_WIDTH + tileX + 8;
            tilemap[mapOffset] =
                POKETCH_PEDOMETER_DISPLAY_TILE_BASE + tileY * 11 + tileX;
        }
    }
}

static void DrawPedometerResetButton(void)
{
    u16 *tilemap = GetBgTilemapBuffer(0);
    u8 tileX, tileY, px, py, index = 0;
    u8 pixel;
    u16 mapOffset, sourceTile, screenX, screenY;

    if (sPedometerPressedTimer == 0 || tilemap == NULL)
        return;

    // Copy the button area before changing its pressed appearance.
    for (tileY = 0; tileY < 8; tileY++)
    {
        for (tileX = 0; tileX < 9; tileX++)
        {
            mapOffset =
                (tileY + 10) * POKETCH_TILEMAP_WIDTH + tileX + 9;
            sourceTile = tilemap[mapOffset] & 0x03FF;

            memcpy(
                &sPoketchPedometerButtonTiles[index * 32],
                &sPoketchPedometerTiles[sourceTile * 32],
                32);

            // The tile buffer includes pixels outside the reset button; leave them alone.
            for (py = 0; py < 8; py++)
            {
                for (px = 0; px < 8; px++)
                {
                    screenX = (tileX + 9) * 8 + px;
                    screenY = (tileY + 10) * 8 + py;

                    if (screenX < 76 || screenX >= 140
                     || screenY < 86 || screenY >= 141)
                        continue;

                    pixel = GetPoketchTilePixel(
                        &sPoketchPedometerButtonTiles[index * 32],
                        px,
                        py);

                    // Leave the button's outline and shadow unchanged.
                    if (pixel == 1)
                    {
                        SetPoketchTilePixel(
                            &sPoketchPedometerButtonTiles[index * 32],
                            px,
                            py,
                            2);
                    }
                }
            }

            index++;
        }
    }

    LoadBgTiles(
        0,
        sPoketchPedometerButtonTiles,
        sizeof(sPoketchPedometerButtonTiles),
        POKETCH_PEDOMETER_BUTTON_TILE_BASE);

    index = 0;
    for (tileY = 0; tileY < 8; tileY++)
    {
        for (tileX = 0; tileX < 9; tileX++)
        {
            mapOffset =
                (tileY + 10) * POKETCH_TILEMAP_WIDTH + tileX + 9;
            tilemap[mapOffset] =
                POKETCH_PEDOMETER_BUTTON_TILE_BASE + index;
            index++;
        }
    }
}

static void DrawPoketchTeamPreviewHPBar(u16 x, u16 y, u16 hp, u16 maxHp)
{
    u32 fillPixels = 0;
    u8 fillColor = 2;
    u8 px, py, color;

    if (maxHp != 0)
    {
        if (hp > maxHp)
            hp = maxHp;

        fillPixels = (hp * (POKETCH_TEAM_PREVIEW_HP_BAR_WIDTH - 4)) / maxHp;

        if (hp * 5 <= maxHp)
            fillColor = 4;
        else if (hp * 2 <= maxHp)
            fillColor = 3;

    }

    for (py = 0; py < POKETCH_TEAM_PREVIEW_HP_BAR_HEIGHT; py++)
    {
        for (px = 0; px < POKETCH_TEAM_PREVIEW_HP_BAR_WIDTH; px++)
        {
            if (px < 2 || px >= POKETCH_TEAM_PREVIEW_HP_BAR_WIDTH - 2
             || py < 2 || py >= POKETCH_TEAM_PREVIEW_HP_BAR_HEIGHT - 2)
                color = 4;
            else if (px - 2 < fillPixels)
                color = fillColor;
            else
                color = 1;

            SetPoketchTeamPreviewPixel(x + px, y + py, color);
        }
    }
}

static void DrawPoketchTeamPreviewItem(enum Item item, u16 screenX, u16 screenY)
{
    u8 x, y, pixel, color;

    if (item == ITEM_NONE)
        return;

    // The item marker is a 6x8 image doubled to 12x16 pixels.
    for (y = 0; y < 16; y++)
    {
        for (x = 0; x < 12; x++)
        {
            pixel = GetPoketchTilePixel(
                sPoketchTeamPreviewItemTiles,
                x / 2,
                y / 2);

            switch (pixel)
            {
            case 1:
                color = 1;
                break;
            case 2:
                color = 4;
                break;
            case 3:
                color = 2;
                break;
            default:
                continue;
            }

            SetPoketchTeamPreviewPixel(screenX + x, screenY + y, color);
        }
    }
}

static void DrawPoketchTeamPreviewEntry(
    struct Pokemon *mon,
    u8 slot,
    enum PoketchTeamPreviewPass pass)
{
    enum Species species;
    enum Item heldItem;
    const u8 *iconTiles;
    const u16 *iconPalette;
    u32 personality;
    u16 hp, maxHp, centerX, barY, tileIndex;
    u8 x, y, pixel;
    bool32 isEgg;
    s32 top, bottom, spriteBottom, dx, dy;

    centerX = 65 + (slot % 2) * 89;
    barY = 57 + (slot / 2) * 40;

    if (pass == POKETCH_PREVIEW_PASS_HP_BAR)
    {
        hp = GetMonData(mon, MON_DATA_HP);
        maxHp = GetMonData(mon, MON_DATA_MAX_HP);
        DrawPoketchTeamPreviewHPBar(centerX - 33, barY, hp, maxHp);
        return;
    }

    if (pass == POKETCH_PREVIEW_PASS_ITEM)
    {
        heldItem = GetMonData(mon, MON_DATA_HELD_ITEM);
        DrawPoketchTeamPreviewItem(heldItem, centerX + 21, barY - 14);
        return;
    }

    species = GetMonData(mon, MON_DATA_SPECIES_OR_EGG);
    personality = GetMonData(mon, MON_DATA_PERSONALITY);
    isEgg = GetMonData(mon, MON_DATA_IS_EGG);
    hp = GetMonData(mon, MON_DATA_HP);

    iconTiles = GetMonIconPtrIsEgg(species, personality, isEgg);
    iconPalette = GetMonIconPalettePtr(species, personality, isEgg);

    // Icon tiles include transparent padding. Align the visible pixels, not that padding.
    for (bottom = 32; bottom > 0; bottom--)
    {
        y = bottom - 1;
        for (x = 0; x < 32; x++)
        {
            tileIndex = (y / 8) * 4 + (x / 8);
            if (GetPoketchTilePixel(&iconTiles[tileIndex * 32], x % 8, y % 8) != 0)
                break;
        }
        if (x < 32)
            break;
    }

    for (top = 0; top < bottom; top++)
    {
        for (x = 0; x < 32; x++)
        {
            tileIndex = (top / 8) * 4 + (x / 8);
            if (GetPoketchTilePixel(&iconTiles[tileIndex * 32], x % 8, top % 8) != 0)
                break;
        }
        if (x < 32)
            break;
    }

    spriteBottom = max(barY + 2, 16 + (bottom - top) * 2);

    for (dy = 0; dy < bottom * 2; dy++)
    {
        y = dy / 2;
        for (dx = 0; dx < 64; dx++)
        {
            x = dx / 2;
            tileIndex = (y / 8) * 4 + (x / 8);
            pixel = GetPoketchTilePixel(
                &iconTiles[tileIndex * 32],
                x % 8,
                y % 8);

            if (pixel != 0)
            {
                u8 color = (hp == 0)
                    ? 4
                    : GetPoketchTeamPreviewColorIndex(iconPalette[pixel]);

                SetPoketchTeamPreviewPixel(
                    centerX - 32 + dx,
                    spriteBottom - bottom * 2 + dy,
                    color);
            }
        }
    }
}

static const struct OamData sPoketchAppSelectorOamData =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(32x32),
    .size = SPRITE_SIZE(32x32),
    .priority = 0,
};

static const struct SpriteFrameImage sPoketchAppSelectorImages[] =
{
    {
        .data = sPoketchAppSelectorTiles,
        .size = POKETCH_SELECTOR_SPRITE_SIZE,
        .relativeFrames = FALSE,
    },
};

static const struct SpriteTemplate sPoketchAppSelectorSpriteTemplate =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_POKETCH_SELECTOR_PALETTE,
    .oam = &sPoketchAppSelectorOamData,
    .anims = gDummySpriteAnimTable,
    .images = sPoketchAppSelectorImages,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static u16 GetPoketchLightestThemeColor(void)
{
    const u16 *theme = sPoketchThemePalettes[sCurrentTheme];
    u16 lightest = theme[0];
    u8 i;

    for (i = 1; i < ARRAY_COUNT(sPoketchThemePalettes[0]); i++)
    {
        if (GetPoketchColorBrightness(theme[i])
         > GetPoketchColorBrightness(lightest))
            lightest = theme[i];
    }

    return lightest;
}

static void BuildPoketchAppSelectorSpriteTiles(u8 number)
{
    u8 x, y, digit, pixel;
    u16 tileIndex;

    // Keep selector graphics separate from the Pedometer display upload.
    memset(sPoketchAppSelectorTiles, 0, POKETCH_SELECTOR_SPRITE_SIZE);

    for (y = 0; y < 30; y++)
    {
        for (x = 0; x < 32; x++)
        {
            digit = (x < 16) ? number / 10 : number % 10;
            pixel = GetPoketchPedometerFontPixel(digit, x % 16, y);

            // Palette index 1 is the foreground in the digit font.
            if (pixel == 1)
                continue;

            tileIndex = (y / 8) * 4 + (x / 8);
            SetPoketchTilePixel(
                &sPoketchAppSelectorTiles[tileIndex * 32],
                x % 8,
                y % 8,
                1);
        }
    }
}

static void UpdatePoketchAppSelectorSprite(u8 number)
{
    struct Sprite *sprite;

    if (sPoketchAppSelectorSpriteId >= MAX_SPRITES)
        return;

    BuildPoketchAppSelectorSpriteTiles(number);
    sprite = &gSprites[sPoketchAppSelectorSpriteId];
    RequestSpriteCopy(
        sPoketchAppSelectorTiles,
        (u8 *)(OBJ_VRAM0 + sprite->oam.tileNum * TILE_SIZE_4BPP),
        POKETCH_SELECTOR_SPRITE_SIZE);
}

static bool32 CreatePoketchAppSelectorSprite(u8 number)
{
    u16 palette[16] = {0};
    struct SpritePalette spritePalette;
    u32 spriteId;
    u32 paletteIndex;

    BuildPoketchAppSelectorSpriteTiles(number);
    palette[1] = GetPoketchLightestThemeColor();

    spritePalette.data = palette;
    spritePalette.tag = TAG_POKETCH_SELECTOR_PALETTE;
    paletteIndex = LoadSpritePalette(&spritePalette);
    if (paletteIndex == 0xFF)
        return FALSE;

    spriteId = CreateSpriteUnchecked(&sPoketchAppSelectorSpriteTemplate, 180, 32, 0);
    if (spriteId >= MAX_SPRITES)
    {
        FreeSpritePaletteByTag(TAG_POKETCH_SELECTOR_PALETTE);
        return FALSE;
    }

    sPoketchAppSelectorSpriteId = spriteId;
    UpdatePoketchAppSelectorSprite(number);
    return TRUE;
}

static void DestroyPoketchAppSelectorSprite(void)
{
    if (sPoketchAppSelectorSpriteId < MAX_SPRITES)
        DestroySprite(&gSprites[sPoketchAppSelectorSpriteId]);

    sPoketchAppSelectorSpriteId = SPRITE_NONE;
    FreeSpritePaletteByTag(TAG_POKETCH_SELECTOR_PALETTE);
}

static void LoadPoketchTeamPreviewPalette(void)
{
    u16 palette[16];
    u16 shades[4];
    u16 temp;
    u8 i, j;

    memcpy(palette, sPoketchBgPalette, sizeof(palette));
    memcpy(shades, sPoketchThemePalettes[sCurrentTheme], sizeof(shades));

    // Keep the lightest theme shade at palette index 1.
    for (i = 0; i < ARRAY_COUNT(shades); i++)
    {
        for (j = i + 1; j < ARRAY_COUNT(shades); j++)
        {
            if (GetPoketchColorBrightness(shades[j])
             > GetPoketchColorBrightness(shades[i]))
            {
                temp = shades[i];
                shades[i] = shades[j];
                shades[j] = temp;
            }
        }
    }

    memcpy(&palette[1], shades, sizeof(shades));
    LoadPalette(palette, BG_PLTT_ID(1), sizeof(palette));
}

static void DrawPoketchPokemonTeamPreview(void)
{
    u16 *tilemap = GetBgTilemapBuffer(0);
    u16 mapOffset;
    u8 tileX, tileY, slot, partyCount;
    enum PoketchTeamPreviewPass pass;
    u16 index;

    if (tilemap == NULL)
        return;

    partyCount = CalculatePlayerPartyCount();
    LoadPoketchTeamPreviewPalette();

    // Preserve the LCD frame around the party preview.
    for (tileY = 0; tileY < POKETCH_TEAM_PREVIEW_TILE_HEIGHT; tileY++)
    {
        for (tileX = 0; tileX < POKETCH_TEAM_PREVIEW_TILE_WIDTH; tileX++)
        {
            mapOffset =
                (tileY + POKETCH_TEAM_PREVIEW_TILE_TOP) * POKETCH_TILEMAP_WIDTH
                + tileX + POKETCH_TEAM_PREVIEW_TILE_LEFT;

            memcpy(
                &sPoketchPokemonListTiles[(tileY * POKETCH_TEAM_PREVIEW_TILE_WIDTH + tileX) * 32],
                &sPoketchBgNoClockTiles[(tilemap[mapOffset] & 0x03FF) * 32],
                32);
        }
    }

    // Draw all HP bars first, then icons, then held-item markers so the
    // sprites overlap the bars and lower rows stay in front.
    for (pass = POKETCH_PREVIEW_PASS_HP_BAR;
         pass <= POKETCH_PREVIEW_PASS_ITEM;
         pass++)
    {
        for (slot = 0; slot < partyCount; slot++)
        {
            struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][slot];

            if (!GetMonData(mon, MON_DATA_SANITY_HAS_SPECIES))
                continue;

            DrawPoketchTeamPreviewEntry(mon, slot, pass);
        }
    }

    LoadBgTiles(
        0,
        sPoketchPokemonListTiles,
        sizeof(sPoketchPokemonListTiles),
        POKETCH_TEAM_PREVIEW_TILE_BASE);

    // Sort the four theme shades so the preview can use brightness indices.
    index = 0;
    for (tileY = 0; tileY < POKETCH_TEAM_PREVIEW_TILE_HEIGHT; tileY++)
    {
        for (tileX = 0; tileX < POKETCH_TEAM_PREVIEW_TILE_WIDTH; tileX++)
        {
            mapOffset =
                (tileY + POKETCH_TEAM_PREVIEW_TILE_TOP) * POKETCH_TILEMAP_WIDTH
                + tileX + POKETCH_TEAM_PREVIEW_TILE_LEFT;

            tilemap[mapOffset] =
                (1 << 12) | (POKETCH_TEAM_PREVIEW_TILE_BASE + index);
            index++;
        }
    }
}

static void LoadPoketchCalcHighlightPalettes(void)
{
    u16 selected[16];
    u16 pressed[16];
    u16 accent;

    memcpy(selected, sPoketchBgPalette, sizeof(selected));
    memcpy(pressed, sPoketchBgPalette, sizeof(pressed));

    memcpy(&selected[1], sPoketchThemePalettes[sCurrentTheme], sizeof(sPoketchThemePalettes[0]));
    memcpy(&pressed[1], sPoketchThemePalettes[sCurrentTheme], sizeof(sPoketchThemePalettes[0]));

    accent = (gSaveBlock2Ptr->playerGender == FEMALE)
        ? POKETCH_FEMALE_ACCENT_COLOR
        : POKETCH_MALE_ACCENT_COLOR;

    selected[10] = accent;
    pressed[10] = accent;

    // Index 5 is unused by the art, so it can hold the selection tint.
    selected[POKETCH_CALC_HIGHLIGHT_RESTORE_INDEX] =
        AdjustPoketchColor(sPoketchThemePalettes[sCurrentTheme][0], 5);
    pressed[POKETCH_CALC_HIGHLIGHT_RESTORE_INDEX] =
        AdjustPoketchColor(sPoketchThemePalettes[sCurrentTheme][0], -6);

    LoadPalette(selected, BG_PLTT_ID(1), sizeof(selected));
    LoadPalette(pressed, BG_PLTT_ID(2), sizeof(pressed));
}

static void DrawCalculatorButtonHighlight(void)
{
    const struct PoketchCalculatorButtonRect *rect =
        &sPoketchCalcButtonRects[sCalcSelectedButton];
    u16 *tilemap = GetBgTilemapBuffer(0);
    u16 paletteBank = (sCalcPressedTimer != 0) ? 2 : 1;
    u32 firstX = rect->x / 8;
    u32 firstY = rect->y / 8;
    u32 lastX = (rect->x + rect->width - 1) / 8;
    u32 lastY = (rect->y + rect->height - 1) / 8;
    u32 columns = lastX - firstX + 1;
    u32 rows = lastY - firstY + 1;
    u32 tileCount = columns * rows;
    u32 tileX, tileY, px, py, index = 0;

    if (tileCount > POKETCH_CALC_DYNAMIC_TILE_COUNT)
        return;

    LoadPoketchCalcHighlightPalettes();

    // Build the selected tiles in RAM before copying them to VRAM.
    for (tileY = firstY; tileY <= lastY; tileY++)
    {
        for (tileX = firstX; tileX <= lastX; tileX++)
        {
            u8 *tile = &sPoketchCalcHighlightTiles[index * 32];
            u32 sourceIndex = tileY * POKETCH_ART_TILES_WIDE + tileX;

            memcpy(tile, &sPoketchCalculatorTiles[sourceIndex * 32], 32);

            for (py = 0; py < 8; py++)
            {
                for (px = 0; px < 8; px++)
                {
                    u32 screenX = tileX * 8 + px;
                    u32 screenY = tileY * 8 + py;
                    bool8 insideButton =
                        screenX > rect->x
                        && screenX < rect->x + rect->width - 1
                        && screenY > rect->y
                        && screenY < rect->y + rect->height - 1;
                    u8 pixel = GetPoketchTilePixel(tile, px, py);

                    // Tint only the inset fill; the black outline stays unchanged.
                    if (pixel == 1 && insideButton)
                    {
                        SetPoketchTilePixel(
                            tile, px, py,
                            POKETCH_CALC_HIGHLIGHT_RESTORE_INDEX);
                    }
                }
            }

            index++;
        }
    }

    // Finish the tile upload before mapping the new tiles.
    LoadBgTiles(
        0,
        sPoketchCalcHighlightTiles,
        tileCount * 32,
        POKETCH_CALC_DYNAMIC_TILE_BASE);

    index = 0;
    for (tileY = firstY; tileY <= lastY; tileY++)
    {
        for (tileX = firstX; tileX <= lastX; tileX++)
        {
            u32 mapOffset = tileY * POKETCH_TILEMAP_WIDTH + tileX;
            u16 dynamicTile = POKETCH_CALC_DYNAMIC_TILE_BASE + index;

            tilemap[mapOffset] =
                (dynamicTile & 0x03FF) | (paletteBank << 12);
            index++;
        }
    }
}


static void ApplyPoketchSideButtonPalette(void)
{
    u16 *tilemap = GetBgTilemapBuffer(0);
    u16 upperPalette;
    u16 lowerPalette;
    u8 x, y;

    if (tilemap == NULL)
        return;

    upperPalette =
        (sPoketchPressedSideButton == POKETCH_SIDE_BUTTON_UPPER)
        ? (POKETCH_SIDE_BUTTON_PALETTE << 12)
        : 0;

    lowerPalette =
        (sPoketchPressedSideButton == POKETCH_SIDE_BUTTON_LOWER)
        ? (POKETCH_SIDE_BUTTON_PALETTE << 12)
        : 0;

    // Upper physical button: x=26..29, y=4..9.
    for (y = 4; y <= 9; y++)
    {
        for (x = 26; x <= 29; x++)
        {
            u16 *entry = &tilemap[y * POKETCH_TILEMAP_WIDTH + x];
            *entry = (*entry & 0x0FFF) | upperPalette;
        }
    }

    // Lower physical button: x=26..29, y=10..16.
    for (y = 10; y <= 16; y++)
    {
        for (x = 26; x <= 29; x++)
        {
            u16 *entry = &tilemap[y * POKETCH_TILEMAP_WIDTH + x];
            *entry = (*entry & 0x0FFF) | lowerPalette;
        }
    }
}

// Replace only the LCD pixels; the surrounding housing stays in charblock 2.
// Skip the merge when the requested artwork is already there.
static void MergePoketchLcdTiles(const u8 *tiles)
{
    volatile u16 *dest;
    u16 tile;
    u8 y, halfword, pixel;
    u32 tileX, tileY;
    u32 screenX, screenY;
    u32 wordOffset, sourceByteOffset;
    u16 sourceWord, destWord;

    if (tiles == sPoketchLcdArt)
        return;
    sPoketchLcdArt = tiles;

    // VRAM must be updated with aligned 16-bit writes. Each word contains
    // four 4bpp pixels; preserve any pixels outside the LCD rectangle.
    dest = (volatile u16 *)BG_CHAR_ADDR(POKETCH_SLIDE_CHAR_BASE);
    for (tile = 0; tile < sizeof(sPoketchBgTiles) / 32; tile++)
    {
        tileX = tile % POKETCH_ART_TILES_WIDE;
        tileY = tile / POKETCH_ART_TILES_WIDE;

        for (y = 0; y < 8; y++)
        {
            screenY = tileY * 8 + y;
            if (screenY < POKETCH_TRANSITION_TOP || screenY >= POKETCH_TRANSITION_BOTTOM)
                continue;

            for (halfword = 0; halfword < 2; halfword++)
            {
                sourceByteOffset = tile * 32 + y * 4 + halfword * 2;
                sourceWord = tiles[sourceByteOffset]
                           | (tiles[sourceByteOffset + 1] << 8);
                wordOffset = tile * 16 + y * 2 + halfword;
                destWord = dest[wordOffset];

                for (pixel = 0; pixel < 4; pixel++)
                {
                    screenX = tileX * 8 + halfword * 4 + pixel;
                    if (screenX >= POKETCH_TRANSITION_LEFT
                     && screenX < POKETCH_TRANSITION_RIGHT)
                    {
                        u16 mask = 0xF << (pixel * 4);
                        destWord = (destWord & ~mask) | (sourceWord & mask);
                    }
                }

                dest[wordOffset] = destWord;
            }
        }
    }
}

// Without the slide handoff, load the complete background as usual.
static void LoadPoketchBackgroundTiles(const u8 *tiles)
{
    if (sPoketchSlideHandoff)
        MergePoketchLcdTiles(tiles);
    else
        LoadBgTiles(0, tiles, sizeof(sPoketchBgTiles), 0);
}

// Keep the slide artwork in sync with DrawContent().
static const u8 *GetPoketchAppArtwork(enum PoketchApp app)
{
    if (app == POKETCH_APP_DIGITAL_WATCH)
        return sPoketchBgTiles;
    if (app == POKETCH_APP_CALCULATOR)
        return sPoketchCalculatorTiles;
    if (app == POKETCH_APP_PEDOMETER)
        return sPoketchPedometerTiles;
    return sPoketchBgNoClockTiles;
}

static void DrawContent(enum PoketchApp app)
{
    if (app == POKETCH_APP_DIGITAL_WATCH)
    {
        if (!sClockArtworkLoaded)
        {
            LoadPoketchBackgroundTiles(sPoketchBgTiles);
            LoadBgTiles(
                0,
                sPoketchDigitTiles,
                sizeof(sPoketchDigitTiles),
                POKETCH_DIGIT_TILE_BASE);
            sClockArtworkLoaded = TRUE;
            sCalculatorArtworkLoaded = FALSE;
            sPedometerArtworkLoaded = FALSE;
        }
    }
    else if (app == POKETCH_APP_CALCULATOR)
    {
        if (!sPoketchSlideHandoff || !sCalculatorArtworkLoaded)
        {
            LoadPoketchBackgroundTiles(sPoketchCalculatorTiles);
            LoadBgTiles(
                0,
                sPoketchCalcFontTiles,
                sizeof(sPoketchCalcFontTiles),
                POKETCH_CALC_FONT_TILE_BASE);
            sCalculatorArtworkLoaded = TRUE;
            sClockArtworkLoaded = FALSE;
            sPedometerArtworkLoaded = FALSE;
        }
    }
    else if (app == POKETCH_APP_PEDOMETER)
    {
        if (!sPedometerArtworkLoaded)
        {
            LoadPoketchBackgroundTiles(sPoketchPedometerTiles);
            LoadBgTiles(
                0,
                sPoketchPedometerFontTiles,
                sizeof(sPoketchPedometerFontTiles),
                POKETCH_PEDOMETER_FONT_TILE_BASE);
            sPedometerArtworkLoaded = TRUE;
        }

        sClockArtworkLoaded = FALSE;
        sCalculatorArtworkLoaded = FALSE;
    }
    else
    {
        if (app == POKETCH_APP_POKEMON_LIST
         || sClockArtworkLoaded
         || sCalculatorArtworkLoaded
         || sPedometerArtworkLoaded)
            LoadPoketchBackgroundTiles(sPoketchBgNoClockTiles);

        sClockArtworkLoaded = FALSE;
        sCalculatorArtworkLoaded = FALSE;
        sPedometerArtworkLoaded = FALSE;
    }

    CopyToBgTilemapBuffer(0, sPoketchBgTilemap, sizeof(sPoketchBgTilemap), 0);

    switch (app)
    {
    case POKETCH_APP_DIGITAL_WATCH:
        DrawDigitalWatch();
        break;
    case POKETCH_APP_CALCULATOR:
        DrawCalculatorDisplay();
        DrawCalculatorButtonHighlight();
        break;
    case POKETCH_APP_PEDOMETER:
        DrawPedometerDisplay();
        DrawPedometerResetButton();
        break;
    case POKETCH_APP_POKEMON_LIST:
        DrawPoketchPokemonTeamPreview();
        break;
    default:
        // Unimplemented apps use the plain LCD background until their screen is added.
        break;
    }

    ApplyPoketchSideButtonPalette();

    CopyBgTilemapBufferToVram(0);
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
    void *tilemap;

    if (gPaletteFade.active)
        return;

    tilemap = GetBgTilemapBuffer(0);
    if (tilemap != NULL)
        Free(tilemap);
    UnsetBgTilemapBuffer(0);

    DestroyTask(taskId);
    gFieldCallback = FieldCB_ReturnFromPoketch;
    SetMainCallback2(CB2_ReturnToField);
}


static void Task_Poketch(u8 taskId);

static void ApplyPoketchTransitionBars(u8 frame)
{
    u16 halfHeight =
        ((POKETCH_TRANSITION_BOTTOM - POKETCH_TRANSITION_TOP) + 1) / 2;
    u16 offset = (halfHeight * frame) / POKETCH_TRANSITION_STEPS;
    u16 topEnd = POKETCH_TRANSITION_TOP + offset;
    u16 bottomStart = POKETCH_TRANSITION_BOTTOM - offset;

    SetGpuReg(
        REG_OFFSET_WIN0H,
        WIN_RANGE(POKETCH_TRANSITION_LEFT, POKETCH_TRANSITION_RIGHT));
    SetGpuReg(
        REG_OFFSET_WIN0V,
        WIN_RANGE(POKETCH_TRANSITION_TOP, topEnd));

    SetGpuReg(
        REG_OFFSET_WIN1H,
        WIN_RANGE(POKETCH_TRANSITION_LEFT, POKETCH_TRANSITION_RIGHT));
    SetGpuReg(
        REG_OFFSET_WIN1V,
        WIN_RANGE(bottomStart, POKETCH_TRANSITION_BOTTOM));

    // Empty windows reveal the black backdrop without blending the device frame.
    SetGpuReg(REG_OFFSET_WININ, 0x0000);
    SetGpuReg(REG_OFFSET_WINOUT, 0x0001);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
}

static void RestorePoketchTransitionRegisters(s16 *data)
{
    // Restore the display mode before restoring the saved window registers.
    SetGpuReg(REG_OFFSET_DISPCNT, (u16)data[4]);

    SetGpuReg(REG_OFFSET_WIN0H, (u16)data[5]);
    SetGpuReg(REG_OFFSET_WIN0V, (u16)data[6]);
    SetGpuReg(REG_OFFSET_WIN1H, (u16)data[7]);
    SetGpuReg(REG_OFFSET_WIN1V, (u16)data[8]);
    SetGpuReg(REG_OFFSET_WININ, (u16)data[9]);
    SetGpuReg(REG_OFFSET_WINOUT, (u16)data[10]);
    SetGpuReg(REG_OFFSET_BLDCNT, (u16)data[11]);
    SetGpuReg(REG_OFFSET_BLDY, (u16)data[12]);
}

static bool32 AdvancePoketchAppSelector(s16 *data, s16 direction)
{
    u8 appCount = GetInstalledPoketchAppCount();

    if (appCount == 0)
        return FALSE;

    if (direction > 0)
        tPoketchSelectorIndex = (tPoketchSelectorIndex + 1) % appCount;
    else
        tPoketchSelectorIndex = (tPoketchSelectorIndex + appCount - 1) % appCount;

    return TRUE;
}

static bool32 StartPoketchAppSelector(s16 *data, s16 direction)
{
    if (!AdvancePoketchAppSelector(data, direction)
     || !CreatePoketchAppSelectorSprite(tPoketchSelectorIndex + 1))
        return FALSE;

    // The black LCD window shows OBJ pixels but keeps the background hidden.
    SetGpuReg(REG_OFFSET_WININ, 0x1010);
    SetGpuReg(
        REG_OFFSET_DISPCNT,
        GetGpuReg(REG_OFFSET_DISPCNT) | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    tPoketchSelectorTimer = POKETCH_SELECTOR_IDLE_FRAMES;
    data[1] = POKETCH_TRANSITION_SELECTING_APP;
    PlaySE(SE_SELECT);
    return TRUE;
}

// Remember presses during the close animation, then show the selector only once the LCD is black.
static void Task_PoketchAppTransition(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (data[1] == POKETCH_TRANSITION_CLOSING)
    {
        if (JOY_NEW(L_BUTTON | R_BUTTON))
            tPoketchTransitionDirection = JOY_NEW(R_BUTTON) ? 1 : -1;

        if (data[2] < POKETCH_TRANSITION_STEPS)
            data[2]++;

        ApplyPoketchTransitionBars(data[2]);

        if (data[2] >= POKETCH_TRANSITION_STEPS)
        {
            sCurrentApp = data[3];
            DrawContent(sCurrentApp);
            ApplyPoketchTransitionBars(POKETCH_TRANSITION_STEPS);
            tPoketchSelectorIndex = GetInstalledPoketchAppIndex(sCurrentApp);

            if (tPoketchTransitionDirection != 0)
            {
                if (!StartPoketchAppSelector(data, tPoketchTransitionDirection))
                    data[1] = POKETCH_TRANSITION_OPENING;
            }
            else
            {
                tPoketchSelectorTimer = POKETCH_SELECTOR_INPUT_FRAMES;
                data[1] = POKETCH_TRANSITION_WAITING_FOR_SELECTOR;
            }
        }

        return;
    }

    if (data[1] == POKETCH_TRANSITION_WAITING_FOR_SELECTOR)
    {
        if (JOY_NEW(L_BUTTON | R_BUTTON))
        {
            s16 direction = JOY_NEW(R_BUTTON) ? 1 : -1;

            if (!StartPoketchAppSelector(data, direction))
                data[1] = POKETCH_TRANSITION_OPENING;
            return;
        }

        if (tPoketchSelectorTimer > 0)
            tPoketchSelectorTimer--;
        if (tPoketchSelectorTimer == 0)
            data[1] = POKETCH_TRANSITION_OPENING;

        return;
    }

    if (data[1] == POKETCH_TRANSITION_SELECTING_APP)
    {
        if (JOY_NEW(L_BUTTON | R_BUTTON))
        {
            s16 direction = JOY_NEW(R_BUTTON) ? 1 : -1;

            if (AdvancePoketchAppSelector(data, direction))
            {
                UpdatePoketchAppSelectorSprite(tPoketchSelectorIndex + 1);
                tPoketchSelectorTimer = POKETCH_SELECTOR_IDLE_FRAMES;
                PlaySE(SE_SELECT);
            }
        }
        else if (!JOY_HELD(L_BUTTON | R_BUTTON) && tPoketchSelectorTimer > 0)
        {
            tPoketchSelectorTimer--;
        }

        if (tPoketchSelectorTimer == 0)
        {
            sCurrentApp = GetInstalledPoketchAppByIndex(tPoketchSelectorIndex);
            DestroyPoketchAppSelectorSprite();
            SetGpuReg(
                REG_OFFSET_DISPCNT,
                GetGpuReg(REG_OFFSET_DISPCNT) & ~(DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP));
            ApplyPoketchTransitionBars(POKETCH_TRANSITION_STEPS);
            DrawContent(sCurrentApp);
            data[1] = POKETCH_TRANSITION_OPENING;
        }

        return;
    }

    if (data[1] == POKETCH_TRANSITION_OPENING)
    {
        // Wait for queued graphics copies before revealing the new app.
        if (CheckForSpaceForDma3Request(-1) == -1)
            return;

        if (data[2] > 0)
            data[2]--;

        ApplyPoketchTransitionBars(data[2]);

        if (data[2] == 0)
        {
            // Clear the side-button highlight once the new app is visible.
            sPoketchPressedSideButton = POKETCH_SIDE_BUTTON_NONE;
            ApplyPoketchSideButtonPalette();
            CopyBgTilemapBufferToVram(0);

            RestorePoketchTransitionRegisters(data);
            tRedrawTimer = REDRAW_INTERVAL_FRAMES;
            gTasks[taskId].func = Task_Poketch;
        }
    }
}

static void StartPoketchAppTransition(u8 taskId, u8 targetApp)
{
    s16 *data = gTasks[taskId].data;

    // Save the display registers changed by the transition.
    data[4] = GetGpuReg(REG_OFFSET_DISPCNT);
    data[5] = GetGpuReg(REG_OFFSET_WIN0H);
    data[6] = GetGpuReg(REG_OFFSET_WIN0V);
    data[7] = GetGpuReg(REG_OFFSET_WIN1H);
    data[8] = GetGpuReg(REG_OFFSET_WIN1V);
    data[9] = GetGpuReg(REG_OFFSET_WININ);
    data[10] = GetGpuReg(REG_OFFSET_WINOUT);
    data[11] = GetGpuReg(REG_OFFSET_BLDCNT);
    data[12] = GetGpuReg(REG_OFFSET_BLDY);

    data[1] = POKETCH_TRANSITION_CLOSING;
    data[2] = 0;
    data[3] = targetApp;
    tPoketchTransitionDirection = 0;

    ApplyPoketchTransitionBars(0);

    // Enable the windows without changing the other display layers.
    SetGpuReg(
        REG_OFFSET_DISPCNT,
        (u16)data[4] | DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);

    gTasks[taskId].func = Task_PoketchAppTransition;
}

static void Task_Poketch(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u8 direction = 0xFF;

    if (gPaletteFade.active)
        return;

    if (JOY_NEW(B_BUTTON))
    {
        sPedometerPressedTimer = 0;
        PlaySE(SE_PC_OFF);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        gTasks[taskId].func = Task_ExitToField;
        return;
    }

    if (sCurrentApp == POKETCH_APP_CALCULATOR)
    {
        if (sCalcPressedTimer != 0)
        {
            sCalcPressedTimer--;
            if (sCalcPressedTimer == 0)
                DrawContent(sCurrentApp);
        }

        if (JOY_NEW(DPAD_LEFT))
            direction = CALC_DIR_LEFT;
        else if (JOY_NEW(DPAD_RIGHT))
            direction = CALC_DIR_RIGHT;
        else if (JOY_NEW(DPAD_UP))
            direction = CALC_DIR_UP;
        else if (JOY_NEW(DPAD_DOWN))
            direction = CALC_DIR_DOWN;

        if (direction != 0xFF)
        {
            sCalcSelectedButton = sPoketchCalcNavigation[sCalcSelectedButton][direction];
            sCalcPressedTimer = 0;
            PlaySE(SE_SELECT);
            DrawContent(sCurrentApp);
            tRedrawTimer = REDRAW_INTERVAL_FRAMES;
            return;
        }

        if (JOY_NEW(A_BUTTON))
        {
            PoketchCalcHandleButton(sCalcSelectedButton);
            sCalcPressedTimer = 8;
            PlaySE(SE_SELECT);
            DrawContent(sCurrentApp);
            tRedrawTimer = REDRAW_INTERVAL_FRAMES;
            return;
        }
    }
    else if (sCurrentApp == POKETCH_APP_PEDOMETER)
    {
        sCalcPressedTimer = 0;

        if (sPedometerPressedTimer != 0)
        {
            sPedometerPressedTimer--;
            if (sPedometerPressedTimer == 0)
                DrawContent(sCurrentApp);
        }

        if (JOY_NEW(A_BUTTON))
        {
            SetPoketchStepCount(0);
            sPedometerPressedTimer = 8;
            PlaySE(SE_SELECT);
            DrawContent(sCurrentApp);
            tRedrawTimer = REDRAW_INTERVAL_FRAMES;
            return;
        }
    }
    else
    {
        sCalcPressedTimer = 0;
        sPedometerPressedTimer = 0;
    }

    if (JOY_NEW(SELECT_BUTTON))
    {
        sCurrentTheme = (sCurrentTheme + 1) % ARRAY_COUNT(sPoketchThemePalettes);
        LoadPoketchTheme();
        PlaySE(SE_SELECT);

        if (sCurrentApp == POKETCH_APP_POKEMON_LIST)
            LoadPoketchTeamPreviewPalette();
        else
            DrawContent(sCurrentApp);
        return;
    }

    if (JOY_NEW(L_BUTTON | R_BUTTON))
    {
        u8 targetApp = GetAdjacentInstalledApp(
            sCurrentApp,
            JOY_NEW(R_BUTTON) ? 1 : -1);

        sCalcPressedTimer = 0;
        sPedometerPressedTimer = 0;

        // L highlights the upper button; R highlights the lower button.
        sPoketchPressedSideButton = JOY_NEW(R_BUTTON)
            ? POKETCH_SIDE_BUTTON_LOWER
            : POKETCH_SIDE_BUTTON_UPPER;

        ApplyPoketchSideButtonPalette();
        CopyBgTilemapBufferToVram(0);

        PlaySE(SE_SELECT);
        StartPoketchAppTransition(taskId, targetApp);
        return;
    }

    if (--tRedrawTimer <= 0)
    {
        if (sCurrentApp == POKETCH_APP_DIGITAL_WATCH)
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

static void InitBackgrounds(bool32 keepScreenOn)
{
    if (keepScreenOn)
    {
        // Keep BG0 on the slide image until the normal Poketch is ready.
        sPoketchSlideHandoff = TRUE;
        InitBgsFromTemplates(0, &sPoketchSlideBgTemplate, 1);
    }
    else
    {
        ResetBgsAndClearDma3BusyFlags(0);
        sPoketchSlideHandoff = FALSE;
        InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
    }
    ResetAllBgsCoordinates();

    // BG setup creates the template, but the tilemap buffer must be allocated here.
    SetBgTilemapBuffer(0, AllocZeroed(BG_SCREEN_SIZE));

    // Keep the slide art in charblock 2 and merge the app into the LCD area.
    if (!keepScreenOn)
        LoadBgTiles(0, sPoketchBgTiles, sizeof(sPoketchBgTiles), 0);
    sClockArtworkLoaded = TRUE;
    sCalculatorArtworkLoaded = FALSE;
    sPedometerArtworkLoaded = FALSE;
    sPedometerPressedTimer = 0;

    // Clock glyphs use the tile range 600-951.
    LoadBgTiles(
        0,
        sPoketchDigitTiles,
        sizeof(sPoketchDigitTiles),
        POKETCH_DIGIT_TILE_BASE);


}

static void StartPoketchBaseState(void)
{
    sPoketchAppSelectorSpriteId = SPRITE_NONE;
    sCalcSelectedButton = CALC_BTN_SEVEN;
    sCalcPressedTimer = 0;
    PoketchCalcReset();

    LoadPalette(sPoketchBgPalette, BG_PLTT_ID(0), PLTT_SIZE_4BPP);
    LoadPoketchTheme();
    DrawContent(sCurrentApp);
}

// Finish Poketch setup behind the closed LCD, then switch BG0 to the new tilemap.
static void CB2_InitPoketchFromSlide(void)
{
    u8 taskId;
    s16 *data;

    switch (gMain.state)
    {
    case 0:
        // Keep palette transfers running while the new tilemap is hidden.
        ClearScheduledBgCopiesToVram();
        FreeAllSpritePalettes();
        ResetPaletteFade();
        ResetSpriteData();
        ResetTasks();
        // Leave charblock 2 alone; it still contains the visible slide image.
        DmaClearLarge16(3, (void *)BG_CHAR_ADDR(0), 2 * BG_CHAR_SIZE, 0x1000);
        InitBackgrounds(TRUE);
        StartPoketchBaseState();
        gMain.state++;
        break;
    case 1:
        if (IsDma3ManagerBusyWithBgCopy())
            break;

        // Switch to the normal Poketch while WIN0 keeps the LCD black.
        BuildOamBuffer();
        TransferPlttBuffer();
        ShowBg(0);
        SetGpuReg(REG_OFFSET_BG0VOFS, 0);
        SetGpuReg(REG_OFFSET_WINOUT, 0x0001);
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_BG0_ON | DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
        SetVBlankCallback(VBlankCB_Poketch);

        taskId = CreateTask(Task_PoketchAppTransition, 0);
        data = gTasks[taskId].data;
        data[0] = REDRAW_INTERVAL_FRAMES;
        data[1] = POKETCH_TRANSITION_OPENING;
        data[2] = POKETCH_TRANSITION_STEPS;
        data[4] = DISPCNT_BG0_ON; // Restore BG0 after the transition.

        ApplyPoketchTransitionBars(POKETCH_TRANSITION_STEPS);
        gMain.state = 0;
        SetMainCallback2(CB2_Poketch);
        break;
    }
}

// top is the device's upper edge; DISPLAY_HEIGHT puts it below the screen.
static void SetPoketchSlidePosition(u32 top)
{
    u32 displayTop = min(top + POKETCH_TRANSITION_TOP, DISPLAY_HEIGHT);
    u32 displayBottom = min(top + POKETCH_TRANSITION_BOTTOM, DISPLAY_HEIGHT);

    SetGpuReg(REG_OFFSET_BG0VOFS, (u16)(0 - top));
    // WIN0 masks the LCD and WIN1 clips the device to the screen.
    SetGpuReg(REG_OFFSET_WIN1V, WIN_RANGE(top, DISPLAY_HEIGHT));
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(displayTop, displayBottom));
}

static void LoadPoketchSlideGraphics(void)
{
    u16 *tilemap = (u16 *)BG_SCREEN_ADDR(POKETCH_SLIDE_MAP_BASE);
    u16 palette[16];
    u32 i;

    CpuCopy16((const void *)sPoketchBgTiles, (void *)BG_CHAR_ADDR(POKETCH_SLIDE_CHAR_BASE), sizeof(sPoketchBgTiles));

    // Merge the app artwork before starting the slide animation.
    sPoketchLcdArt = sPoketchBgTiles;
    MergePoketchLcdTiles(GetPoketchAppArtwork(sCurrentApp));

    for (i = 0; i < BG_SCREEN_SIZE / 2; i++)
        tilemap[i] = (sPoketchBgTilemap[i] & 0x0FFF) | (POKETCH_SLIDE_PALETTE << 12);

    memcpy(palette, sPoketchBgPalette, sizeof(palette));
    memcpy(&palette[1], sPoketchThemePalettes[sCurrentTheme], sizeof(sPoketchThemePalettes[0]));
    palette[10] = (gSaveBlock2Ptr->playerGender == FEMALE)
        ? POKETCH_FEMALE_ACCENT_COLOR
        : POKETCH_MALE_ACCENT_COLOR;
    LoadPalette(palette, BG_PLTT_ID(POKETCH_SLIDE_PALETTE), sizeof(palette));
}

static void VBlankCB_PoketchSlide(void)
{
    // Leave BG1-3 and their scroll registers untouched.
    TransferPlttBuffer();
}

static void CB2_PoketchSlide(void)
{
    static const u16 sBlack = RGB_BLACK;
    u16 outside;
    u32 remaining;

    switch (gMain.state)
    {
    case 0:
        // Stop overworld effects before reusing BG0 and its graphics memory.
        SetVBlankCallback(NULL);
        SetHBlankCallback(NULL);
        ScanlineEffect_Stop();
        HideBg(0); // BG0 tiles and palette space are reused by the Poketch.
        gMain.state++;
        break;
    case 1:
        CleanupOverworldWindowsAndTilemaps();
        PlayRainStoppingSoundEffect();
        LoadPoketchSlideGraphics();
        LoadPalette(&sBlack, 0, sizeof(sBlack)); // The LCD windows reveal this backdrop.

        // Preserve the overworld outside the Poketch, but hide its text layer.
        outside = 0x3E;
        if (GetGpuReg(REG_OFFSET_DISPCNT) & DISPCNT_WIN0_ON)
            outside = GetGpuReg(REG_OFFSET_WININ) & 0x3E;

        SetGpuReg(REG_OFFSET_BG0CNT,
                  BGCNT_PRIORITY(0) | BGCNT_CHARBASE(POKETCH_SLIDE_CHAR_BASE)
                | BGCNT_SCREENBASE(POKETCH_SLIDE_MAP_BASE) | BGCNT_16COLOR | BGCNT_TXT256x256);
        SetGpuReg(REG_OFFSET_BG0HOFS, 0);
        SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(POKETCH_TRANSITION_LEFT, POKETCH_TRANSITION_RIGHT));
        SetGpuReg(REG_OFFSET_WIN1H, WIN_RANGE(0, DISPLAY_WIDTH));
        SetPoketchSlidePosition(DISPLAY_HEIGHT);
        SetGpuReg(REG_OFFSET_WININ, 0x0100);  // WIN0 hides layers; WIN1 shows BG0.
        SetGpuReg(REG_OFFSET_WINOUT, outside);
        SetGpuReg(REG_OFFSET_DISPCNT,
                  (GetGpuReg(REG_OFFSET_DISPCNT) & ~DISPCNT_OBJWIN_ON)
                | DISPCNT_BG0_ON | DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
        SetVBlankCallback(VBlankCB_PoketchSlide);
        gMain.state++;
        break;
    default:
        // Use a quadratic ease-out for the slide motion.
        remaining = POKETCH_SLIDE_FRAMES - (gMain.state - 1);
        SetPoketchSlidePosition(DISPLAY_HEIGHT * remaining * remaining
                                / (POKETCH_SLIDE_FRAMES * POKETCH_SLIDE_FRAMES));
        if (remaining == 0)
        {
            gMain.state = 0;
            SetMainCallback2(CB2_InitPoketchFromSlide);
        }
        else
        {
            gMain.state++;
        }
        break;
    }
}

static void CB2_InitPoketch(void)
{
    u8 taskId;

    ResetGraphicsState();
    InitBackgrounds(FALSE);

    ShowBg(0);
    StartPoketchBaseState();

    taskId = CreateTask(Task_Poketch, 0);
    gTasks[taskId].data[0] = REDRAW_INTERVAL_FRAMES;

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

    // Flash caves use WIN0 for the light circle, so they keep the fade path.
    if (GetFlashLevel() == 0)
    {
        gMain.state = 0;
        SetMainCallback2(CB2_PoketchSlide);
        return TRUE;
    }

    // Fade through the overworld helper to preserve the current DNS tint.
    FadeScreen(FADE_TO_BLACK, 0);
    CreateTask(Task_FadeOutToPoketch, 80);
    return TRUE;
}

#undef tRedrawTimer
