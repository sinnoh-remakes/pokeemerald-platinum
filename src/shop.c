#include "global.h"
#include "bg.h"
#include "data.h"
#include "decompress.h"
#include "decoration.h"
#include "decoration_inventory.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "field_screen_effect.h"
#include "field_weather.h"
#include "fieldmap.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "international_string_util.h"
#include "item.h"
#include "item_icon.h"
#include "item_menu.h"
#include "list_menu.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "menu_helpers.h"
#include "money.h"
#include "move.h"
#include "overworld.h"
#include "palette.h"
#include "party_menu.h"
#include "scanline_effect.h"
#include "script.h"
#include "shop.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "strings.h"
#include "text.h"
#include "text_window.h"
#include "tv.h"
#include "shop_criteria.h"
#include "constants/decorations.h"
#include "constants/event_objects.h"
#include "constants/items.h"
#include "constants/metatile_behaviors.h"
#include "constants/rgb.h"
#include "constants/songs.h"

#define TAG_SCROLL_ARROW   2100
#define TAG_ITEM_ICON_BASE 9110 // immune to time blending
#define TAG_MART_WINDOW (0x2723 | BLEND_IMMUNE_FLAG)
#define TAG_MART_BOTTOM_FRAME (0x2724 | BLEND_IMMUNE_FLAG)
#define TAG_MART_UP_ARROW (0x2725 | BLEND_IMMUNE_FLAG)
#define TAG_MART_DOWN_ARROW (0x2726 | BLEND_IMMUNE_FLAG)
#define TAG_MART_CURSOR_LEFT (0x2727 | BLEND_IMMUNE_FLAG)
#define TAG_MART_CURSOR_MIDDLE (0x2728 | BLEND_IMMUNE_FLAG)
#define TAG_MART_CURSOR_RIGHT (0x2729 | BLEND_IMMUNE_FLAG)
#define TAG_MART_CURSOR_PALETTE (0x272A | BLEND_IMMUNE_FLAG)

#define MAX_ITEMS_SHOWN 6
#define MART_ITEM_DESCRIPTION_WIDTH (26 * 8 - 4)
#define MART_ITEM_DESCRIPTION_BUFFER_SIZE 256

static u8 sMartItemDescription[MART_ITEM_DESCRIPTION_BUFFER_SIZE];

enum {
    WIN_BUY_SELL_QUIT,
    WIN_BUY_QUIT,
};

enum {
    WIN_MONEY,
    WIN_ITEM_LIST,
    WIN_ITEM_DESCRIPTION,
    WIN_QUANTITY_IN_BAG,
    WIN_QUANTITY_PRICE,
    WIN_MESSAGE,
};

enum {
    COLORID_NORMAL,      // Item descriptions, quantity in bag, and quantity/price
    COLORID_ITEM_LIST,   // The text in the item list, and the cursor normally
    COLORID_GRAY_CURSOR, // When the cursor has selected an item to purchase
};

enum {
    MART_TYPE_NORMAL,
    MART_TYPE_DECOR,
    MART_TYPE_DECOR2,
};

// shop view window NPC info enum
enum
{
    OBJ_EVENT_ID,
    X_COORD,
    Y_COORD,
    ANIM_NUM,
    LAYER_TYPE
};

struct MartInfo
{
    void (*callback)(void);
    const struct MenuAction *menuActions;
    const u16 *itemList;
    u16 itemCount;
    u8 windowId;
    u8 martType;
};

struct ShopData
{
    u16 tilemapBuffers[4][0x400];
    u32 totalCost;
    u16 itemsShowed;
    u16 selectedRow;
    u16 scrollOffset;
    u16 maxQuantity;
    u8 scrollIndicatorsTaskId;
    u8 iconSlot;
    u8 itemSpriteIds[2];
    s16 viewportObjects[OBJECT_EVENTS_COUNT][5];
};

static EWRAM_DATA struct MartInfo sMartInfo = {0};
static EWRAM_DATA struct ShopData *sShopData = NULL;
static EWRAM_DATA struct ListMenuItem *sListMenuItems = NULL;
static EWRAM_DATA u8 (*sItemNames)[ITEM_NAME_LENGTH + 2] = {0};
static EWRAM_DATA u8 sPurchaseHistoryId = 0;
EWRAM_DATA struct ItemSlot gMartPurchaseHistory[SMARTSHOPPER_NUM_ITEMS] = {0};

static void Task_ShopMenu(u8 taskId);
static void Task_HandleShopMenuQuit(u8 taskId);
static void CB2_InitBuyMenu(void);
static void Task_GoToBuyOrSellMenu(u8 taskId);
static void MapPostLoadHook_ReturnToShopMenu(void);
static void MapPostLoadHook_ReturnToShopMenuNoFade(void);
static void CB2_ExitBuyMenuNoFade(void);
static void Task_ReturnToShopMenu(u8 taskId);
static void ShowShopMenuAfterExitingBuyOrSellMenu(u8 taskId);
static void BuyMenuDrawGraphics(void);
static void BuyMenuAddScrollIndicatorArrows(void);
static void Task_BuyMenu(u8 taskId);
static void BuyMenuBuildListMenuTemplate(void);
static void BuyMenuInitBgs(void);
static void BuyMenuInitWindows(void);
static void BuyMenuDecompressBgTilemap(void);
static void BuyMenuSetListEntry(struct ListMenuItem *, enum Item, u8 *);
static void BuyMenuAddItemIcon(enum Item, u8);
static void BuyMenuAddMartFrameSprites(void);
static void BuyMenuRemoveMartFrameSprites(void);
static void BuyMenuAddQuantityArrows(void);
static void BuyMenuRemoveQuantityArrows(bool8 freeResources);
static void BuyMenuAddMartCursorSprites(void);
static void BuyMenuRemoveMartCursorSprites(void);
static void BuyMenuUpdateMartCursor(struct ListMenu *list);
static void BuyMenuSetMartCursorVisible(bool8 visible);
static void BuyMenuSetMartCursorSelected(bool8 selected);
static void BuyMenuRemoveItemIcon(enum Item, u8);
static void BuyMenuPrint(u8 windowId, const u8 *text, u8 x, u8 y, s8 speed, u8 colorSet);
static void BuyMenuDrawMapGraphics(void);
static void BuyMenuCollectObjectEventData(void);
static void BuyMenuDrawObjectEvents(void);
static void BuyMenuDrawMapBg(void);
static bool8 BuyMenuCheckForOverlapWithMenuBg(int, int);
static void BuyMenuDrawMapMetatile(s16, s16, const u16 *, u8);
static void BuyMenuDrawMapMetatileLayer(u16 *dest, s16 offset1, s16 offset2, const u16 *src);
static bool8 BuyMenuCheckIfObjectEventOverlapsMenuBg(s16 *);
static void ExitBuyMenu(u8 taskId);
static void Task_ExitBuyMenu(u8 taskId);
static void BuyMenuTryMakePurchase(u8 taskId);
static void BuyMenuReturnToItemList(u8 taskId);
static void Task_BuyHowManyDialogueInit(u8 taskId);
static void BuyMenuConfirmPurchase(u8 taskId);
static void BuyMenuPrintItemQuantityAndPrice(u8 taskId);
static void Task_BuyHowManyDialogueHandleInput(u8 taskId);
static void BuyMenuSubtractMoney(u8 taskId);
static void RecordItemPurchase(u8 taskId);
static void Task_ReturnToItemListAfterItemPurchase(u8 taskId);
static void Task_ReturnToItemListAfterDecorationPurchase(u8 taskId);
static void Task_HandleShopMenuBuy(u8 taskId);
static void Task_HandleShopMenuSell(u8 taskId);
static void BuyMenuPrintItemDescriptionAndShowItemIcon(s32 item, bool8 onInit, struct ListMenu *list);
static void BuyMenuPrintPriceInList(u8 windowId, u32 itemId, u8 y);

static const struct YesNoFuncTable sShopPurchaseYesNoFuncs =
{
    BuyMenuTryMakePurchase,
    BuyMenuReturnToItemList
};

static const struct MenuAction sShopMenuActions_BuySellQuit[] =
{
    { gText_ShopBuy, {.void_u8=Task_HandleShopMenuBuy} },
    { gText_ShopSell, {.void_u8=Task_HandleShopMenuSell} },
    { gText_ShopSeeYa, {.void_u8=Task_HandleShopMenuQuit} }
};

static const struct MenuAction sShopMenuActions_BuyQuit[] =
{
    { gText_ShopBuy, {.void_u8=Task_HandleShopMenuBuy} },
    { gText_ShopSeeYa, {.void_u8=Task_HandleShopMenuQuit} }
};

static const struct WindowTemplate sShopMenuWindowTemplates[] =
{
    [WIN_BUY_SELL_QUIT] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 1,
        .width = 9,
        .height = 6,
        .paletteNum = 15,
        .baseBlock = 0x000A,
    },
    // Separate shop menu window for decorations, which can't be sold
    [WIN_BUY_QUIT] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 1,
        .width = 9,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x000A,
    }
};

static const struct ListMenuTemplate sShopBuyMenuListTemplate =
{
    .items = NULL,
    .moveCursorFunc = BuyMenuPrintItemDescriptionAndShowItemIcon,
    .itemPrintFunc = BuyMenuPrintPriceInList,
    .totalItems = 0,
    .maxShowed = 0,
    .windowId = WIN_ITEM_LIST,
    .header_X = 0,
    .item_X = 10,
    .cursor_X = 0,
    .upText_Y = 5,
    .cursorPal = 2,
    .fillValue = 0,
    .cursorShadowPal = 3,
    .lettersSpacing = 0,
    .itemVerticalPadding = -2,
    .scrollMultiple = LIST_NO_MULTIPLE_SCROLL,
    .fontId = FONT_NARROW,
    .cursorKind = CURSOR_INVISIBLE,
    .textNarrowWidth = 84,
};

