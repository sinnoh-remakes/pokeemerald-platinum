#include "global.h"
#include "bg.h"
#include "battle.h"
#include "decompress.h"
#include "battle_interface.h"
#include "constants/contest.h"
#include "graphics.h"
#include "palette.h"
#include "sprite.h"
#include "window.h"

enum
{
    MOVE_SELECTION_GRASS,
    MOVE_SELECTION_ELECTRIC,
    MOVE_SELECTION_DRAGON,
    MOVE_SELECTION_ICE,
    MOVE_SELECTION_FIRE,
    MOVE_SELECTION_FLYING,
    MOVE_SELECTION_DARK,
    MOVE_SELECTION_GROUND,
    MOVE_SELECTION_FIGHTING,
    MOVE_SELECTION_NORMAL,
    MOVE_SELECTION_STEEL,
    MOVE_SELECTION_ROCK,
    MOVE_SELECTION_POISON,
    MOVE_SELECTION_PSYCHIC,
    MOVE_SELECTION_WATER,
    MOVE_SELECTION_GHOST,
    MOVE_SELECTION_BUG,
    MOVE_SELECTION_TYPE_COUNT,
};

enum
{
    MOVE_SELECTION_BUTTON_LEFT_X = 0,
    MOVE_SELECTION_BUTTON_RIGHT_X = 82,
    MOVE_SELECTION_BUTTON_TOP_Y = 112,
    MOVE_SELECTION_BUTTON_BOTTOM_Y = 137,
    MOVE_SELECTION_WINDOW_LEFT_CENTER_X = 32,
    MOVE_SELECTION_WINDOW_MIDDLE_CENTER_X = 96,
    MOVE_SELECTION_WINDOW_RIGHT_CENTER_X = 160,
    MOVE_SELECTION_WINDOW_CENTER_Y = MOVE_SELECTION_BUTTON_TOP_Y + 32,
    MOVE_SELECTION_WINDOW_PIECE_COUNT = 3,
    MOVE_SELECTION_WINDOW_SUBPRIORITY = 30,
};

#define MOVE_SELECTION_LEFT_TAG(type)  (0xE800 + (type))
#define MOVE_SELECTION_RIGHT_TAG(type) (0xE820 + (type))
#define MOVE_SELECTION_PALETTE_TAG(type) (0xE840 + (type))

#define MOVE_SELECTION_CURSOR_LEFT_TAG  0xE860
#define MOVE_SELECTION_CURSOR_RIGHT_TAG 0xE861
#define MOVE_SELECTION_CURSOR_PALETTE_TAG 0xE862
#define MOVE_SELECTION_WINDOW_LEFT_TAG     0xE863
#define MOVE_SELECTION_WINDOW_MIDDLE_TAG   0xE864
#define MOVE_SELECTION_WINDOW_RIGHT_TAG    0xE865
#define MOVE_SELECTION_WINDOW_PALETTE_TAG  0xE866

static const u8 ALIGNED(4) sMoveSelectionButton_grassLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/grass_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_grassRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/grass_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_grassPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/grass_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_electricLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/electric_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_electricRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/electric_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_electricPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/electric_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_dragonLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/dragon_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_dragonRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/dragon_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_dragonPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/dragon_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_iceLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/ice_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_iceRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/ice_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_icePalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/ice_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_fireLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/fire_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_fireRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/fire_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_firePalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/fire_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_flyingLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/flying_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_flyingRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/flying_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_flyingPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/flying_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_darkLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/dark_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_darkRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/dark_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_darkPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/dark_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_groundLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/ground_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_groundRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/ground_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_groundPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/ground_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_fightingLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/fighting_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_fightingRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/fighting_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_fightingPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/fighting_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_normalLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/normal_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_normalRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/normal_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_normalPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/normal_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_steelLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/steel_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_steelRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/steel_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_steelPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/steel_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_rockLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/rock_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_rockRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/rock_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_rockPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/rock_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_poisonLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/poison_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_poisonRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/poison_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_poisonPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/poison_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_psychicLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/psychic_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_psychicRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/psychic_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_psychicPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/psychic_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_waterLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/water_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_waterRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/water_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_waterPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/water_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_ghostLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/ghost_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_ghostRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/ghost_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_ghostPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/ghost_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionButton_bugLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/bug_left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionButton_bugRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/buttons/bug_right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionButton_bugPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/buttons/bug_palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionCursorLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/cursor/left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionCursorRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/cursor/right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionCursorPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/cursor/palette.png", ".gbapal");

