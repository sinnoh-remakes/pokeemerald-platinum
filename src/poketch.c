#include "global.h"
#include "pokemon_icon.h"
#include "item.h"
#include "bg.h"
#include "event_data.h"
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
#define POKETCH_TEAM_PREVIEW_TILE_TOP 3
#define POKETCH_TEAM_PREVIEW_TILE_WIDTH 20
#define POKETCH_TEAM_PREVIEW_TILE_HEIGHT 15
#define POKETCH_TEAM_PREVIEW_TILE_COUNT (POKETCH_TEAM_PREVIEW_TILE_WIDTH * POKETCH_TEAM_PREVIEW_TILE_HEIGHT)
#define POKETCH_TEAM_PREVIEW_HP_BAR_WIDTH 60
#define POKETCH_TEAM_PREVIEW_HP_BAR_HEIGHT 7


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
#define POKETCH_TRANSITION_TOP      16
#define POKETCH_TRANSITION_BOTTOM   148

#define POKETCH_TRANSITION_CLOSING  1
#define POKETCH_TRANSITION_OPENING  2

#define tRedrawTimer data[0]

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

    // Sanitize padding values from older saves or invalid save data.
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

static const u8 sPoketchBgTiles[] =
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

#define POKETCH_APP(id) \
    [POKETCH_APP_##id] = FLAG_POKETCH_APP_##id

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

    // Start with the normal Poketch palette and current theme.
    LoadPalette(
        sPoketchBgPalette,
        BG_PLTT_ID(POKETCH_SIDE_BUTTON_PALETTE),
        sizeof(sPoketchBgPalette));

    LoadPalette(
        sPoketchThemePalettes[sCurrentTheme],
        BG_PLTT_ID(POKETCH_SIDE_BUTTON_PALETTE) + 1,
        sizeof(sPoketchThemePalettes[0]));

    LoadPalette(
        &genderAccentColor,
        BG_PLTT_ID(POKETCH_SIDE_BUTTON_PALETTE) + 10,
        sizeof(genderAccentColor));

    // Only index 9 changes: use the existing pink from palette index 15.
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

// Button rectangles are in 8x8 tile coordinates.

// Calculator button rectangles use screen pixel coordinates.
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

        // Generate fractional digits until the 10-character display is full.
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

    // Keep 2-pixel gaps and right-align the value.
    // Ten 10-pixel glyphs plus nine gaps now fit without shrinking.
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

    // Render the operator at its shifted position.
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

    // Number display: 15 tiles per row, with its right edge unchanged.
    for (i = 0; i < POKETCH_CALC_DISPLAY_TILE_COUNT; i++)
    {
        tilemap[row + POKETCH_CALC_DISPLAY_TILE_LEFT + i] =
            POKETCH_CALC_DISPLAY_TILE_BASE + i;

        tilemap[row + 32 + POKETCH_CALC_DISPLAY_TILE_LEFT + i] =
            POKETCH_CALC_DISPLAY_TILE_BASE
            + POKETCH_CALC_DISPLAY_TILE_COUNT + i;
    }

    // Operator occupies columns 5-6.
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

static u8 GetPoketchTeamPreviewColorIndex(u16 color)
{
    u32 red = color & 31;
    u32 green = (color >> 5) & 31;
    u32 blue = (color >> 10) & 31;
    u32 gray = (red * 77 + green * 150 + blue * 29) >> 8;

    // Fixed brightness levels, independent of the selected theme.
    if (gray >= 24)
        return 1;
    if (gray >= 16)
        return 2;
    if (gray >= 8)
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

    // Old or invalid padding contents must never appear on the display.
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

    // Copy the original 11-by-5 tile area before drawing the digits.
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

    // Each glyph is 16-by-30 pixels; five glyphs fill the LCD width.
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

    // Point the LCD's tilemap cells at the generated display tiles.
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

    // Copy the 9-by-8 tile area surrounding the reset button.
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

            // Darken only the button's actual pixel rectangle.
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

                    // Darken only the button's main fill.
                    // Preserve all existing shadow and outline shades.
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

        fillPixels = (hp * 62) / maxHp;

        if (hp * 5 <= maxHp)
            fillColor = 4;
        else if (hp * 2 <= maxHp)
            fillColor = 3;

    }

    for (py = 0; py < POKETCH_TEAM_PREVIEW_HP_BAR_HEIGHT; py++)
    {
        for (px = 0; px < POKETCH_TEAM_PREVIEW_HP_BAR_WIDTH; px++)
        {
            if (px == 0 || px == POKETCH_TEAM_PREVIEW_HP_BAR_WIDTH - 1
             || py == 0 || py == POKETCH_TEAM_PREVIEW_HP_BAR_HEIGHT - 1)
                color = 4;
            else if (px - 1 < fillPixels)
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
    u8 tileIndex;

    if (item == ITEM_NONE)
        return;

    // Draw the custom 12x15 item marker from its padded 16x16 tiles.
    for (y = 0; y < 15; y++)
    {
        for (x = 0; x < 12; x++)
        {
            tileIndex = (y / 8) * 2 + (x / 8);
            pixel = GetPoketchTilePixel(
                &sPoketchTeamPreviewItemTiles[tileIndex * 32],
                x % 8,
                y % 8);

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

static void DrawPoketchTeamPreviewEntry(struct Pokemon *mon, u8 slot)
{
    enum Species species;
    enum Item heldItem;
    const u8 *iconTiles;
    const u16 *iconPalette;
    u32 personality;
    u16 hp, maxHp;
    u16 groupX, iconX, iconY;
    u8 x, y, pixel;
    u16 tileIndex;
    bool32 isEgg;

    if (!GetMonData(mon, MON_DATA_SANITY_HAS_SPECIES))
        return;

    species = GetMonData(mon, MON_DATA_SPECIES_OR_EGG);
    personality = GetMonData(mon, MON_DATA_PERSONALITY);
    isEgg = GetMonData(mon, MON_DATA_IS_EGG);
    hp = GetMonData(mon, MON_DATA_HP);
    maxHp = GetMonData(mon, MON_DATA_MAX_HP);

    iconTiles = GetMonIconPtrIsEgg(species, personality, isEgg);
    iconPalette = GetMonIconPalettePtr(species, personality, isEgg);

    groupX = 32 + (slot % 2) * 96;
    iconX = groupX + 11;
    iconY = 16 + (slot / 2) * 39;

    // Pokémon icons are 32x32 pixels, stored as 4x4 tiles.
    for (y = 0; y < 32; y++)
    {
        for (x = 0; x < 32; x++)
        {
            tileIndex = (y / 8) * 4 + (x / 8);
            pixel = GetPoketchTilePixel(
                &iconTiles[tileIndex * 32],
                x % 8,
                y % 8);

            if (pixel != 0)
            {
                // Fainted Pokémon become a one-color silhouette.
                u8 color = (hp == 0)
                    ? 4
                    : GetPoketchTeamPreviewColorIndex(iconPalette[pixel]);

                SetPoketchTeamPreviewPixel(iconX + x, iconY + y, color);
            }
        }
    }

    heldItem = GetMonData(mon, MON_DATA_HELD_ITEM);
    if (heldItem != ITEM_NONE)
        DrawPoketchTeamPreviewItem(heldItem, groupX + 52, iconY + 23);

    DrawPoketchTeamPreviewHPBar(groupX, iconY + 32, hp, maxHp);
}
static u8 GetPoketchPreviewPaletteBrightness(u16 color)
{
    u32 red = color & 31;
    u32 green = (color >> 5) & 31;
    u32 blue = (color >> 10) & 31;

    return (red * 77 + green * 150 + blue * 29) >> 8;
}

static void LoadPoketchTeamPreviewPalette(void)
{
    u16 palette[16];
    u16 shades[4];
    u16 temp;
    u8 i, j;

    memcpy(palette, sPoketchBgPalette, sizeof(palette));
    memcpy(shades, sPoketchThemePalettes[sCurrentTheme], sizeof(shades));

    // Sort by brightness, descending: lightest first, darkest last.
    for (i = 0; i < ARRAY_COUNT(shades); i++)
    {
        for (j = i + 1; j < ARRAY_COUNT(shades); j++)
        {
            if (GetPoketchPreviewPaletteBrightness(shades[j])
             > GetPoketchPreviewPaletteBrightness(shades[i]))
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
    u8 tileX, tileY, slot;
    u16 index;

    if (tilemap == NULL)
        return;

    LoadPoketchTeamPreviewPalette();

    // Clear the entire LCD content area before drawing the live party.
    // 0x11 fills both pixels of every byte with palette index 1.
    memset(
        sPoketchPokemonListTiles,
        0x11,
        sizeof(sPoketchPokemonListTiles));

    // Draw the current party, including held items and HP.
    // Party slots are contiguous. Stop at the first empty slot so
    // stale data in unused trailing slots cannot create duplicate icons.
    for (slot = 0; slot < CalculatePlayerPartyCount(); slot++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][slot];

        if (!GetMonData(mon, MON_DATA_SANITY_HAS_SPECIES))
            break;

        DrawPoketchTeamPreviewEntry(mon, slot);
    }

    LoadBgTiles(
        0,
        sPoketchPokemonListTiles,
        sizeof(sPoketchPokemonListTiles),
        POKETCH_TEAM_PREVIEW_TILE_BASE);

    // Use palette bank 1 for the preview colors.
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

    // Index 5 is unused in the Calculator button tiles.
    // Only this entry changes between the selected and pressed palettes.
    selected[POKETCH_CALC_HIGHLIGHT_RESTORE_INDEX] =
        AdjustPoketchColor(sPoketchThemePalettes[sCurrentTheme][0], 5);
    pressed[POKETCH_CALC_HIGHLIGHT_RESTORE_INDEX] =
        AdjustPoketchColor(sPoketchThemePalettes[sCurrentTheme][0], -6);

    // All other colors, including the original pink entry 15, are preserved.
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

    // Prepare the complete selection in EWRAM first.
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

                    // Preserve black artwork and tint only the inset fill.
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

    // Upload every tile before any map entry points to it.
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

static void DrawContent(enum PoketchApp app)
{
    if (app == POKETCH_APP_DIGITAL_WATCH)
    {
        if (!sClockArtworkLoaded)
        {
            LoadBgTiles(0, sPoketchBgTiles, sizeof(sPoketchBgTiles), 0);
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
        LoadBgTiles(0, sPoketchCalculatorTiles, sizeof(sPoketchCalculatorTiles), 0);
        LoadBgTiles(
            0,
            sPoketchCalcFontTiles,
            sizeof(sPoketchCalcFontTiles),
            POKETCH_CALC_FONT_TILE_BASE);
        sCalculatorArtworkLoaded = TRUE;
        sClockArtworkLoaded = FALSE;
        sPedometerArtworkLoaded = FALSE;
    }
    else if (app == POKETCH_APP_PEDOMETER)
    {
        if (!sPedometerArtworkLoaded)
        {
            LoadBgTiles(
                0,
                sPoketchPedometerTiles,
                sizeof(sPoketchPedometerTiles),
                0);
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
    else if (app == POKETCH_APP_POKEMON_LIST)
    {
        LoadBgTiles(0, sPoketchBgNoClockTiles, sizeof(sPoketchBgNoClockTiles), 0);
        sClockArtworkLoaded = FALSE;
        sCalculatorArtworkLoaded = FALSE;
        sPedometerArtworkLoaded = FALSE;
    }
    else if (sClockArtworkLoaded || sCalculatorArtworkLoaded || sPedometerArtworkLoaded)
    {
        LoadBgTiles(0, sPoketchBgNoClockTiles, sizeof(sPoketchBgNoClockTiles), 0);
        sClockArtworkLoaded = FALSE;
        sCalculatorArtworkLoaded = FALSE;
        sPedometerArtworkLoaded = FALSE;
    }

    CopyToBgTilemapBuffer(0, sPoketchBgTilemap, sizeof(sPoketchBgTilemap), 0);

    if (app == POKETCH_APP_DIGITAL_WATCH)
    {
        DrawDigitalWatch();
    }
    else if (app == POKETCH_APP_CALCULATOR)
    {
        DrawCalculatorDisplay();
        DrawCalculatorButtonHighlight();
    }
    else if (app == POKETCH_APP_PEDOMETER)
    {
        DrawPedometerDisplay();
        DrawPedometerResetButton();
    }
    else if (app == POKETCH_APP_POKEMON_LIST)
    {
        DrawPoketchPokemonTeamPreview();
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
        (POKETCH_TRANSITION_BOTTOM - POKETCH_TRANSITION_TOP) / 2;
    u16 offset = (halfHeight * frame) / POKETCH_TRANSITION_STEPS;
    u16 topEnd = POKETCH_TRANSITION_TOP + offset;
    u16 bottomStart = POKETCH_TRANSITION_BOTTOM - offset;

    // Both windows stay strictly inside the Poketch screen.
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

    // Inside either window: show BG0 and apply color effects.
    // Outside both windows: show BG0 without color effects.
    SetGpuReg(REG_OFFSET_WININ, 0x2121);
    SetGpuReg(REG_OFFSET_WINOUT, 0x0001);

    // Darken BG0 completely. BLDY=16 produces black.
    SetGpuReg(REG_OFFSET_BLDCNT, 0x00C1);
    SetGpuReg(REG_OFFSET_BLDY, 16);
}

static void RestorePoketchTransitionRegisters(s16 *data)
{
    // Disable the temporary windows first.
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

static void Task_PoketchAppTransition(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (data[1] == POKETCH_TRANSITION_CLOSING)
    {
        if (data[2] < POKETCH_TRANSITION_STEPS)
            data[2]++;

        ApplyPoketchTransitionBars(data[2]);

        if (data[2] >= POKETCH_TRANSITION_STEPS)
        {
            // The entire screen is black now. Only change apps at this point.
            sCurrentApp = (u8)data[3];
            DrawContent(sCurrentApp);

            // Keep the new app concealed behind the fully closed bars.
            ApplyPoketchTransitionBars(POKETCH_TRANSITION_STEPS);
            data[1] = POKETCH_TRANSITION_OPENING;
        }

        return;
    }

    if (data[1] == POKETCH_TRANSITION_OPENING)
    {
        if (data[2] > 0)
            data[2]--;

        ApplyPoketchTransitionBars(data[2]);

        if (data[2] == 0)
        {
            // Release the physical side button after the new app is revealed.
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

    // Preserve the graphics state before enabling the two windows.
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

    ApplyPoketchTransitionBars(0);

    // Enable WIN0 and WIN1 without disturbing the other DISPCNT settings.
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

static void InitBackgrounds(void)
{
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
    ResetAllBgsCoordinates();

    // BG initialization does not allocate the tilemap buffer.
    SetBgTilemapBuffer(0, AllocZeroed(BG_SCREEN_SIZE));

    // Background artwork occupies tiles 0-599.
    LoadBgTiles(0, sPoketchBgTiles, sizeof(sPoketchBgTiles), 0);
    sClockArtworkLoaded = TRUE;
    sCalculatorArtworkLoaded = FALSE;
    sPedometerArtworkLoaded = FALSE;
    sPedometerPressedTimer = 0;

    // Clock glyphs occupy tiles 600-951.
    LoadBgTiles(
        0,
        sPoketchDigitTiles,
        sizeof(sPoketchDigitTiles),
        POKETCH_DIGIT_TILE_BASE);


    ShowBg(0);
}

static void CB2_InitPoketch(void)
{
    u8 taskId;

    ResetGraphicsState();
    InitBackgrounds();

    sCalcSelectedButton = CALC_BTN_SEVEN;
    sCalcPressedTimer = 0;
    PoketchCalcReset();

    LoadPalette(sPoketchBgPalette, BG_PLTT_ID(0), sizeof(sPoketchBgPalette));
    LoadPoketchTheme();
    DrawContent(sCurrentApp);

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
    // Use the overworld fade helper so the current DNS tint is preserved.
    FadeScreen(FADE_TO_BLACK, 0);
    CreateTask(Task_FadeOutToPoketch, 80);
    return TRUE;
}

#undef tRedrawTimer