static const struct BgTemplate sShopBuyMenuBgTemplates[] =
{
    {
        .bg = 0,
        .charBaseIndex = 2,
        .mapBaseIndex = 31,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0
    },
    {
        .bg = 1,
        .charBaseIndex = 0,
        .mapBaseIndex = 30,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 1,
        .baseTile = 0
    },
    {
        .bg = 2,
        .charBaseIndex = 0,
        .mapBaseIndex = 29,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 2,
        .baseTile = 0
    },
    {
        .bg = 3,
        .charBaseIndex = 0,
        .mapBaseIndex = 28,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 3,
        .baseTile = 0
    }
};

static const struct WindowTemplate sShopBuyMenuWindowTemplates[] =
{
    [WIN_MONEY] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 1,
        .width = 10,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x001E,
    },
    [WIN_ITEM_LIST] = {
        .bg = 0,
        .tilemapLeft = 12,
        .tilemapTop = 1,
        .width = 18,
        .height = 12,
        .paletteNum = 15,
        .baseBlock = 0x0046,
    },
    [WIN_ITEM_DESCRIPTION] = {
        .bg = 0,
        .tilemapLeft = 4,
        .tilemapTop = 14,
        .width = 26,
        .height = 6,
        .paletteNum = 15,
        .baseBlock = 0x011E,
    },
    [WIN_QUANTITY_IN_BAG] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 11,
        .width = 12,
        .height = 2,
        .paletteNum = 15,
        .baseBlock = 0x01BA,
    },
    [WIN_QUANTITY_PRICE] = {
        .bg = 0,
        .tilemapLeft = 18,
        .tilemapTop = 9,
        .width = 10,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x01D2,
    },
    [WIN_MESSAGE] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 15,
        .width = 27,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x01FA,
    },
    DUMMY_WIN_TEMPLATE
};

static const struct WindowTemplate sShopBuyMenuYesNoWindowTemplates =
{
    .bg = 0,
    .tilemapLeft = 21,
    .tilemapTop = 9,
    .width = 5,
    .height = 4,
    .paletteNum = 15,
    .baseBlock = 0x0266,
};

#define COLORID_DESCRIPTION 3

static const u8 sShopBuyMenuTextColors[][3] =
{
    [COLORID_NORMAL]      = {1, 2, 3},
    [COLORID_ITEM_LIST]   = {0, 2, 3},
    [COLORID_GRAY_CURSOR] = {0, 3, 2},
    [COLORID_DESCRIPTION] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_WHITE, TEXT_COLOR_DARK_GRAY},
};

static const u8 sText_MoneyLabel[] = _("Money");

#define MART_FRAME_ANIM(name, tileOffset) \
static const union AnimCmd name[] = \
{ \
    ANIMCMD_FRAME(tileOffset, 0), \
    ANIMCMD_END, \
}

MART_FRAME_ANIM(sMartWindowAnim0, 0);
MART_FRAME_ANIM(sMartWindowAnim1, 32);
MART_FRAME_ANIM(sMartWindowAnim2, 64);
MART_FRAME_ANIM(sMartWindowAnim3, 96);
MART_FRAME_ANIM(sMartWindowAnim4, 128);
MART_FRAME_ANIM(sMartWindowAnim5, 160);
MART_FRAME_ANIM(sMartWindowAnim6, 192);
MART_FRAME_ANIM(sMartWindowAnim7, 224);
MART_FRAME_ANIM(sMartWindowAnim8, 256);

MART_FRAME_ANIM(sMartBottomAnim0, 0);
MART_FRAME_ANIM(sMartBottomAnim1, 32);
MART_FRAME_ANIM(sMartBottomAnim2, 64);
MART_FRAME_ANIM(sMartBottomAnim3, 96);
MART_FRAME_ANIM(sMartBottomAnim4, 128);
MART_FRAME_ANIM(sMartBottomAnim5, 160);
MART_FRAME_ANIM(sMartBottomAnim6, 192);
MART_FRAME_ANIM(sMartBottomAnim7, 224);

#undef MART_FRAME_ANIM

static const union AnimCmd *const sMartWindowAnimTable[] =
{
    sMartWindowAnim0,
    sMartWindowAnim1,
    sMartWindowAnim2,
    sMartWindowAnim3,
    sMartWindowAnim4,
    sMartWindowAnim5,
    sMartWindowAnim6,
    sMartWindowAnim7,
    sMartWindowAnim8,
};

static const union AnimCmd *const sMartBottomAnimTable[] =
{
    sMartBottomAnim0,
    sMartBottomAnim1,
    sMartBottomAnim2,
    sMartBottomAnim3,
    sMartBottomAnim4,
    sMartBottomAnim5,
    sMartBottomAnim6,
    sMartBottomAnim7,
};

static const struct OamData sOamData_MartFrame =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(64x32),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(64x32),
    .tileNum = 0,
    .priority = 1,
    .paletteNum = 0,
    .affineParam = 0,
};

static const struct CompressedSpriteSheet sMartWindowSpriteSheet =
{
    .data = gShopMartWindow_Gfx,
    .size = 0x2400,
    .tag = TAG_MART_WINDOW,
};

static const struct SpritePalette sMartWindowSpritePalette =
{
    .data = gShopMartWindow_Pal,
    .tag = TAG_MART_WINDOW,
};

static const struct CompressedSpriteSheet sMartBottomSpriteSheet =
{
    .data = gShopMartBottomFrame_Gfx,
    .size = 0x2000,
    .tag = TAG_MART_BOTTOM_FRAME,
};

static const struct SpritePalette sMartBottomSpritePalette =
{
    .data = gShopMartBottomFrame_Pal,
    .tag = TAG_MART_BOTTOM_FRAME,
};

static const struct SpriteTemplate sMartWindowSpriteTemplate =
{
    .tileTag = TAG_MART_WINDOW,
    .paletteTag = TAG_MART_WINDOW,
    .oam = &sOamData_MartFrame,
    .anims = sMartWindowAnimTable,
};

static const struct SpriteTemplate sMartBottomSpriteTemplate =
{
    .tileTag = TAG_MART_BOTTOM_FRAME,
    .paletteTag = TAG_MART_BOTTOM_FRAME,
    .oam = &sOamData_MartFrame,
    .anims = sMartBottomAnimTable,
};

/* Sprite positions are their centres, not their top-left corners. */
static const s16 sMartWindowFramePositions[][2] =
{
    {128, 16}, {216, 16},
    {128, 48}, {216, 48},
    {128, 80}, {216, 80},
    {128, 96}, {216, 96},
};

static const u8 sMartWindowFrameAnimIds[] =
{
    0, 1,
    2, 3,
    2, 3,
    4, 5,
};

static const s16 sMartWindowExtensionPositions[][2] =
{
    {168, 16}, {184, 16},
    {168, 48}, {184, 48},
    {168, 80}, {184, 80},
    {168, 96}, {184, 96},
};

static const u8 sMartWindowExtensionAnimIds[] =
{
    6, 6,
    7, 7,
    7, 7,
    8, 8,
};

static const s16 sMartBottomFramePositions[][2] =
{
    {32, 128}, {96, 128}, {160, 128}, {224, 128},
    {32, 160}, {96, 160}, {160, 160}, {224, 160},
};

static u8 sMartWindowFrameSpriteIds[ARRAY_COUNT(sMartWindowFramePositions)];
static u8 sMartWindowExtensionSpriteIds[ARRAY_COUNT(sMartWindowExtensionPositions)];
static u8 sMartBottomFrameSpriteIds[ARRAY_COUNT(sMartBottomFramePositions)];

static const struct OamData sOamData_MartQuantityArrow =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(16x16),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(16x16),
    .tileNum = 0,
    .priority = 0,
    .paletteNum = 0,
    .affineParam = 0,
};

static const union AnimCmd sMartQuantityArrowAnim[] =
{
    ANIMCMD_FRAME(0, 0),
    ANIMCMD_END,
};

static const union AnimCmd *const sMartQuantityArrowAnimTable[] =
{
    sMartQuantityArrowAnim,
};

static const struct CompressedSpriteSheet sMartUpArrowSpriteSheet =
{
    .data = gShopMartUpArrow_Gfx,
    .size = 0x80,
    .tag = TAG_MART_UP_ARROW,
};

static const struct SpritePalette sMartUpArrowSpritePalette =
{
    .data = gShopMartUpArrow_Pal,
    .tag = TAG_MART_UP_ARROW,
};

static const struct CompressedSpriteSheet sMartDownArrowSpriteSheet =
{
    .data = gShopMartDownArrow_Gfx,
    .size = 0x80,
    .tag = TAG_MART_DOWN_ARROW,
};

static const struct SpritePalette sMartDownArrowSpritePalette =
{
    .data = gShopMartDownArrow_Pal,
    .tag = TAG_MART_DOWN_ARROW,
};

static const struct SpriteTemplate sMartUpArrowSpriteTemplate =
{
    .tileTag = TAG_MART_UP_ARROW,
    .paletteTag = TAG_MART_UP_ARROW,
    .oam = &sOamData_MartQuantityArrow,
    .anims = sMartQuantityArrowAnimTable,
};

static const struct SpriteTemplate sMartDownArrowSpriteTemplate =
{
    .tileTag = TAG_MART_DOWN_ARROW,
    .paletteTag = TAG_MART_DOWN_ARROW,
    .oam = &sOamData_MartQuantityArrow,
    .anims = sMartQuantityArrowAnimTable,
};

static u8 sMartUpArrowSpriteId;
static u8 sMartDownArrowSpriteId;

static const struct OamData sOamData_MartCursor64x32 =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(64x32),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(64x32),
    .tileNum = 0,
    .priority = 1,
    .paletteNum = 0,
    .affineParam = 0,
};

static const struct OamData sOamData_MartCursor8x32 =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(8x32),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(8x32),
    .tileNum = 0,
    .priority = 1,
    .paletteNum = 0,
    .affineParam = 0,
};

static const union AnimCmd sMartCursorAnim[] =
{
    ANIMCMD_FRAME(0, 0),
    ANIMCMD_END,
};