static const u8 ALIGNED(4) sMoveSelectionWindowLeftGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/window/left.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionWindowMiddleGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/window/middle.png", ".4bpp");
static const u8 ALIGNED(4) sMoveSelectionWindowRightGfx[] =
    INCGFX_U8("graphics/battle_interface/move_selection/window/right.png", ".4bpp");
static const u16 ALIGNED(4) sMoveSelectionWindowPalette[] =
    INCGFX_U16("graphics/battle_interface/move_selection/move_window.png", ".gbapal");

static const struct OamData sOamData_MoveSelectionButtonLeft =
{
    .shape = SPRITE_SHAPE(64x32),
    .size = SPRITE_SIZE(64x32),
    .priority = 1,
};

static const struct OamData sOamData_MoveSelectionButtonRight =
{
    .shape = SPRITE_SHAPE(16x32),
    .size = SPRITE_SIZE(16x32),
    .priority = 1,
};

static const struct OamData sOamData_MoveSelectionWindow =
{
    .shape = SPRITE_SHAPE(64x64),
    .size = SPRITE_SIZE(64x64),
    .priority = 2,
};

static const union AnimCmd sMoveSelectionButtonAnim[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END,
};

static const union AnimCmd *const sMoveSelectionButtonAnimTable[] =
{
    sMoveSelectionButtonAnim,
};

static const union AnimCmd sMoveSelectionCursorLeftAnim[] =
{
    ANIMCMD_FRAME(0, 8),
    ANIMCMD_FRAME(32, 8),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd *const sMoveSelectionCursorLeftAnimTable[] =
{
    sMoveSelectionCursorLeftAnim,
};

static const union AnimCmd sMoveSelectionCursorRightAnim[] =
{
    ANIMCMD_FRAME(0, 8),
    ANIMCMD_FRAME(8, 8),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd *const sMoveSelectionCursorRightAnimTable[] =
{
    sMoveSelectionCursorRightAnim,
};

static const union AnimCmd sMoveSelectionWindowAnim[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END,
};

static const union AnimCmd *const sMoveSelectionWindowAnimTable[] =
{
    sMoveSelectionWindowAnim,
};

struct MoveSelectionButtonGfx
{
    struct SpriteSheet leftSheet;
    struct SpriteSheet rightSheet;
    struct SpritePalette palette;
    struct SpriteTemplate leftTemplate;
    struct SpriteTemplate rightTemplate;
};

#define MOVE_SELECTION_TYPE_GFX_ENTRY(index, name) \
{ \
    .leftSheet = \
    { \
        .data = sMoveSelectionButton_##name##LeftGfx, \
        .size = sizeof(sMoveSelectionButton_##name##LeftGfx), \
        .tag = MOVE_SELECTION_LEFT_TAG(index), \
    }, \
    .rightSheet = \
    { \
        .data = sMoveSelectionButton_##name##RightGfx, \
        .size = sizeof(sMoveSelectionButton_##name##RightGfx), \
        .tag = MOVE_SELECTION_RIGHT_TAG(index), \
    }, \
    .palette = \
    { \
        .data = sMoveSelectionButton_##name##Palette, \
        .tag = MOVE_SELECTION_PALETTE_TAG(index), \
    }, \
    .leftTemplate = \
    { \
        .tileTag = MOVE_SELECTION_LEFT_TAG(index), \
        .paletteTag = MOVE_SELECTION_PALETTE_TAG(index), \
        .oam = &sOamData_MoveSelectionButtonLeft, \
        .anims = sMoveSelectionButtonAnimTable, \
    }, \
    .rightTemplate = \
    { \
        .tileTag = MOVE_SELECTION_RIGHT_TAG(index), \
        .paletteTag = MOVE_SELECTION_PALETTE_TAG(index), \
        .oam = &sOamData_MoveSelectionButtonRight, \
        .anims = sMoveSelectionButtonAnimTable, \
    }, \
}

static const struct MoveSelectionButtonGfx sMoveSelectionButtonGfx[MOVE_SELECTION_TYPE_COUNT] =
{
    [MOVE_SELECTION_GRASS]    = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_GRASS, grass),
    [MOVE_SELECTION_ELECTRIC] = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_ELECTRIC, electric),
    [MOVE_SELECTION_DRAGON]   = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_DRAGON, dragon),
    [MOVE_SELECTION_ICE]      = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_ICE, ice),
    [MOVE_SELECTION_FIRE]     = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_FIRE, fire),
    [MOVE_SELECTION_FLYING]  = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_FLYING, flying),
    [MOVE_SELECTION_DARK]    = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_DARK, dark),
    [MOVE_SELECTION_GROUND]  = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_GROUND, ground),
    [MOVE_SELECTION_FIGHTING] = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_FIGHTING, fighting),
    [MOVE_SELECTION_NORMAL]  = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_NORMAL, normal),
    [MOVE_SELECTION_STEEL]   = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_STEEL, steel),
    [MOVE_SELECTION_ROCK]    = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_ROCK, rock),
    [MOVE_SELECTION_POISON]  = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_POISON, poison),
    [MOVE_SELECTION_PSYCHIC] = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_PSYCHIC, psychic),
    [MOVE_SELECTION_WATER]   = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_WATER, water),
    [MOVE_SELECTION_GHOST]   = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_GHOST, ghost),
    [MOVE_SELECTION_BUG]     = MOVE_SELECTION_TYPE_GFX_ENTRY(MOVE_SELECTION_BUG, bug),
};