static const union AnimCmd *const sMartCursorAnimTable[] =
{
    sMartCursorAnim,
};

static const struct CompressedSpriteSheet sMartCursorLeftSpriteSheet =
{
    .data = gShopMartCursorLeft_Gfx,
    .size = 0x400,
    .tag = TAG_MART_CURSOR_LEFT,
};

static const struct CompressedSpriteSheet sMartCursorMiddleSpriteSheet =
{
    .data = gShopMartCursorMiddle_Gfx,
    .size = 0x400,
    .tag = TAG_MART_CURSOR_MIDDLE,
};

static const struct CompressedSpriteSheet sMartCursorRightSpriteSheet =
{
    .data = gShopMartCursorRight_Gfx,
    .size = 0x80,
    .tag = TAG_MART_CURSOR_RIGHT,
};

static const struct SpritePalette sMartCursorSpritePalette =
{
    .data = gShopMartCursor_Pal,
    .tag = TAG_MART_CURSOR_PALETTE,
};

static const struct SpriteTemplate sMartCursorLeftSpriteTemplate =
{
    .tileTag = TAG_MART_CURSOR_LEFT,
    .paletteTag = TAG_MART_CURSOR_PALETTE,
    .oam = &sOamData_MartCursor64x32,
    .anims = sMartCursorAnimTable,
};

static const struct SpriteTemplate sMartCursorMiddleSpriteTemplate =
{
    .tileTag = TAG_MART_CURSOR_MIDDLE,
    .paletteTag = TAG_MART_CURSOR_PALETTE,
    .oam = &sOamData_MartCursor64x32,
    .anims = sMartCursorAnimTable,
};

static const struct SpriteTemplate sMartCursorRightSpriteTemplate =
{
    .tileTag = TAG_MART_CURSOR_RIGHT,
    .paletteTag = TAG_MART_CURSOR_PALETTE,
    .oam = &sOamData_MartCursor8x32,
    .anims = sMartCursorAnimTable,
};

static u8 sMartCursorSpriteIds[3];

static const enum Item sShopItemsListDummy[] = { ITEM_NONE };

static u8 CreateShopMenu(u8 martType)
{
    int numMenuItems;

    LockPlayerFieldControls();
    sMartInfo.martType = martType;

    if (martType == MART_TYPE_NORMAL)
    {
        struct WindowTemplate winTemplate = sShopMenuWindowTemplates[WIN_BUY_SELL_QUIT];
        winTemplate.width = GetMaxWidthInMenuTable(sShopMenuActions_BuySellQuit, ARRAY_COUNT(sShopMenuActions_BuySellQuit)) + 2;
        sMartInfo.windowId = AddWindow(&winTemplate);
        sMartInfo.menuActions = sShopMenuActions_BuySellQuit;
        numMenuItems = ARRAY_COUNT(sShopMenuActions_BuySellQuit);
    }
    else
    {
        struct WindowTemplate winTemplate = sShopMenuWindowTemplates[WIN_BUY_QUIT];
        winTemplate.width = GetMaxWidthInMenuTable(sShopMenuActions_BuyQuit, ARRAY_COUNT(sShopMenuActions_BuyQuit)) + 2;
        sMartInfo.windowId = AddWindow(&winTemplate);
        sMartInfo.menuActions = sShopMenuActions_BuyQuit;
        numMenuItems = ARRAY_COUNT(sShopMenuActions_BuyQuit);
    }

    LoadWindowGfx(sMartInfo.windowId, 14, 1, BG_PLTT_ID(13));
    DrawStdFrameWithCustomTileAndPalette(sMartInfo.windowId, FALSE, 1, 13);
    PrintMenuTable(sMartInfo.windowId, numMenuItems, sMartInfo.menuActions);
    InitMenuInUpperLeftCornerNormal(sMartInfo.windowId, numMenuItems, 0);
    PutWindowTilemap(sMartInfo.windowId);
    CopyWindowToVram(sMartInfo.windowId, COPYWIN_MAP);

    return CreateTask(Task_ShopMenu, 8);
}

static void SetShopMenuCallback(void (*callback)(void))
{
    sMartInfo.callback = callback;
}

static void SetShopItemsForSale(const u16 *items)
{
    u16 i = 0;

    sMartInfo.itemList = items;
    sMartInfo.itemCount = 0;

    assertf(items != NULL, "Shop items list should never be set as NULL")
    {
        sMartInfo.itemList = sShopItemsListDummy;
        return;
    }

    // Read items until ITEM_NONE / DECOR_NONE is reached
    while (sMartInfo.itemList[i])
    {
        sMartInfo.itemCount++;
        i++;
    }
}

static void Task_ShopMenu(u8 taskId)
{
    s8 inputCode = Menu_ProcessInputNoWrap();
    switch (inputCode)
    {
    case MENU_NOTHING_CHOSEN:
        break;
    case MENU_B_PRESSED:
        PlaySE(SE_SELECT);
        Task_HandleShopMenuQuit(taskId);
        break;
    default:
        sMartInfo.menuActions[inputCode].func.void_u8(taskId);
        break;
    }
}

#define tItemCount  data[1]
#define tItemId     data[5]
#define tListTaskId data[7]
#define tCallbackHi data[8]
#define tCallbackLo data[9]

static void Task_HandleShopMenuBuy(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    tCallbackHi = (u32)CB2_InitBuyMenu >> 16;
    tCallbackLo = (u32)CB2_InitBuyMenu;
    gTasks[taskId].func = Task_GoToBuyOrSellMenu;

    FadeScreen(FADE_TO_BLACK, -4);
}

static void Task_HandleShopMenuSell(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    tCallbackHi = (u32)CB2_GoToSellMenu >> 16;
    tCallbackLo = (u32)CB2_GoToSellMenu;
    gTasks[taskId].func = Task_GoToBuyOrSellMenu;
    FadeScreen(FADE_TO_BLACK, 0);
}

void CB2_ExitSellMenu(void)
{
    gFieldCallback = MapPostLoadHook_ReturnToShopMenu;
    SetMainCallback2(CB2_ReturnToField);
}

static void Task_HandleShopMenuQuit(u8 taskId)
{
    ClearStdWindowAndFrameToTransparent(sMartInfo.windowId, 2); // Incorrect use, making it not copy it to vram.
    RemoveWindow(sMartInfo.windowId);
    TryPutSmartShopperOnAir();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);

    if (sMartInfo.callback)
        sMartInfo.callback();
}

static void Task_GoToBuyOrSellMenu(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    if (!gPaletteFade.active)
    {
        DestroyTask(taskId);
        SetMainCallback2((MainCallback)((u16)tCallbackHi << 16 | (u16)tCallbackLo));
    }
}

static void MapPostLoadHook_ReturnToShopMenu(void)
{
    FadeInFromBlack();
    CreateTask(Task_ReturnToShopMenu, 8);
}

static void MapPostLoadHook_ReturnToShopMenuNoFade(void)
{
    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    FadeScreen(FADE_FROM_BLACK, -4);
    CreateTask(Task_ReturnToShopMenu, 8);
}

static void Task_ReturnToShopMenu(u8 taskId)
{
    if (IsWeatherNotFadingIn() == TRUE)
    {
        if (sMartInfo.martType == MART_TYPE_DECOR2)
            DisplayItemMessageOnField(taskId, gText_CanIHelpWithAnythingElse, ShowShopMenuAfterExitingBuyOrSellMenu);
        else
            DisplayItemMessageOnField(taskId, gText_AnythingElseICanHelp, ShowShopMenuAfterExitingBuyOrSellMenu);
    }
}

static void ShowShopMenuAfterExitingBuyOrSellMenu(u8 taskId)
{
    CreateShopMenu(sMartInfo.martType);
    DestroyTask(taskId);
}

static void CB2_BuyMenu(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    DoScheduledBgTilemapCopiesToVram();
    UpdatePaletteFade();
}

static void VBlankCB_BuyMenu(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void CB2_InitBuyMenu(void)
{
    u8 taskId;

    switch (gMain.state)
    {
    case 0:
        SetVBlankHBlankCallbacksToNull();

        ClearStdWindowAndFrameToTransparent(sMartInfo.windowId, FALSE);
        RemoveWindow(sMartInfo.windowId);

        CpuFastFill(0, (void *)OAM, OAM_SIZE);
        ScanlineEffect_Stop();
        ResetTempTileDataBuffers();
        FreeAllSpritePalettes();
        ResetPaletteFade();
        ResetSpriteData();
        ResetTasks();
        ClearScheduledBgCopiesToVram();

        sShopData = AllocZeroed(sizeof(struct ShopData));
        sShopData->scrollIndicatorsTaskId = TASK_NONE;
        sShopData->itemSpriteIds[0] = SPRITE_NONE;
        sShopData->itemSpriteIds[1] = SPRITE_NONE;

        if (sMartInfo.martType == MART_TYPE_NORMAL)
            TryBuildDynamicShopItemList(&sMartInfo.itemList, &sMartInfo.itemCount);

        BuyMenuBuildListMenuTemplate();
        BuyMenuInitBgs();

        FillBgTilemapBufferRect_Palette0(0, 0, 0, 0, 0x20, 0x20);
        FillBgTilemapBufferRect_Palette0(1, 0, 0, 0, 0x20, 0x20);
        FillBgTilemapBufferRect_Palette0(2, 0, 0, 0, 0x20, 0x20);
        FillBgTilemapBufferRect_Palette0(3, 0, 0, 0, 0x20, 0x20);

        BuyMenuInitWindows();
        BuyMenuDecompressBgTilemap();
        gMain.state++;
        break;

    case 1:
        if (!FreeTempTileDataBuffersIfPossible())
            gMain.state++;
        break;

    default:
        BuyMenuDrawGraphics();
        BuyMenuAddScrollIndicatorArrows();

        taskId = CreateTask(Task_BuyMenu, 8);
        gTasks[taskId].tListTaskId = ListMenuInit(&gMultiuseListMenuTemplate, 0, 0);

        CopyWindowToVram(WIN_ITEM_LIST, COPYWIN_GFX);

        AnimateSprites();
        BuildOamBuffer();

        SetVBlankCallback(VBlankCB_BuyMenu);

        BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
        FadeScreen(FADE_FROM_BLACK, -4);

        SetMainCallback2(CB2_BuyMenu);
        break;
    }
}

static void BuyMenuFreeMemory(void)
{
    if (sMartInfo.martType == MART_TYPE_NORMAL)
        TryFreeDynamicShopItemList(&sMartInfo.itemList);

    Free(sShopData);
    Free(sListMenuItems);
    Free(sItemNames);
    FreeAllWindowBuffers();
}

static void BuyMenuBuildListMenuTemplate(void)
{
    u16 i;

    sListMenuItems = Alloc((sMartInfo.itemCount + 1) * sizeof(*sListMenuItems));
    sItemNames = Alloc((sMartInfo.itemCount + 1) * sizeof(*sItemNames));
    for (i = 0; i < sMartInfo.itemCount; i++)
        BuyMenuSetListEntry(&sListMenuItems[i], sMartInfo.itemList[i], sItemNames[i]);

    StringCopy(sItemNames[i], gText_Cancel2);
    sListMenuItems[i].name = sItemNames[i];
    sListMenuItems[i].id = LIST_CANCEL;

    gMultiuseListMenuTemplate = sShopBuyMenuListTemplate;
    gMultiuseListMenuTemplate.items = sListMenuItems;
    gMultiuseListMenuTemplate.totalItems = sMartInfo.itemCount + 1;
    if (gMultiuseListMenuTemplate.totalItems > MAX_ITEMS_SHOWN)
        gMultiuseListMenuTemplate.maxShowed = MAX_ITEMS_SHOWN;
    else
        gMultiuseListMenuTemplate.maxShowed = gMultiuseListMenuTemplate.totalItems;

    sShopData->itemsShowed = gMultiuseListMenuTemplate.maxShowed;
}

static void BuyMenuSetListEntry(struct ListMenuItem *menuItem, enum Item item, u8 *name)
{
    if (sMartInfo.martType == MART_TYPE_NORMAL)
        CopyItemName(item, name);
    else
        StringCopy(name, gDecorations[item].name);

    menuItem->name = name;
    menuItem->id = item;
}

static void BuyMenuFormatItemDescription(const u8 *src)
{
    u16 destLength = 0;
    u16 lineStart = 0;

    while (*src != EOS)
    {
        const u8 *wordStart;
        u16 wordLength;
        u16 previousLength;
        u16 separatorLength;
        u16 i;

        // Treat existing spaces and manual line breaks as word separators.
        while (*src == CHAR_SPACE || *src == CHAR_NEWLINE)
            src++;

        if (*src == EOS)
            break;

        wordStart = src;
        while (*src != EOS && *src != CHAR_SPACE && *src != CHAR_NEWLINE)
            src++;

        wordLength = src - wordStart;
        previousLength = destLength;
        separatorLength = (destLength > lineStart) ? 1 : 0;

        // Leave room for the word and the terminating EOS byte.
        if (destLength + separatorLength + wordLength >= sizeof(sMartItemDescription))
            break;

        if (separatorLength)
            sMartItemDescription[destLength++] = CHAR_SPACE;

        for (i = 0; i < wordLength; i++)
            sMartItemDescription[destLength++] = wordStart[i];

        sMartItemDescription[destLength] = EOS;

        // If the word does not fit, move it to the next line.
        if (separatorLength
         && GetStringWidth(FONT_NORMAL, &sMartItemDescription[lineStart], 0) > MART_ITEM_DESCRIPTION_WIDTH)
        {
            destLength = previousLength;
            sMartItemDescription[destLength++] = CHAR_NEWLINE;
            lineStart = destLength;

            for (i = 0; i < wordLength; i++)
                sMartItemDescription[destLength++] = wordStart[i];

            sMartItemDescription[destLength] = EOS;
        }
    }

    sMartItemDescription[destLength] = EOS;
}

static void BuyMenuPrintItemDescriptionAndShowItemIcon(s32 item, bool8 onInit, struct ListMenu *list)
{
    const u8 *description;
    if (onInit != TRUE)
        PlaySE(SE_SELECT);

    if (item != LIST_CANCEL)
        BuyMenuAddItemIcon(item, sShopData->iconSlot);
    else
        BuyMenuAddItemIcon(ITEM_LIST_END, sShopData->iconSlot);

    BuyMenuRemoveItemIcon(item, sShopData->iconSlot ^ 1);
    sShopData->iconSlot ^= 1;
    BuyMenuUpdateMartCursor(list);
    if (item != LIST_CANCEL)
    {
        if (sMartInfo.martType == MART_TYPE_NORMAL)
            description = GetItemDescription(item);
        else
            description = gDecorations[item].description;
    }
    else
    {
        description = gText_QuitShopping;
    }

    BuyMenuFormatItemDescription(description);
    FillWindowPixelBuffer(WIN_ITEM_DESCRIPTION, PIXEL_FILL(0));
    BuyMenuPrint(WIN_ITEM_DESCRIPTION, sMartItemDescription, 4, 8, 0, COLORID_DESCRIPTION);
    CopyWindowToVram(WIN_ITEM_DESCRIPTION, COPYWIN_GFX);
}

static void BuyMenuPrintPriceInList(u8 windowId, u32 itemId, u8 y)
{
    u8 x;

    if (itemId != LIST_CANCEL)
    {
        if (sMartInfo.martType == MART_TYPE_NORMAL)
        {
            ConvertIntToDecimalStringN(
                gStringVar1,
                GetItemPrice(itemId) >> IsPokeNewsActive(POKENEWS_SLATEPORT),
                STR_CONV_MODE_LEFT_ALIGN,
                6);
        }
        else
        {
            ConvertIntToDecimalStringN(
                gStringVar1,
                gDecorations[itemId].price,
                STR_CONV_MODE_LEFT_ALIGN,
                6);
        }

        if (GetItemImportance(itemId) && (CheckBagHasItem(itemId, 1) || CheckPCHasItem(itemId, 1)))
            StringCopy(gStringVar4, gText_SoldOut);
        else
            StringExpandPlaceholders(gStringVar4, gText_PokedollarVar1);
        x = GetStringRightAlignXOffset(FONT_NARROW, gStringVar4, 134);
        AddTextPrinterParameterized4(windowId, FONT_NARROW, x, y, 0, 0, sShopBuyMenuTextColors[COLORID_ITEM_LIST], TEXT_SKIP_DRAW, gStringVar4);
    }
}

static void BuyMenuAddScrollIndicatorArrows(void)
{
    if (sShopData->scrollIndicatorsTaskId == TASK_NONE && sMartInfo.itemCount + 1 > MAX_ITEMS_SHOWN)
    {
        sShopData->scrollIndicatorsTaskId = AddScrollIndicatorArrowPairParameterized(
            SCROLL_ARROW_UP,
            172,
            12,
            100,
            sMartInfo.itemCount - (MAX_ITEMS_SHOWN - 1),
            TAG_SCROLL_ARROW,
            TAG_SCROLL_ARROW,
            &sShopData->scrollOffset);
    }
}

static void BuyMenuRemoveScrollIndicatorArrows(void)
{
    if (sShopData->scrollIndicatorsTaskId != TASK_NONE)
    {
        RemoveScrollIndicatorArrowPair(sShopData->scrollIndicatorsTaskId);
        sShopData->scrollIndicatorsTaskId = TASK_NONE;
    }
}

static void BuyMenuAddItemIcon(enum Item item, u8 iconSlot)
{
    u8 spriteId;
    u8 *spriteIdPtr = &sShopData->itemSpriteIds[iconSlot];
    if (*spriteIdPtr != SPRITE_NONE)
        return;

    if (sMartInfo.martType == MART_TYPE_NORMAL || item == ITEM_LIST_END)
    {
        spriteId = AddItemIconSprite(iconSlot + TAG_ITEM_ICON_BASE, iconSlot + TAG_ITEM_ICON_BASE, item);
        if (spriteId != MAX_SPRITES)
        {
            *spriteIdPtr = spriteId;
            gSprites[spriteId].x2 = 20;
            gSprites[spriteId].y2 = 140;
            gSprites[spriteId].oam.priority = 0;
        }
    }
    else
    {
        spriteId = AddDecorationIconObject(item, 16, 136, 1, iconSlot + TAG_ITEM_ICON_BASE, iconSlot + TAG_ITEM_ICON_BASE);
        if (spriteId != MAX_SPRITES)
        {
            *spriteIdPtr = spriteId;
            gSprites[spriteId].oam.priority = 0;
        }
    }
}

static void BuyMenuRemoveItemIcon(enum Item item, u8 iconSlot)
{
    u8 *spriteIdPtr = &sShopData->itemSpriteIds[iconSlot];
    if (*spriteIdPtr == SPRITE_NONE)
        return;

    FreeSpriteTilesByTag(iconSlot + TAG_ITEM_ICON_BASE);
    FreeSpritePaletteByTag(iconSlot + TAG_ITEM_ICON_BASE);
    DestroySprite(&gSprites[*spriteIdPtr]);
    *spriteIdPtr = SPRITE_NONE;
}

static void BuyMenuInitBgs(void)
{
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sShopBuyMenuBgTemplates, ARRAY_COUNT(sShopBuyMenuBgTemplates));
    SetBgTilemapBuffer(1, sShopData->tilemapBuffers[1]);
    SetBgTilemapBuffer(2, sShopData->tilemapBuffers[3]);
    SetBgTilemapBuffer(3, sShopData->tilemapBuffers[2]);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
    SetGpuReg(REG_OFFSET_BG1HOFS, 0);
    SetGpuReg(REG_OFFSET_BG1VOFS, 0);
    SetGpuReg(REG_OFFSET_BG2HOFS, 0);
    SetGpuReg(REG_OFFSET_BG2VOFS, 0);
    SetGpuReg(REG_OFFSET_BG3HOFS, 0);
    SetGpuReg(REG_OFFSET_BG3VOFS, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    ShowBg(0);
    ShowBg(1);
    ShowBg(2);
    ShowBg(3);
}

static void BuyMenuDecompressBgTilemap(void)
{
    DecompressDataWithHeaderWram(gShopMenu_Tilemap, sShopData->tilemapBuffers[0]);
}

static void BuyMenuInitWindows(void)
{
    sMartUpArrowSpriteId = SPRITE_NONE;
    sMartDownArrowSpriteId = SPRITE_NONE;

    InitWindows(sShopBuyMenuWindowTemplates);
    DeactivateAllTextPrinters();
    LoadWindowGfx(WIN_MONEY, 14, 1, BG_PLTT_ID(13));
    LoadMessageBoxGfx(WIN_MONEY, 0xA, BG_PLTT_ID(14));
    PutWindowTilemap(WIN_MONEY);
    PutWindowTilemap(WIN_ITEM_LIST);
    PutWindowTilemap(WIN_ITEM_DESCRIPTION);
}

static void BuyMenuPrint(u8 windowId, const u8 *text, u8 x, u8 y, s8 speed, u8 colorSet)
{
    AddTextPrinterParameterized4(windowId, FONT_NORMAL, x, y, 0, 0, sShopBuyMenuTextColors[colorSet], speed, text);
}

static void BuyMenuDisplayMessage(u8 taskId, const u8 *text, TaskFunc callback)
{
    s16 *data = gTasks[taskId].data;

    // Keep the selected cursor visible, but gray it while the dialogue is shown.
    BuyMenuSetMartCursorSelected(TRUE);
    BuyMenuRemoveItemIcon(tItemId, 0);
    BuyMenuRemoveItemIcon(tItemId, 1);

    DisplayMessageAndContinueTask(taskId, WIN_MESSAGE, 10, 14, FONT_NORMAL, GetPlayerTextSpeedDelay(), text, callback);
    ScheduleBgCopyTilemapToVram(0);
}

static void BuyMenuAddMartFrameSprites(void)
{
    u8 i;
    u8 spriteId;

    for (i = 0; i < ARRAY_COUNT(sMartWindowFrameSpriteIds); i++)
        sMartWindowFrameSpriteIds[i] = SPRITE_NONE;
    for (i = 0; i < ARRAY_COUNT(sMartWindowExtensionSpriteIds); i++)
        sMartWindowExtensionSpriteIds[i] = SPRITE_NONE;
    for (i = 0; i < ARRAY_COUNT(sMartBottomFrameSpriteIds); i++)
        sMartBottomFrameSpriteIds[i] = SPRITE_NONE;

    LoadCompressedSpriteSheet(&sMartWindowSpriteSheet);
    LoadSpritePalette(&sMartWindowSpritePalette);
    LoadCompressedSpriteSheet(&sMartBottomSpriteSheet);
    LoadSpritePalette(&sMartBottomSpritePalette);

    for (i = 0; i < ARRAY_COUNT(sMartWindowFramePositions); i++)
    {
        spriteId = CreateSpriteUnchecked(
            &sMartWindowSpriteTemplate,
            sMartWindowFramePositions[i][0],
            sMartWindowFramePositions[i][1],
            1);
        if (spriteId != MAX_SPRITES)
        {
            sMartWindowFrameSpriteIds[i] = spriteId;
            StartSpriteAnim(&gSprites[spriteId], sMartWindowFrameAnimIds[i]);
        }
    }

    for (i = 0; i < ARRAY_COUNT(sMartWindowExtensionPositions); i++)
    {
        spriteId = CreateSpriteUnchecked(
            &sMartWindowSpriteTemplate,
            sMartWindowExtensionPositions[i][0],
            sMartWindowExtensionPositions[i][1],
            1);
        if (spriteId != MAX_SPRITES)
        {
            sMartWindowExtensionSpriteIds[i] = spriteId;
            StartSpriteAnim(&gSprites[spriteId], sMartWindowExtensionAnimIds[i]);
        }
    }

    for (i = 0; i < ARRAY_COUNT(sMartBottomFramePositions); i++)
    {
        spriteId = CreateSpriteUnchecked(
            &sMartBottomSpriteTemplate,
            sMartBottomFramePositions[i][0],
            sMartBottomFramePositions[i][1],
            1);
        if (spriteId != MAX_SPRITES)
        {
            sMartBottomFrameSpriteIds[i] = spriteId;
            StartSpriteAnim(&gSprites[spriteId], i);
        }
    }
}

static void BuyMenuRemoveMartFrameSprites(void)
{
    u8 i;

    for (i = 0; i < ARRAY_COUNT(sMartWindowFrameSpriteIds); i++)
    {
        if (sMartWindowFrameSpriteIds[i] != SPRITE_NONE)
        {
            DestroySprite(&gSprites[sMartWindowFrameSpriteIds[i]]);
            sMartWindowFrameSpriteIds[i] = SPRITE_NONE;
        }
    }

    for (i = 0; i < ARRAY_COUNT(sMartWindowExtensionSpriteIds); i++)
    {
        if (sMartWindowExtensionSpriteIds[i] != SPRITE_NONE)
        {
            DestroySprite(&gSprites[sMartWindowExtensionSpriteIds[i]]);
            sMartWindowExtensionSpriteIds[i] = SPRITE_NONE;
        }
    }

    for (i = 0; i < ARRAY_COUNT(sMartBottomFrameSpriteIds); i++)
    {
        if (sMartBottomFrameSpriteIds[i] != SPRITE_NONE)
        {
            DestroySprite(&gSprites[sMartBottomFrameSpriteIds[i]]);
            sMartBottomFrameSpriteIds[i] = SPRITE_NONE;
        }
    }

    FreeSpriteTilesByTag(TAG_MART_WINDOW);
    FreeSpritePaletteByTag(TAG_MART_WINDOW);
    FreeSpriteTilesByTag(TAG_MART_BOTTOM_FRAME);
    FreeSpritePaletteByTag(TAG_MART_BOTTOM_FRAME);
}

static void SpriteCB_MartQuantityArrow(struct Sprite *sprite)
{
    static const s8 sArrowOffsets[] = {0, 1, 2, 1};

    if (++sprite->data[2] < (sprite->data[3] == 2 ? 6 : 5))
        return;

    sprite->data[2] = 0;

    if (++sprite->data[3] >= 3)
        sprite->data[3] = 0;

    sprite->data[1]++;

    if (sprite->data[1] >= ARRAY_COUNT(sArrowOffsets))
        sprite->data[1] = 0;

    sprite->y2 = sprite->data[0] * sArrowOffsets[sprite->data[1]];
}

static void BuyMenuAddQuantityArrows(void)
{
    if (sMartUpArrowSpriteId != SPRITE_NONE
     || sMartDownArrowSpriteId != SPRITE_NONE)
        BuyMenuRemoveQuantityArrows(TRUE);

    LoadCompressedSpriteSheet(&sMartUpArrowSpriteSheet);
    LoadSpritePalette(&sMartUpArrowSpritePalette);
    LoadCompressedSpriteSheet(&sMartDownArrowSpriteSheet);
    LoadSpritePalette(&sMartDownArrowSpritePalette);

    // The quantity panel begins at (144, 16). The arrows are centred
    // over and under the quantity text in its left-hand column.
    sMartUpArrowSpriteId = CreateSprite(&sMartUpArrowSpriteTemplate, 160, 76, 0);
    sMartDownArrowSpriteId = CreateSprite(&sMartDownArrowSpriteTemplate, 160, 100, 0);

    if (sMartUpArrowSpriteId != SPRITE_NONE)
    {
        StartSpriteAnim(&gSprites[sMartUpArrowSpriteId], 0);
        gSprites[sMartUpArrowSpriteId].oam.priority = 0;
        gSprites[sMartUpArrowSpriteId].callback = SpriteCB_MartQuantityArrow;
        gSprites[sMartUpArrowSpriteId].data[0] = -1;
        gSprites[sMartUpArrowSpriteId].data[3] = 0;
    }

    if (sMartDownArrowSpriteId != SPRITE_NONE)
    {
        StartSpriteAnim(&gSprites[sMartDownArrowSpriteId], 0);
        gSprites[sMartDownArrowSpriteId].oam.priority = 0;
        gSprites[sMartDownArrowSpriteId].callback = SpriteCB_MartQuantityArrow;
        gSprites[sMartDownArrowSpriteId].data[0] = 1;
        gSprites[sMartDownArrowSpriteId].data[3] = 0;
    }

    // Do not leave partially loaded arrow graphics if sprite creation fails.
    if (sMartUpArrowSpriteId == SPRITE_NONE
     || sMartDownArrowSpriteId == SPRITE_NONE)
        BuyMenuRemoveQuantityArrows(TRUE);
}

static void BuyMenuRemoveQuantityArrows(bool8 freeResources)
{
    if (sMartUpArrowSpriteId != SPRITE_NONE)
    {
        DestroySprite(&gSprites[sMartUpArrowSpriteId]);
        sMartUpArrowSpriteId = SPRITE_NONE;
    }

    if (sMartDownArrowSpriteId != SPRITE_NONE)
    {
        DestroySprite(&gSprites[sMartDownArrowSpriteId]);
        sMartDownArrowSpriteId = SPRITE_NONE;
    }

    // Keep the arrow sheets allocated when closing the quantity popup. The
    // previous frame's OAM buffer can still reference them until VBlank, and
    // immediately reusing those tiles can briefly display unrelated graphics.
    if (freeResources)
    {
        FreeSpriteTilesByTag(TAG_MART_UP_ARROW);
        FreeSpritePaletteByTag(TAG_MART_UP_ARROW);
        FreeSpriteTilesByTag(TAG_MART_DOWN_ARROW);
        FreeSpritePaletteByTag(TAG_MART_DOWN_ARROW);
    }
}

static void BuyMenuAddMartCursorSprites(void)
{
    u8 i;

    for (i = 0; i < ARRAY_COUNT(sMartCursorSpriteIds); i++)
        sMartCursorSpriteIds[i] = SPRITE_NONE;

    LoadCompressedSpriteSheet(&sMartCursorLeftSpriteSheet);
    LoadCompressedSpriteSheet(&sMartCursorMiddleSpriteSheet);
    LoadCompressedSpriteSheet(&sMartCursorRightSpriteSheet);
    LoadSpritePalette(&sMartCursorSpritePalette);

    sMartCursorSpriteIds[0] = CreateSprite(&sMartCursorLeftSpriteTemplate, 134, 17, 0);
    sMartCursorSpriteIds[1] = CreateSprite(&sMartCursorMiddleSpriteTemplate, 198, 17, 0);
    sMartCursorSpriteIds[2] = CreateSprite(&sMartCursorRightSpriteTemplate, 234, 17, 0);

    for (i = 0; i < ARRAY_COUNT(sMartCursorSpriteIds); i++)
    {
        if (sMartCursorSpriteIds[i] == MAX_SPRITES)
        {
            BuyMenuRemoveMartCursorSprites();
            return;
        }

        StartSpriteAnim(&gSprites[sMartCursorSpriteIds[i]], 0);
        gSprites[sMartCursorSpriteIds[i]].oam.priority = 1;
    }
}

static void BuyMenuRemoveMartCursorSprites(void)
{
    u8 i;

    for (i = 0; i < ARRAY_COUNT(sMartCursorSpriteIds); i++)
    {
        if (sMartCursorSpriteIds[i] != SPRITE_NONE)
        {
            DestroySprite(&gSprites[sMartCursorSpriteIds[i]]);
            sMartCursorSpriteIds[i] = SPRITE_NONE;
        }
    }

    FreeSpriteTilesByTag(TAG_MART_CURSOR_LEFT);
    FreeSpriteTilesByTag(TAG_MART_CURSOR_MIDDLE);
    FreeSpriteTilesByTag(TAG_MART_CURSOR_RIGHT);
    FreeSpritePaletteByTag(TAG_MART_CURSOR_PALETTE);
}

static void BuyMenuSetMartCursorVisible(bool8 visible)
{
    u8 i;

    for (i = 0; i < ARRAY_COUNT(sMartCursorSpriteIds); i++)
    {
        if (sMartCursorSpriteIds[i] != SPRITE_NONE)
            gSprites[sMartCursorSpriteIds[i]].invisible = !visible;
    }
}

static void BuyMenuSetMartCursorSelected(bool8 selected)
{
    u8 paletteNum = IndexOfSpritePaletteTag(TAG_MART_CURSOR_PALETTE);
    u16 paletteIndex;
    u16 color;

    if (paletteNum == 0xFF)
        return;

    // Palette color 1 is the cursor artwork; leave transparency untouched.
    paletteIndex = 0x100 + paletteNum * 16 + 1;
    color = selected ? RGB(12, 12, 12) : gShopMartCursor_Pal[1];

    gPlttBufferUnfaded[paletteIndex] = color;
    gPlttBufferFaded[paletteIndex] = color;
}

static void BuyMenuUpdateMartCursor(struct ListMenu *list)
{
    u8 i;
    u8 yMultiplier;
    s16 windowLeft;
    s16 cursorY;

    for (i = 0; i < ARRAY_COUNT(sMartCursorSpriteIds); i++)
    {
        if (sMartCursorSpriteIds[i] == SPRITE_NONE)
            return;
    }

    yMultiplier = GetFontAttribute(list->template.fontId, FONTATTR_MAX_LETTER_HEIGHT)
                + list->template.itemVerticalPadding;

    windowLeft = GetWindowAttribute(WIN_ITEM_LIST, WINDOW_TILEMAP_LEFT) * 8;
    cursorY = GetWindowAttribute(WIN_ITEM_LIST, WINDOW_TILEMAP_TOP) * 8
            + list->selectedRow * yMultiplier
            + list->template.upText_Y
            + 8;

    // The 131px artwork is centred inside the 144px item-list window.
    gSprites[sMartCursorSpriteIds[0]].x = windowLeft + 39;
    gSprites[sMartCursorSpriteIds[1]].x = windowLeft + 103;
    gSprites[sMartCursorSpriteIds[2]].x = windowLeft + 139;

    for (i = 0; i < ARRAY_COUNT(sMartCursorSpriteIds); i++)
        gSprites[sMartCursorSpriteIds[i]].y = cursorY;
}

static void BuyMenuDrawGraphics(void)
{
    BuyMenuDrawMapGraphics();

    BuyMenuAddMartFrameSprites();
    BuyMenuAddMartCursorSprites();
    DrawStdFrameWithCustomTileAndPalette(WIN_MONEY, FALSE, 1, 13);
    PrintMoneyAmount(WIN_MONEY, 26, 17, GetMoney(&gSaveBlock1Ptr->money), 0);
    BuyMenuPrint(WIN_MONEY, sText_MoneyLabel, 1, 1, 0, COLORID_NORMAL);
    CopyWindowToVram(WIN_MONEY, COPYWIN_GFX);
    ScheduleBgCopyTilemapToVram(0);
    ScheduleBgCopyTilemapToVram(1);
    ScheduleBgCopyTilemapToVram(2);
    ScheduleBgCopyTilemapToVram(3);
}

static void BuyMenuDrawMapGraphics(void)
{
    BuyMenuCollectObjectEventData();
    BuyMenuDrawObjectEvents();
    BuyMenuDrawMapBg();
}

static void BuyMenuDrawMapBg(void)
{
    s16 i, j;
    s16 x, y;
    const struct MapLayout *mapLayout;
    u16 metatile;
    u16 numMetatilesInPrimary;
    u8 metatileLayerType;

    mapLayout = gMapHeader.mapLayout;
    numMetatilesInPrimary = GetNumMetatilesInPrimary(mapLayout);
    GetXYCoordsOneStepInFrontOfPlayer(&x, &y);
    x -= 4;
    y -= 4;

    for (j = 0; j < 10; j++)
    {
        for (i = 0; i < 15; i++)
        {
            metatile = MapGridGetMetatileIdAt(x + i, y + j);
            if (BuyMenuCheckForOverlapWithMenuBg(i, j) == TRUE)
                metatileLayerType = METATILE_LAYER_TYPE_NORMAL;
            else
                metatileLayerType = METATILE_LAYER_TYPE_COVERED;

            if (metatile < numMetatilesInPrimary)
                BuyMenuDrawMapMetatile(i, j, mapLayout->primaryTileset->metatiles + metatile * NUM_TILES_PER_METATILE, metatileLayerType);
            else
                BuyMenuDrawMapMetatile(i, j, mapLayout->secondaryTileset->metatiles + ((metatile - numMetatilesInPrimary) * NUM_TILES_PER_METATILE), metatileLayerType);
        }
    }
}

static bool8 IsMetatileLayerEmpty(const u16 *src)
{
    u32 i;
    for (i = 0; i < 4; ++i)
    {
        if ((src[i] & 0x3FF) != 0)
            return FALSE;
    }
    return TRUE;
}

static void BuyMenuDrawMapMetatile(s16 x, s16 y, const u16 *src, u8 metatileLayerType)
{
    u16 offset1 = x * 2;
    u16 offset2 = y * 64;

    if (metatileLayerType == METATILE_LAYER_TYPE_NORMAL)
    {
        BuyMenuDrawMapMetatileLayer(sShopData->tilemapBuffers[2], offset1, offset2, src + 0);
        BuyMenuDrawMapMetatileLayer(sShopData->tilemapBuffers[3], offset1, offset2, src + 4);
        BuyMenuDrawMapMetatileLayer(sShopData->tilemapBuffers[1], offset1, offset2, src + 8);
    }
    else
    {
        if (IsMetatileLayerEmpty(src))
        {
            BuyMenuDrawMapMetatileLayer(sShopData->tilemapBuffers[2], offset1, offset2, src + 4);
            BuyMenuDrawMapMetatileLayer(sShopData->tilemapBuffers[3], offset1, offset2, src + 8);
        }
        else if (IsMetatileLayerEmpty(src + 4))
        {
            BuyMenuDrawMapMetatileLayer(sShopData->tilemapBuffers[2], offset1, offset2, src);
            BuyMenuDrawMapMetatileLayer(sShopData->tilemapBuffers[3], offset1, offset2, src + 8);
        }
        else if (IsMetatileLayerEmpty(src + 8))
        {
            BuyMenuDrawMapMetatileLayer(sShopData->tilemapBuffers[2], offset1, offset2, src);
            BuyMenuDrawMapMetatileLayer(sShopData->tilemapBuffers[3], offset1, offset2, src + 4);
        }
    }
}

static void BuyMenuDrawMapMetatileLayer(u16 *dest, s16 offset1, s16 offset2, const u16 *src)
{
    // This function draws a whole 2x2 metatile.
    dest[offset1 + offset2] = src[0]; // top left
    dest[offset1 + offset2 + 1] = src[1]; // top right
    dest[offset1 + offset2 + 32] = src[2]; // bottom left
    dest[offset1 + offset2 + 33] = src[3]; // bottom right
}

static void BuyMenuCollectObjectEventData(void)
{
    s16 facingX;
    s16 facingY;
    u8 y;
    u8 x;
    u8 numObjects = 0;

    GetXYCoordsOneStepInFrontOfPlayer(&facingX, &facingY);

    for (y = 0; y < OBJECT_EVENTS_COUNT; y++)
        sShopData->viewportObjects[y][OBJ_EVENT_ID] = OBJECT_EVENTS_COUNT;

    for (y = 0; y < 5; y++)
    {
        for (x = 0; x < 7; x++)
        {
            u8 objEventId = GetObjectEventIdByXY(facingX - 4 + x, facingY - 2 + y);

            // Skip empty tiles and overworld Pokémon that are not following the player.
            if (objEventId != OBJECT_EVENTS_COUNT
             && !(gObjectEvents[objEventId].active
               && (gObjectEvents[objEventId].graphicsId & OBJ_EVENT_MON)
               && gObjectEvents[objEventId].localId != OBJ_EVENT_ID_FOLLOWER))
            {
                sShopData->viewportObjects[numObjects][OBJ_EVENT_ID] = objEventId;
                sShopData->viewportObjects[numObjects][X_COORD] = x;
                sShopData->viewportObjects[numObjects][Y_COORD] = y;
                sShopData->viewportObjects[numObjects][LAYER_TYPE] = MapGridGetMetatileLayerTypeAt(facingX - 4 + x, facingY - 2 + y);

                switch (gObjectEvents[objEventId].facingDirection)
                {
                case DIR_SOUTH:
                    sShopData->viewportObjects[numObjects][ANIM_NUM] = ANIM_STD_FACE_SOUTH;
                    break;
                case DIR_NORTH:
                    sShopData->viewportObjects[numObjects][ANIM_NUM] = ANIM_STD_FACE_NORTH;
                    break;
                case DIR_WEST:
                    sShopData->viewportObjects[numObjects][ANIM_NUM] = ANIM_STD_FACE_WEST;
                    break;
                case DIR_EAST:
                default:
                    sShopData->viewportObjects[numObjects][ANIM_NUM] = ANIM_STD_FACE_EAST;
                    break;
                }
                numObjects++;
            }
        }
    }
}

static void BuyMenuDrawObjectEvents(void)
{
    u8 i;
    u8 spriteId;
    const struct ObjectEventGraphicsInfo *graphicsInfo;
    u8 weatherTemp = gWeatherPtr->palProcessingState;

    // Keep time blending active while object sprites are created during a fade.
    if (weatherTemp == WEATHER_PAL_STATE_SCREEN_FADING_OUT)
        gWeatherPtr->palProcessingState = WEATHER_PAL_STATE_IDLE;
    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        if (sShopData->viewportObjects[i][OBJ_EVENT_ID] == OBJECT_EVENTS_COUNT)
            continue;

        graphicsInfo = GetObjectEventGraphicsInfo(gObjectEvents[sShopData->viewportObjects[i][OBJ_EVENT_ID]].graphicsId);

        spriteId = CreateObjectGraphicsSprite(
            gObjectEvents[sShopData->viewportObjects[i][OBJ_EVENT_ID]].graphicsId,
            SpriteCallbackDummy,
            (u16)sShopData->viewportObjects[i][X_COORD] * 16 + 8,
            (u16)sShopData->viewportObjects[i][Y_COORD] * 16 + 48 - graphicsInfo->height / 2,
            2);

        if (spriteId == MAX_SPRITES)
            continue;

        if (BuyMenuCheckIfObjectEventOverlapsMenuBg(sShopData->viewportObjects[i]) == TRUE)
        {
            gSprites[spriteId].subspriteTableNum = 4;
            gSprites[spriteId].subspriteMode = SUBSPRITES_ON;
        }

        StartSpriteAnim(&gSprites[spriteId], sShopData->viewportObjects[i][ANIM_NUM]);
    }

    gWeatherPtr->palProcessingState = weatherTemp; // restore weather state
    CpuFastCopy(gPlttBufferFaded + 16*16, gPlttBufferUnfaded + 16*16, PLTT_BUFFER_SIZE);
}