static const struct SpriteSheet sMoveSelectionCursorLeftSheet =
{
    .data = sMoveSelectionCursorLeftGfx,
    .size = sizeof(sMoveSelectionCursorLeftGfx),
    .tag = MOVE_SELECTION_CURSOR_LEFT_TAG,
};

static const struct SpriteSheet sMoveSelectionCursorRightSheet =
{
    .data = sMoveSelectionCursorRightGfx,
    .size = sizeof(sMoveSelectionCursorRightGfx),
    .tag = MOVE_SELECTION_CURSOR_RIGHT_TAG,
};

static const struct SpritePalette sMoveSelectionCursorSpritePalette =
{
    .data = sMoveSelectionCursorPalette,
    .tag = MOVE_SELECTION_CURSOR_PALETTE_TAG,
};

static const struct SpriteTemplate sMoveSelectionCursorLeftTemplate =
{
    .tileTag = MOVE_SELECTION_CURSOR_LEFT_TAG,
    .paletteTag = MOVE_SELECTION_CURSOR_PALETTE_TAG,
    .oam = &sOamData_MoveSelectionButtonLeft,
    .anims = sMoveSelectionCursorLeftAnimTable,
};

static const struct SpriteTemplate sMoveSelectionCursorRightTemplate =
{
    .tileTag = MOVE_SELECTION_CURSOR_RIGHT_TAG,
    .paletteTag = MOVE_SELECTION_CURSOR_PALETTE_TAG,
    .oam = &sOamData_MoveSelectionButtonRight,
    .anims = sMoveSelectionCursorRightAnimTable,
};

static const struct SpriteSheet sMoveSelectionWindowLeftSheet =
{
    .data = sMoveSelectionWindowLeftGfx,
    .size = sizeof(sMoveSelectionWindowLeftGfx),
    .tag = MOVE_SELECTION_WINDOW_LEFT_TAG,
};

static const struct SpriteSheet sMoveSelectionWindowMiddleSheet =
{
    .data = sMoveSelectionWindowMiddleGfx,
    .size = sizeof(sMoveSelectionWindowMiddleGfx),
    .tag = MOVE_SELECTION_WINDOW_MIDDLE_TAG,
};

static const struct SpriteSheet sMoveSelectionWindowRightSheet =
{
    .data = sMoveSelectionWindowRightGfx,
    .size = sizeof(sMoveSelectionWindowRightGfx),
    .tag = MOVE_SELECTION_WINDOW_RIGHT_TAG,
};

static const struct SpritePalette sMoveSelectionWindowSpritePalette =
{
    .data = sMoveSelectionWindowPalette,
    .tag = MOVE_SELECTION_WINDOW_PALETTE_TAG,
};

static const struct SpriteTemplate sMoveSelectionWindowLeftTemplate =
{
    .tileTag = MOVE_SELECTION_WINDOW_LEFT_TAG,
    .paletteTag = MOVE_SELECTION_WINDOW_PALETTE_TAG,
    .oam = &sOamData_MoveSelectionWindow,
    .anims = sMoveSelectionWindowAnimTable,
};

static const struct SpriteTemplate sMoveSelectionWindowMiddleTemplate =
{
    .tileTag = MOVE_SELECTION_WINDOW_MIDDLE_TAG,
    .paletteTag = MOVE_SELECTION_WINDOW_PALETTE_TAG,
    .oam = &sOamData_MoveSelectionWindow,
    .anims = sMoveSelectionWindowAnimTable,
};

static const struct SpriteTemplate sMoveSelectionWindowRightTemplate =
{
    .tileTag = MOVE_SELECTION_WINDOW_RIGHT_TAG,
    .paletteTag = MOVE_SELECTION_WINDOW_PALETTE_TAG,
    .oam = &sOamData_MoveSelectionWindow,
    .anims = sMoveSelectionWindowAnimTable,
};

static u8 sMoveSelectionButtonSpriteIds[MAX_MON_MOVES][2];
static u8 sMoveSelectionWindowSpriteIds[MOVE_SELECTION_WINDOW_PIECE_COUNT];
static u8 sMoveSelectionCursorSpriteIds[2];

static bool8 sMoveSelectionActive;
static bool8 sMoveSelectionLoadedTypes[MOVE_SELECTION_TYPE_COUNT];
static bool8 sMoveSelectionCursorGfxLoaded;
static bool8 sMoveSelectionWindowGfxLoaded;
static u8 sMoveSelectionBg1Priority;
static bool8 sMoveSelectionBg1PriorityChanged;

enum
{
    MOVE_SELECTION_BG0_MAP_WIDTH = 32,
    MOVE_SELECTION_FRAME_MAP_X = 0,
    MOVE_SELECTION_FRAME_MAP_Y = 54,
    MOVE_SELECTION_FRAME_MAP_WIDTH = 20,
    MOVE_SELECTION_FRAME_MAP_HEIGHT = 6,
};

static u16 sMoveSelectionSavedBg0Tiles[MOVE_SELECTION_FRAME_MAP_HEIGHT][MOVE_SELECTION_FRAME_MAP_WIDTH];
static bool8 sMoveSelectionFrameHidden;

static void ResetMoveSelectionSpriteIds(void)
{
    u32 i;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        sMoveSelectionButtonSpriteIds[i][0] = MAX_SPRITES;
        sMoveSelectionButtonSpriteIds[i][1] = MAX_SPRITES;
    }

    for (i = 0; i < MOVE_SELECTION_WINDOW_PIECE_COUNT; i++)
        sMoveSelectionWindowSpriteIds[i] = MAX_SPRITES;
    sMoveSelectionCursorSpriteIds[0] = MAX_SPRITES;
    sMoveSelectionCursorSpriteIds[1] = MAX_SPRITES;
}

static u8 GetMoveSelectionButtonType(enum Type type)
{
    switch (type)
    {
    case TYPE_GRASS:    return MOVE_SELECTION_GRASS;
    case TYPE_ELECTRIC: return MOVE_SELECTION_ELECTRIC;
    case TYPE_DRAGON:   return MOVE_SELECTION_DRAGON;
    case TYPE_ICE:      return MOVE_SELECTION_ICE;
    case TYPE_FIRE:     return MOVE_SELECTION_FIRE;
    case TYPE_FLYING:   return MOVE_SELECTION_FLYING;
    case TYPE_DARK:     return MOVE_SELECTION_DARK;
    case TYPE_GROUND:   return MOVE_SELECTION_GROUND;
    case TYPE_FIGHTING: return MOVE_SELECTION_FIGHTING;
    case TYPE_NORMAL:   return MOVE_SELECTION_NORMAL;
    case TYPE_STEEL:    return MOVE_SELECTION_STEEL;
    case TYPE_ROCK:     return MOVE_SELECTION_ROCK;
    case TYPE_POISON:   return MOVE_SELECTION_POISON;
    case TYPE_PSYCHIC:  return MOVE_SELECTION_PSYCHIC;
    case TYPE_WATER:    return MOVE_SELECTION_WATER;
    case TYPE_GHOST:    return MOVE_SELECTION_GHOST;
    case TYPE_BUG:      return MOVE_SELECTION_BUG;
    default:            return MOVE_SELECTION_NORMAL;
    }
}

static u8 CreateMoveSelectionSprite(const struct SpriteTemplate *template, s16 x, s16 y, u8 subpriority)
{
    u32 spriteId = CreateSpriteUnchecked(template, x, y, subpriority);

    if (spriteId >= MAX_SPRITES)
        return MAX_SPRITES;

    return spriteId;
}