static bool8 BuyMenuCheckIfObjectEventOverlapsMenuBg(s16 *object)
{
    if (!BuyMenuCheckForOverlapWithMenuBg(object[X_COORD], object[Y_COORD] + 2) && object[LAYER_TYPE] != METATILE_LAYER_TYPE_COVERED)
        return TRUE;
    else
        return FALSE;
}

static bool8 BuyMenuCheckForOverlapWithMenuBg(int x, int y)
{
    const u16 *metatile = sShopData->tilemapBuffers[0];
    int offset1 = x * 2;
    int offset2 = y * 64;

    if (metatile[offset2 + offset1] == 0 &&
        metatile[offset2 + offset1 + 32] == 0 &&
        metatile[offset2 + offset1 + 1] == 0 &&
        metatile[offset2 + offset1 + 33] == 0)
        return TRUE;

    return FALSE;
}

static void Task_BuyMenu(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (!gPaletteFade.active)
    {
        s32 itemId = ListMenu_ProcessInput(tListTaskId);
        ListMenuGetScrollAndRow(tListTaskId, &sShopData->scrollOffset, &sShopData->selectedRow);

        switch (itemId)
        {
        case LIST_NOTHING_CHOSEN:
            break;
        case LIST_CANCEL:
            PlaySE(SE_SELECT);
            ExitBuyMenu(taskId);
            break;
        default:
            PlaySE(SE_SELECT);
            tItemId = itemId;
            ClearWindowTilemap(WIN_ITEM_DESCRIPTION);
            BuyMenuRemoveScrollIndicatorArrows();

            if (sMartInfo.martType == MART_TYPE_NORMAL)
                sShopData->totalCost = (GetItemPrice(itemId) >> IsPokeNewsActive(POKENEWS_SLATEPORT));
            else
                sShopData->totalCost = gDecorations[itemId].price;

            if (GetItemImportance(itemId) && (CheckBagHasItem(itemId, 1) || CheckPCHasItem(itemId, 1)))
                BuyMenuDisplayMessage(taskId, gText_ThatItemIsSoldOut, BuyMenuReturnToItemList);
            else if (!IsEnoughMoney(&gSaveBlock1Ptr->money, sShopData->totalCost))
            {
                BuyMenuDisplayMessage(taskId, gText_YouDontHaveMoney, BuyMenuReturnToItemList);
            }
            else
            {
                if (sMartInfo.martType == MART_TYPE_NORMAL)
                {
                    CopyItemName(itemId, gStringVar1);
                    if (GetItemImportance(itemId))
                    {
                        ConvertIntToDecimalStringN(gStringVar2, sShopData->totalCost, STR_CONV_MODE_LEFT_ALIGN, 6);
                        StringExpandPlaceholders(gStringVar4, gText_YouWantedVar1ThatllBeVar2);
                        tItemCount = 1;
                        sShopData->totalCost = (GetItemPrice(tItemId) >> IsPokeNewsActive(POKENEWS_SLATEPORT)) * tItemCount;
                        BuyMenuDisplayMessage(taskId, gStringVar4, BuyMenuConfirmPurchase);
                    }
                    else if (GetItemPocket(itemId) == POCKET_TM_HM)
                    {
                        StringCopy(gStringVar2, GetMoveName(ItemIdToBattleMoveId(itemId)));
                        BuyMenuDisplayMessage(taskId, gText_Var1CertainlyHowMany2, Task_BuyHowManyDialogueInit);
                    }
                    else
                    {
                        BuyMenuDisplayMessage(taskId, gText_Var1CertainlyHowMany, Task_BuyHowManyDialogueInit);
                    }
                }
                else
                {
                    StringCopy(gStringVar1, gDecorations[itemId].name);
                    ConvertIntToDecimalStringN(gStringVar2, sShopData->totalCost, STR_CONV_MODE_LEFT_ALIGN, MAX_MONEY_DIGITS);

                    if (sMartInfo.martType == MART_TYPE_DECOR)
                        StringExpandPlaceholders(gStringVar4, gText_Var1IsItThatllBeVar2);
                    else // MART_TYPE_DECOR2
                        StringExpandPlaceholders(gStringVar4, gText_YouWantedVar1ThatllBeVar2);

                    BuyMenuDisplayMessage(taskId, gStringVar4, BuyMenuConfirmPurchase);
                }
            }
            break;
        }
    }
}