static bool8 LoadMoveSelectionButtonGfx(u8 type)
{
    const struct MoveSelectionButtonGfx *gfx = &sMoveSelectionButtonGfx[type];

    if (sMoveSelectionLoadedTypes[type])
        return TRUE;

    if (LoadSpritePalette(&gfx->palette) == 0xFF)
        return FALSE;

    LoadSpriteSheet(&gfx->leftSheet);
    if (GetSpriteTileStartByTag(gfx->leftSheet.tag) == 0xFFFF)
        goto fail;

    LoadSpriteSheet(&gfx->rightSheet);
    if (GetSpriteTileStartByTag(gfx->rightSheet.tag) == 0xFFFF)
        goto fail;

    sMoveSelectionLoadedTypes[type] = TRUE;
    return TRUE;

fail:
    FreeSpriteTilesByTag(gfx->leftSheet.tag);
    FreeSpriteTilesByTag(gfx->rightSheet.tag);
    FreeSpritePaletteByTag(gfx->palette.tag);
    return FALSE;
}

static bool8 LoadMoveSelectionCursorGfx(void)
{
    if (LoadSpritePalette(&sMoveSelectionCursorSpritePalette) == 0xFF)
        return FALSE;

    LoadSpriteSheet(&sMoveSelectionCursorLeftSheet);
    if (GetSpriteTileStartByTag(MOVE_SELECTION_CURSOR_LEFT_TAG) == 0xFFFF)
        goto fail;

    LoadSpriteSheet(&sMoveSelectionCursorRightSheet);
    if (GetSpriteTileStartByTag(MOVE_SELECTION_CURSOR_RIGHT_TAG) == 0xFFFF)
        goto fail;

    sMoveSelectionCursorGfxLoaded = TRUE;
    return TRUE;

fail:
    FreeSpriteTilesByTag(MOVE_SELECTION_CURSOR_LEFT_TAG);
    FreeSpriteTilesByTag(MOVE_SELECTION_CURSOR_RIGHT_TAG);
    FreeSpritePaletteByTag(MOVE_SELECTION_CURSOR_PALETTE_TAG);
    return FALSE;
}

static bool8 LoadMoveSelectionWindowGfx(void)
{
    if (LoadSpritePalette(&sMoveSelectionWindowSpritePalette) == 0xFF)
        return FALSE;

    LoadSpriteSheet(&sMoveSelectionWindowLeftSheet);
    if (GetSpriteTileStartByTag(MOVE_SELECTION_WINDOW_LEFT_TAG) == 0xFFFF)
        goto fail;

    LoadSpriteSheet(&sMoveSelectionWindowMiddleSheet);
    if (GetSpriteTileStartByTag(MOVE_SELECTION_WINDOW_MIDDLE_TAG) == 0xFFFF)
        goto fail;

    LoadSpriteSheet(&sMoveSelectionWindowRightSheet);
    if (GetSpriteTileStartByTag(MOVE_SELECTION_WINDOW_RIGHT_TAG) == 0xFFFF)
        goto fail;

    sMoveSelectionWindowGfxLoaded = TRUE;
    return TRUE;

fail:
    FreeSpriteTilesByTag(MOVE_SELECTION_WINDOW_LEFT_TAG);
    FreeSpriteTilesByTag(MOVE_SELECTION_WINDOW_MIDDLE_TAG);
    FreeSpriteTilesByTag(MOVE_SELECTION_WINDOW_RIGHT_TAG);
    FreeSpritePaletteByTag(MOVE_SELECTION_WINDOW_PALETTE_TAG);
    return FALSE;
}

bool32 BattleMoveSelection_SetCursor(u8 cursorPosition)
{
    s16 x, y;

    if (!sMoveSelectionActive || !sMoveSelectionCursorGfxLoaded || cursorPosition >= MAX_MON_MOVES)
        return FALSE;

    if (sMoveSelectionCursorSpriteIds[0] == MAX_SPRITES || sMoveSelectionCursorSpriteIds[1] == MAX_SPRITES)
        return FALSE;

    x = (cursorPosition & 1)
        ? MOVE_SELECTION_BUTTON_RIGHT_X
        : MOVE_SELECTION_BUTTON_LEFT_X;
    y = (cursorPosition & 2)
        ? MOVE_SELECTION_BUTTON_BOTTOM_Y
        : MOVE_SELECTION_BUTTON_TOP_Y;

    gSprites[sMoveSelectionCursorSpriteIds[0]].x = x + 32;
    gSprites[sMoveSelectionCursorSpriteIds[0]].y = y + 14;
    gSprites[sMoveSelectionCursorSpriteIds[1]].x = x + 72;
    gSprites[sMoveSelectionCursorSpriteIds[1]].y = y + 14;
    return TRUE;
}