static void Task_BuyHowManyDialogueInit(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    u16 quantityInBag = CountTotalItemQuantityInBag(tItemId);
    u16 maxQuantity;

    DrawStdFrameWithCustomTileAndPalette(WIN_QUANTITY_IN_BAG, FALSE, 1, 13);
    ConvertIntToDecimalStringN(gStringVar1, quantityInBag, STR_CONV_MODE_RIGHT_ALIGN, MAX_ITEM_DIGITS + 1);
    StringExpandPlaceholders(gStringVar4, gText_InBagVar1);
    BuyMenuPrint(WIN_QUANTITY_IN_BAG, gStringVar4, 0, 1, 0, COLORID_NORMAL);
    tItemCount = 1;
    DrawStdFrameWithCustomTileAndPalette(WIN_QUANTITY_PRICE, FALSE, 1, 13);
    BuyMenuPrintItemQuantityAndPrice(taskId);
    BuyMenuAddQuantityArrows();
    ScheduleBgCopyTilemapToVram(0);

    // Avoid division by zero in-case something costs 0 pokedollars.
    if (sShopData->totalCost == 0)
        maxQuantity = MAX_BAG_ITEM_CAPACITY;
    else
        maxQuantity = GetMoney(&gSaveBlock1Ptr->money) / sShopData->totalCost;

    if (maxQuantity > MAX_BAG_ITEM_CAPACITY)
        sShopData->maxQuantity = MAX_BAG_ITEM_CAPACITY;
    else
        sShopData->maxQuantity = maxQuantity;

    gTasks[taskId].func = Task_BuyHowManyDialogueHandleInput;
}