static void HideMoveSelectionFrameBehindSprites(void)
{
    u16 *tilemap = GetBgTilemapBuffer(0);
    u32 x, y, i;

    if (tilemap == NULL || sMoveSelectionFrameHidden)
        return;

    // Save the BG0 map cells underneath the four move buttons.
    for (y = 0; y < MOVE_SELECTION_FRAME_MAP_HEIGHT; y++)
    {
        for (x = 0; x < MOVE_SELECTION_FRAME_MAP_WIDTH; x++)
        {
            u32 index = ((MOVE_SELECTION_FRAME_MAP_Y + y) * MOVE_SELECTION_BG0_MAP_WIDTH)
                      + MOVE_SELECTION_FRAME_MAP_X + x;
            sMoveSelectionSavedBg0Tiles[y][x] = tilemap[index];
        }
    }

    // Clear the frame/background tiles under the button area.
    // The move-name windows are put back immediately afterwards.
    FillBgTilemapBufferRect(
        0,
        0,
        MOVE_SELECTION_FRAME_MAP_X,
        MOVE_SELECTION_FRAME_MAP_Y,
        MOVE_SELECTION_FRAME_MAP_WIDTH,
        MOVE_SELECTION_FRAME_MAP_HEIGHT,
        0
    );

    for (i = 0; i < MAX_MON_MOVES; i++)
        PutWindowTilemap(B_WIN_MOVE_NAME_1 + i);

    CopyBgTilemapBufferToVram(0);
    sMoveSelectionFrameHidden = TRUE;
}

static void RestoreMoveSelectionFrame(void)
{
    u16 *tilemap = GetBgTilemapBuffer(0);
    u32 x, y;

    if (!sMoveSelectionFrameHidden || tilemap == NULL)
        return;

    for (y = 0; y < MOVE_SELECTION_FRAME_MAP_HEIGHT; y++)
    {
        for (x = 0; x < MOVE_SELECTION_FRAME_MAP_WIDTH; x++)
        {
            u32 index = ((MOVE_SELECTION_FRAME_MAP_Y + y) * MOVE_SELECTION_BG0_MAP_WIDTH)
                      + MOVE_SELECTION_FRAME_MAP_X + x;
            tilemap[index] = sMoveSelectionSavedBg0Tiles[y][x];
        }
    }

    CopyBgTilemapBufferToVram(0);
    sMoveSelectionFrameHidden = FALSE;
}

void BattleMoveSelection_Hide(void)
{
    u32 i;

    if (gCategoryIconSpriteId != 0xFF)
    {
        if (gCategoryIconSpriteId < MAX_SPRITES && gSprites[gCategoryIconSpriteId].inUse)
            DestroySprite(&gSprites[gCategoryIconSpriteId]);
        gCategoryIconSpriteId = 0xFF;
    }

    if (!sMoveSelectionActive)
        return;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        if (sMoveSelectionButtonSpriteIds[i][0] != MAX_SPRITES
         && gSprites[sMoveSelectionButtonSpriteIds[i][0]].inUse)
            DestroySprite(&gSprites[sMoveSelectionButtonSpriteIds[i][0]]);

        if (sMoveSelectionButtonSpriteIds[i][1] != MAX_SPRITES
         && gSprites[sMoveSelectionButtonSpriteIds[i][1]].inUse)
            DestroySprite(&gSprites[sMoveSelectionButtonSpriteIds[i][1]]);

    }

    for (i = 0; i < MOVE_SELECTION_WINDOW_PIECE_COUNT; i++)
    {
        if (sMoveSelectionWindowSpriteIds[i] != MAX_SPRITES
         && gSprites[sMoveSelectionWindowSpriteIds[i]].inUse)
            DestroySprite(&gSprites[sMoveSelectionWindowSpriteIds[i]]);
    }

    for (i = 0; i < 2; i++)
    {
        if (sMoveSelectionCursorSpriteIds[i] != MAX_SPRITES
         && gSprites[sMoveSelectionCursorSpriteIds[i]].inUse)
            DestroySprite(&gSprites[sMoveSelectionCursorSpriteIds[i]]);
    }

    for (i = 0; i < MOVE_SELECTION_TYPE_COUNT; i++)
    {
        if (sMoveSelectionLoadedTypes[i])
        {
            FreeSpriteTilesByTag(sMoveSelectionButtonGfx[i].leftSheet.tag);
            FreeSpriteTilesByTag(sMoveSelectionButtonGfx[i].rightSheet.tag);
            FreeSpritePaletteByTag(sMoveSelectionButtonGfx[i].palette.tag);
        }
    }

    if (sMoveSelectionCursorGfxLoaded)
    {
        FreeSpriteTilesByTag(MOVE_SELECTION_CURSOR_LEFT_TAG);
        FreeSpriteTilesByTag(MOVE_SELECTION_CURSOR_RIGHT_TAG);
        FreeSpritePaletteByTag(MOVE_SELECTION_CURSOR_PALETTE_TAG);
    }

    if (sMoveSelectionWindowGfxLoaded)
    {
        FreeSpriteTilesByTag(MOVE_SELECTION_WINDOW_LEFT_TAG);
        FreeSpriteTilesByTag(MOVE_SELECTION_WINDOW_MIDDLE_TAG);
        FreeSpriteTilesByTag(MOVE_SELECTION_WINDOW_RIGHT_TAG);
        FreeSpritePaletteByTag(MOVE_SELECTION_WINDOW_PALETTE_TAG);
    }

    memset(sMoveSelectionLoadedTypes, 0, sizeof(sMoveSelectionLoadedTypes));
    sMoveSelectionCursorGfxLoaded = FALSE;
    sMoveSelectionWindowGfxLoaded = FALSE;
    RestoreMoveSelectionFrame();

    if (sMoveSelectionBg1PriorityChanged)
    {
        SetBgAttribute(1, BG_ATTR_PRIORITY, sMoveSelectionBg1Priority);
        sMoveSelectionBg1PriorityChanged = FALSE;
    }
    sMoveSelectionActive = FALSE;
    ResetMoveSelectionSpriteIds();
}