static void Task_BuyHowManyDialogueHandleInput(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (AdjustQuantityAccordingToDPadInput(&tItemCount, sShopData->maxQuantity) == TRUE)
    {
        sShopData->totalCost = (GetItemPrice(tItemId) >> IsPokeNewsActive(POKENEWS_SLATEPORT)) * tItemCount;
        BuyMenuPrintItemQuantityAndPrice(taskId);
    }
    else
    {
        if (JOY_NEW(A_BUTTON))
        {
            PlaySE(SE_SELECT);
            BuyMenuRemoveQuantityArrows(FALSE);
            ClearStdWindowAndFrameToTransparent(WIN_QUANTITY_PRICE, FALSE);
            ClearStdWindowAndFrameToTransparent(WIN_QUANTITY_IN_BAG, FALSE);
            ClearWindowTilemap(WIN_QUANTITY_PRICE);
            ClearWindowTilemap(WIN_QUANTITY_IN_BAG);
            PutWindowTilemap(WIN_ITEM_LIST);
            CopyItemName(tItemId, gStringVar1);
            ConvertIntToDecimalStringN(gStringVar2, tItemCount, STR_CONV_MODE_LEFT_ALIGN, MAX_ITEM_DIGITS);
            ConvertIntToDecimalStringN(gStringVar3, sShopData->totalCost, STR_CONV_MODE_LEFT_ALIGN, MAX_MONEY_DIGITS);
            BuyMenuDisplayMessage(taskId, gText_Var1AndYouWantedVar2, BuyMenuConfirmPurchase);
        }
        else if (JOY_NEW(B_BUTTON))
        {
            PlaySE(SE_SELECT);
            BuyMenuRemoveQuantityArrows(FALSE);
            ClearStdWindowAndFrameToTransparent(WIN_QUANTITY_PRICE, FALSE);
            ClearStdWindowAndFrameToTransparent(WIN_QUANTITY_IN_BAG, FALSE);
            ClearWindowTilemap(WIN_QUANTITY_PRICE);
            ClearWindowTilemap(WIN_QUANTITY_IN_BAG);
            BuyMenuReturnToItemList(taskId);
        }
    }
}