void BattleMoveSelection_SetVisible(bool8 visible)
{
    u32 i;
    u32 j;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        for (j = 0; j < 2; j++)
        {
            u8 spriteId = sMoveSelectionButtonSpriteIds[i][j];

            if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse)
                gSprites[spriteId].invisible = !visible;
        }
    }

    for (i = 0; i < MOVE_SELECTION_WINDOW_PIECE_COUNT; i++)
    {
        u8 spriteId = sMoveSelectionWindowSpriteIds[i];

        if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse)
            gSprites[spriteId].invisible = !visible;
    }

    for (i = 0; i < 2; i++)
    {
        u8 spriteId = sMoveSelectionCursorSpriteIds[i];

        if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse)
            gSprites[spriteId].invisible = !visible;
    }
}

void BattleMoveSelection_SetMosaic(bool8 mosaic)
{
    u32 i;
    u32 j;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        for (j = 0; j < 2; j++)
        {
            u8 spriteId = sMoveSelectionButtonSpriteIds[i][j];

            if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse)
                gSprites[spriteId].oam.mosaic = mosaic;
        }
    }

    for (i = 0; i < MOVE_SELECTION_WINDOW_PIECE_COUNT; i++)
    {
        u8 spriteId = sMoveSelectionWindowSpriteIds[i];

        if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse)
            gSprites[spriteId].oam.mosaic = mosaic;
    }

    for (i = 0; i < 2; i++)
    {
        u8 spriteId = sMoveSelectionCursorSpriteIds[i];

        if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse)
            gSprites[spriteId].oam.mosaic = mosaic;
    }

    if (gCategoryIconSpriteId < MAX_SPRITES && gSprites[gCategoryIconSpriteId].inUse)
        gSprites[gCategoryIconSpriteId].oam.mosaic = mosaic;
}