static void BuyMenuConfirmPurchase(u8 taskId)
{
    CreateYesNoMenuWithCallbacks(taskId, &sShopBuyMenuYesNoWindowTemplates, 1, 0, 0, 1, 13, &sShopPurchaseYesNoFuncs);
}

static void BuyMenuTryMakePurchase(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    PutWindowTilemap(WIN_ITEM_LIST);

    if (sMartInfo.martType == MART_TYPE_NORMAL)
    {
        if (AddBagItem(tItemId, tItemCount) == TRUE)
        {
            GetSetItemObtained(tItemId, FLAG_SET_ITEM_OBTAINED);
            RecordItemPurchase(taskId);
            BuyMenuDisplayMessage(taskId, gText_HereYouGoThankYou, BuyMenuSubtractMoney);
        }
        else
        {
            BuyMenuDisplayMessage(taskId, gText_NoMoreRoomForThis, BuyMenuReturnToItemList);
        }
    }
    else
    {
        if (DecorationAdd(tItemId))
        {
            if (sMartInfo.martType == MART_TYPE_DECOR)
                BuyMenuDisplayMessage(taskId, gText_ThankYouIllSendItHome, BuyMenuSubtractMoney);
            else // MART_TYPE_DECOR2
                BuyMenuDisplayMessage(taskId, gText_ThanksIllSendItHome, BuyMenuSubtractMoney);
        }
        else
        {
            BuyMenuDisplayMessage(taskId, gText_SpaceForVar1Full, BuyMenuReturnToItemList);
        }
    }
}

static void BuyMenuSubtractMoney(u8 taskId)
{
    IncrementGameStat(GAME_STAT_SHOPPED);
    RemoveMoney(&gSaveBlock1Ptr->money, sShopData->totalCost);
    PlaySE(SE_SHOP);
    PrintMoneyAmount(WIN_MONEY, 26, 17, GetMoney(&gSaveBlock1Ptr->money), 0);
    CopyWindowToVram(WIN_MONEY, COPYWIN_GFX);

    if (sMartInfo.martType == MART_TYPE_NORMAL)
        gTasks[taskId].func = Task_ReturnToItemListAfterItemPurchase;
    else
        gTasks[taskId].func = Task_ReturnToItemListAfterDecorationPurchase;
}

static void Task_ReturnToItemListAfterItemPurchase(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        u16 premierBallsToAdd = tItemCount / 10;
        if (premierBallsToAdd >= 1
         && ((I_PREMIER_BALL_BONUS <= GEN_7 && tItemId == ITEM_POKE_BALL)
          || (I_PREMIER_BALL_BONUS >= GEN_8 && (GetItemPocket(tItemId) == POCKET_POKE_BALLS))))
        {
            u32 spaceAvailable = GetFreeSpaceForItemInBag(ITEM_PREMIER_BALL);
            if (spaceAvailable < premierBallsToAdd)
                premierBallsToAdd = spaceAvailable;
        }
        else
        {
            premierBallsToAdd = 0;
        }

        PlaySE(SE_SELECT);
        AddBagItem(ITEM_PREMIER_BALL, premierBallsToAdd);
        if (premierBallsToAdd > 0)
        {
            ConvertIntToDecimalStringN(gStringVar1, premierBallsToAdd, STR_CONV_MODE_LEFT_ALIGN, MAX_ITEM_DIGITS);
            BuyMenuDisplayMessage(taskId, (premierBallsToAdd >= 2 ? gText_ThrowInPremierBalls : gText_ThrowInPremierBall), BuyMenuReturnToItemList);
        }
        else
        {
            BuyMenuReturnToItemList(taskId);
        }
    }
}

static void Task_ReturnToItemListAfterDecorationPurchase(u8 taskId)
{
    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        PlaySE(SE_SELECT);
        BuyMenuReturnToItemList(taskId);
    }
}

static void BuyMenuReturnToItemList(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    ClearDialogWindowAndFrameToTransparent(WIN_MESSAGE, FALSE);

    BuyMenuAddItemIcon(tItemId, sShopData->iconSlot ^ 1);

    RedrawListMenu(tListTaskId);
    BuyMenuUpdateMartCursor((struct ListMenu *)gTasks[tListTaskId].data);
    BuyMenuSetMartCursorSelected(FALSE);
    BuyMenuSetMartCursorVisible(TRUE);
    PutWindowTilemap(WIN_ITEM_LIST);
    PutWindowTilemap(WIN_ITEM_DESCRIPTION);
    ScheduleBgCopyTilemapToVram(0);
    BuyMenuAddScrollIndicatorArrows();
    gTasks[taskId].func = Task_BuyMenu;
}

static void BuyMenuPrintItemQuantityAndPrice(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u16 quantityTextWidth;
    u8 quantityTextX;

    FillWindowPixelBuffer(WIN_QUANTITY_PRICE, PIXEL_FILL(1));

    PrintMoneyAmount(WIN_QUANTITY_PRICE, CalculateMoneyTextHorizontalPosition(sShopData->totalCost), 8, sShopData->totalCost, TEXT_SKIP_DRAW);

    ConvertIntToDecimalStringN(gStringVar1, tItemCount, STR_CONV_MODE_LEADING_ZEROS, MAX_ITEM_DIGITS);
    StringExpandPlaceholders(gStringVar4, gText_xVar1);

    quantityTextWidth = GetStringWidth(FONT_NORMAL, gStringVar4, 0);
    if (quantityTextWidth < 32)
        quantityTextX = (32 - quantityTextWidth) / 2;
    else
        quantityTextX = 0;

    BuyMenuPrint(WIN_QUANTITY_PRICE, gStringVar4, quantityTextX, 8, 0, COLORID_NORMAL);
}

static void ExitBuyMenu(u8 taskId)
{
    FadeScreen(FADE_TO_BLACK, -4);
    gFieldCallback = MapPostLoadHook_ReturnToShopMenuNoFade;
    gTasks[taskId].func = Task_ExitBuyMenu;
}

static void Task_ExitBuyMenu(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        DestroyTask(taskId);
        SetMainCallback2(CB2_ExitBuyMenuNoFade);
    }
}

static void CB2_ExitBuyMenuNoFade(void)
{
    // Clean up after CB2_BuyMenu has finished rendering its final frame.
    BuyMenuRemoveMartFrameSprites();
    BuyMenuRemoveMartCursorSprites();
    BuyMenuRemoveScrollIndicatorArrows();
    BuyMenuRemoveQuantityArrows(TRUE);

    // Upload an OAM buffer that no longer references the removed UI sprites.
    BuildOamBuffer();

    BuyMenuFreeMemory();
    SetMainCallback2(CB2_ReturnToField);
}

static void ClearItemPurchases(void)
{
    sPurchaseHistoryId = 0;
    memset(gMartPurchaseHistory, 0, sizeof(gMartPurchaseHistory));
}

static void RecordItemPurchase(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    u16 i;

    for (i = 0; i < ARRAY_COUNT(gMartPurchaseHistory); i++)
    {
        if (gMartPurchaseHistory[i].itemId == tItemId && gMartPurchaseHistory[i].quantity != 0)
        {
            if (gMartPurchaseHistory[i].quantity + tItemCount > 255)
                gMartPurchaseHistory[i].quantity = 255;
            else
                gMartPurchaseHistory[i].quantity += tItemCount;
            return;
        }
    }

    if (sPurchaseHistoryId < ARRAY_COUNT(gMartPurchaseHistory))
    {
        gMartPurchaseHistory[sPurchaseHistoryId].itemId = tItemId;
        gMartPurchaseHistory[sPurchaseHistoryId].quantity = tItemCount;
        sPurchaseHistoryId++;
    }
}

#undef tItemCount
#undef tItemId
#undef tListTaskId
#undef tCallbackHi
#undef tCallbackLo

void CreatePokemartMenu(const u16 *itemsForSale)
{
    CreateShopMenu(MART_TYPE_NORMAL);
    SetShopItemsForSale(itemsForSale);
    ClearItemPurchases();
    SetShopMenuCallback(ScriptContext_Enable);
}

void CreateDecorationShop1Menu(const u16 *itemsForSale)
{
    CreateShopMenu(MART_TYPE_DECOR);
    SetShopItemsForSale(itemsForSale);
    SetShopMenuCallback(ScriptContext_Enable);
}

void CreateDecorationShop2Menu(const u16 *itemsForSale)
{
    CreateShopMenu(MART_TYPE_DECOR2);
    SetShopItemsForSale(itemsForSale);
    SetShopMenuCallback(ScriptContext_Enable);
}