bool8 BattleMoveSelection_Show(const enum Type types[MAX_MON_MOVES], u8 cursorPosition)
{
    bool8 neededTypes[MOVE_SELECTION_TYPE_COUNT] = {FALSE};
    u8 slotTypes[MAX_MON_MOVES];
    bool8 hasMoves = FALSE;
    u32 i;

    BattleMoveSelection_Hide();
    ResetMoveSelectionSpriteIds();
    memset(sMoveSelectionLoadedTypes, 0, sizeof(sMoveSelectionLoadedTypes));
    sMoveSelectionCursorGfxLoaded = FALSE;
    sMoveSelectionWindowGfxLoaded = FALSE;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        if (types[i] == TYPE_NONE)
            continue;

        hasMoves = TRUE;
        slotTypes[i] = GetMoveSelectionButtonType(types[i]);
        neededTypes[slotTypes[i]] = TRUE;
    }

    if (!hasMoves)
        return FALSE;

    sMoveSelectionBg1Priority = GetBgAttribute(1, BG_ATTR_PRIORITY);
    SetBgAttribute(1, BG_ATTR_PRIORITY, 2);
    sMoveSelectionBg1PriorityChanged = TRUE;
    sMoveSelectionActive = TRUE;

    HideMoveSelectionFrameBehindSprites();

    for (i = 0; i < MOVE_SELECTION_TYPE_COUNT; i++)
    {
        if (neededTypes[i] && !LoadMoveSelectionButtonGfx(i))
            goto fail;
    }

    if (!LoadMoveSelectionCursorGfx() || !LoadMoveSelectionWindowGfx())
        goto fail;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        const struct MoveSelectionButtonGfx *gfx;
        s16 x, y;

        if (types[i] == TYPE_NONE)
            continue;

        gfx = &sMoveSelectionButtonGfx[slotTypes[i]];
        if (!sMoveSelectionLoadedTypes[slotTypes[i]])
            continue;

        x = (i & 1)
            ? MOVE_SELECTION_BUTTON_RIGHT_X
            : MOVE_SELECTION_BUTTON_LEFT_X;
        y = (i & 2)
            ? MOVE_SELECTION_BUTTON_BOTTOM_Y
            : MOVE_SELECTION_BUTTON_TOP_Y;

        sMoveSelectionButtonSpriteIds[i][0] =
            CreateMoveSelectionSprite(&gfx->leftTemplate, x + 32, y + 16, 20);
        sMoveSelectionButtonSpriteIds[i][1] =
            CreateMoveSelectionSprite(&gfx->rightTemplate, x + 72, y + 16, 20);

        if (sMoveSelectionButtonSpriteIds[i][0] == MAX_SPRITES
         || sMoveSelectionButtonSpriteIds[i][1] == MAX_SPRITES)
            goto fail;
    }

    if (sMoveSelectionWindowGfxLoaded)
    {
        sMoveSelectionWindowSpriteIds[0] =
            CreateMoveSelectionSprite(
                &sMoveSelectionWindowLeftTemplate,
                MOVE_SELECTION_WINDOW_LEFT_CENTER_X,
                MOVE_SELECTION_WINDOW_CENTER_Y,
                MOVE_SELECTION_WINDOW_SUBPRIORITY
            );

        sMoveSelectionWindowSpriteIds[1] =
            CreateMoveSelectionSprite(
                &sMoveSelectionWindowMiddleTemplate,
                MOVE_SELECTION_WINDOW_MIDDLE_CENTER_X,
                MOVE_SELECTION_WINDOW_CENTER_Y,
                MOVE_SELECTION_WINDOW_SUBPRIORITY
            );

        sMoveSelectionWindowSpriteIds[2] =
            CreateMoveSelectionSprite(
                &sMoveSelectionWindowRightTemplate,
                MOVE_SELECTION_WINDOW_RIGHT_CENTER_X,
                MOVE_SELECTION_WINDOW_CENTER_Y,
                MOVE_SELECTION_WINDOW_SUBPRIORITY
            );

        if (sMoveSelectionWindowSpriteIds[0] == MAX_SPRITES
         || sMoveSelectionWindowSpriteIds[1] == MAX_SPRITES
         || sMoveSelectionWindowSpriteIds[2] == MAX_SPRITES)
            goto fail;
    }

    if (sMoveSelectionCursorGfxLoaded)
    {
        sMoveSelectionCursorSpriteIds[0] =
            CreateMoveSelectionSprite(&sMoveSelectionCursorLeftTemplate, 36, 132, 5);
        sMoveSelectionCursorSpriteIds[1] =
            CreateMoveSelectionSprite(&sMoveSelectionCursorRightTemplate, 154, 132, 5);

        if (sMoveSelectionCursorSpriteIds[0] == MAX_SPRITES
         || sMoveSelectionCursorSpriteIds[1] == MAX_SPRITES)
            goto fail;

        if (sMoveSelectionCursorSpriteIds[0] != MAX_SPRITES)
            StartSpriteAnim(&gSprites[sMoveSelectionCursorSpriteIds[0]], 0);
        if (sMoveSelectionCursorSpriteIds[1] != MAX_SPRITES)
            StartSpriteAnim(&gSprites[sMoveSelectionCursorSpriteIds[1]], 0);

        if (!BattleMoveSelection_SetCursor(cursorPosition))
            goto fail;
    }

    BattleMoveSelection_SetVisible(FALSE);
    return TRUE;

fail:
    BattleMoveSelection_Hide();
    return FALSE;
}
