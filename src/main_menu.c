#include "global.h"
#include "trainer_pokemon_sprites.h"
#include "bg.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "constants/trainers.h"
#include "data.h"
#include "decompress.h"
#include "event_data.h"
#include "field_effect.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "international_string_util.h"
#include "link.h"
#include "main.h"
#include "main_menu.h"
#include "menu.h"
#include "list_menu.h"
#include "mystery_event_menu.h"
#include "naming_screen.h"
#include "oak_speech.h"
#include "option_menu.h"
#include "overworld.h"
#include "palette.h"
#include "party_menu.h"
#include "pokeball.h"
#include "pokedex.h"
#include "pokemon.h"
#include "random.h"
#include "rowan_tv.h"
#include "rtc.h"
#include "save.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "strings.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "title_screen.h"
#include "util.h"
#include "window.h"
#include "mystery_gift_menu.h"

/*
 * Main menu state machine
 * -----------------------
 *
 * Entry point: CB2_InitMainMenu
 *
 * Note: States advance sequentially unless otherwise stated.
 *
 * CB2_InitMainMenu / CB2_ReinitMainMenu
 *  - Both of these states call InitMainMenu, which does all the work.
 *  - In the Reinit case, the init code will check if the user came from
 *    the options screen. If they did, then the options menu item is
 *    pre-selected.
 *
 * Task_MainMenuCheckSaveFile
 *  - Determines how many menu options to show based on whether
 *    the save file is Ok, empty, corrupted, etc.
 *  - If there was an error loading the save file, advance to
 *    Task_WaitForSaveFileErrorWindow.
 *  - If there were no errors, advance to Task_MainMenuCheckBattery.
 *  - Note that the check to enable Mystery Events would normally happen
 *    here, but this version of Emerald has them disabled.
 *
 * Task_WaitForSaveFileErrorWindow
 *  - Wait for the text to finish printing and then for the A button
 *    to be pressed.
 *
 * Task_MainMenuCheckBattery
 *  - If the battery is OK, advance to Task_DisplayMainMenu.
 *  - If the battery is dry, advance to Task_WaitForBatteryDryErrorWindow.
 *
 * Task_WaitForBatteryDryErrorWindow
 *  - Wait for the text to finish printing and then for the A button
 *    to be pressed.
 *
 * Task_DisplayMainWindow
 *  - Display the buttons to the user. If the menu is in HAS_MYSTERY_EVENTS
 *    mode, there are too many buttons for one screen and a scrollbar is added,
 *    and the scrollbar task is spawned (Task_ScrollIndicatorArrowPairOnMainMenu).
 *
 * Task_HighlightSelectedMainMenuItem
 *  - Update the UI to match the currently selected item.
 *
 * Task_HandleMainMenuInput
 *  - If A is pressed, advance to Task_HandleMainMenuAPressed.
 *  - If B is pressed, return to the title screen via CB2_InitTitleScreen.
 *  - If Up or Down is pressed, handle scrolling if there is a scroll bar, change
 *    the selection, then go back to Task_HighlightSelectedMainMenuItem.
 *
 * Task_HandleMainMenuAPressed
 *  - If the user selected New Game, advance to Task_NewGameBirchSpeech_Init.
 *  - If the user selected Continue, advance to CB2_ContinueSavedGame.
 *  - If the user selected the Options menu, advance to CB2_InitOptionMenu.
 *  - If the user selected Mystery Gift, advance to CB2_InitMysteryGift. However,
 *    if the wireless adapter was removed, instead advance to
 *    Task_DisplayMainMenuInvalidActionError.
 *  - Code to start a Mystery Event is present here, but is unreachable in this
 *    version.
 *
 * Task_HandleMainMenuBPressed
 *  - Clean up the main menu and go back to CB2_InitTitleScreen.
 *
 * Task_DisplayMainMenuInvalidActionError
 *  - Print one of three different error messages, wait for the text to stop
 *    printing, and then wait for A or B to be pressed.
 * - Then advance to Task_HandleMainMenuBPressed.
 *
 * Task_NewGameBirchSpeech_Init
 *  - Load the sprites for the intro speech, start playing music
 * Task_NewGameBirchSpeech_WaitToShowBirch
 *  - Spawn Task_NewGameBirchSpeech_FadeInTarget1OutTarget2
 *  - Spawn Task_NewGameBirchSpeech_FadePlatformOut
 *  - Both of these tasks destroy themselves when done.
 * Task_NewGameBirchSpeech_WaitForSpriteFadeInWelcome
 * Task_NewGameBirchSpeech_ThisIsAPokemon
 *  - When the text is done printing, spawns Task_NewGameBirchSpeechSub_InitPokeball
 * Task_NewGameBirchSpeech_MainSpeech
 * Task_NewGameBirchSpeech_AndYouAre
 * Task_NewGameBirchSpeech_StartBirchLotadPlatformFade
 * Task_NewGameBirchSpeech_StartBirchLotadPlatformFade
 * Task_NewGameBirchSpeech_SlidePlatformAway
 * Task_NewGameBirchSpeech_StartPlayerFadeIn
 * Task_NewGameBirchSpeech_StartGenderFadeIn
 * Task_NewGameBirchSpeech_FadeInLucas
 * Task_NewGameBirchSpeech_FadeInDawn
 * Task_NewGameBirchSpeech_ShowGenderTextbox
 *  - Textbox hidden; Lucas fades in, then Dawn, then the textbox returns.
 * Task_NewGameBirchSpeech_BoyOrGirl
 * Task_NewGameBirchSpeech_WaitToShowGenderMenu
 * Task_NewGameBirchSpeech_WaitForGenderContinue
 *  - Dawn and Lucas running sprites shown idle (frame 0, no fade) until the
 *    player presses A/B to continue the dialogue.
 * Task_NewGameBirchSpeech_ChooseGender
 *  - DPPt style: D-Pad moves the focus; the focused runner animates and the
 *    other holds its current frame at ~50% opacity.
 * Task_NewGameBirchSpeech_SlideGenderToCenter
 *  - Selected runner freezes on its current frame, the other is hidden, and
 *    the selected one slides to the center of the screen.
 * Task_NewGameBirchSpeech_ConfirmGender
 * Task_NewGameBirchSpeech_CreateGenderYesNo
 * Task_NewGameBirchSpeech_ProcessGenderYesNo
 *  - "All right, so you're a boy/girl?" with a YES/NO box in the top left.
 *  - YES advances to Task_NewGameBirchSpeech_WhatsYourName.
 *  - NO fades the runner and textbox out (Task_NewGameBirchSpeech_FadeOutGender),
 *    then replays the staged entrance (Task_NewGameBirchSpeech_StartGenderFadeIn)
 *    before returning to Task_NewGameBirchSpeech_BoyOrGirl.
 *  - Advances to Task_NewGameBirchSpeech_WhatsYourName when done.
 *
 * Task_NewGameBirchSpeech_WhatsYourName
 * Task_NewGameBirchSpeech_WaitForWhatsYourNameToPrint
 * Task_NewGameBirchSpeech_WaitPressBeforeNameChoice
 * Task_NewGameBirchSpeech_StartNamingScreen
 * C2_NamingScreen
 *  - Returns to CB2_NewGameBirchSpeech_ReturnFromNamingScreen when done
 * CB2_NewGameBirchSpeech_ReturnFromNamingScreen
 * Task_NewGameBirchSpeech_ReturnFromNamingScreenShowTextbox
 * Task_NewGameBirchSpeech_SoItsPlayerName
 * Task_NewGameBirchSpeech_CreateNameYesNo
 * Task_NewGameBirchSpeech_ProcessNameYesNoMenu
 *  - If confirmed, advance to Task_NewGameBirchSpeech_SlidePlatformAway2.
 *  - Otherwise, hide the textbox, fade the runner out and replay the staged
 *    gender selection entrance (Task_NewGameBirchSpeech_FadeOutGender).
 *
 * Task_NewGameBirchSpeech_SlidePlatformAway2
 * Task_NewGameBirchSpeech_ReshowBirchLotad
 * Task_NewGameBirchSpeech_WaitForSpriteFadeInAndTextPrinter
 * Task_NewGameBirchSpeech_AreYouReady
 * Task_NewGameBirchSpeech_ShrinkPlayer
 * Task_NewGameBirchSpeech_WaitForPlayerShrink
 * Task_NewGameBirchSpeech_FadePlayerToWhite
 * Task_NewGameBirchSpeech_Cleanup
 *  - Advances to CB2_NewGame.
 *
 * Task_NewGameBirchSpeechSub_InitPokeball
 *  - Advances to Task_NewGameBirchSpeechSub_WaitForLotad
 * Task_NewGameBirchSpeechSub_WaitForLotad
 *  - Destroys itself when done.
 */

#define OPTION_MENU_FLAG (1 << 15)

// Static type declarations

// Static RAM declarations
static EWRAM_DATA u8 sBorderPulseTimer = 0;
static EWRAM_DATA bool8 sStartedPokeBallTask = 0;
// Frame the chosen gender runner was frozen on, so it can be restored after
// the naming screen recreates all the sprites.
static EWRAM_DATA u8 sGenderRunFrozenFrame = 0;
static EWRAM_DATA u16 sCurrItemAndOptionMenuCheck = 0;
static u8 sBirchSpeechMainTaskId;

// Static ROM declarations

static u32 InitMainMenu(bool8);
static void Task_MainMenuCheckSaveFile(u8);
static void Task_MainMenuCheckBattery(u8);
static void Task_WaitForSaveFileErrorWindow(u8);
static void CreateMainMenuErrorWindow(const u8 *);
static void ClearMainMenuWindowTilemap(const struct WindowTemplate *);
static void Task_DisplayMainMenu(u8);
static void Task_WaitForBatteryDryErrorWindow(u8);
static void MainMenu_FormatSavegameText(void);
static void HighlightSelectedMainMenuItem(enum PartyMenuType, u8, s16);
static void Task_HandleMainMenuInput(u8);
static void Task_HandleMainMenuAPressed(u8);
static void Task_HandleMainMenuBPressed(u8);
static void Task_NewGameBirchSpeech_Init(u8);
static void Task_DisplayMainMenuInvalidActionError(u8);
static void AddBirchSpeechObjects(u8);
static void Task_NewGameBirchSpeech_WaitToShowBirch(u8);
static void Task_NewGameBirchSpeech_HideBoxAndFadeBuneary(u8);
static void Task_NewGameBirchSpeech_WaitForBunearyFadeOut(u8);
static void Task_NewGameBirchSpeech_WaitAfterBunearyFade(u8);
static void Task_NewGameBirchSpeech_ShowHelloThere(u8);
static void Task_NewGameBirchSpeech_WaitForHelloThere(u8);
static void NewGameBirchSpeech_SetupBottomGradient(void);
static void NewGameBirchSpeech_StartFadeInTarget1OutTarget2(u8, u8);
static void NewGameBirchSpeech_StartFadePlatformOut(u8, u8);
static void Task_NewGameBirchSpeech_WaitForSpriteFadeInWelcome(u8);
static void NewGameBirchSpeech_ClearWindow(u8);
static void Task_NewGameBirchSpeech_ThisIsAPokemon(u8);
static void Task_NewGameBirchSpeech_MainSpeech(u8);
static void NewGameBirchSpeech_WaitForThisIsPokemonText(struct TextPrinterTemplate *, u16);
static void Task_NewGameBirchSpeech_AndYouAre(u8);
static void Task_NewGameBirchSpeechSub_WaitForLotad(u8);
static void Task_NewGameBirchSpeech_StartBirchLotadPlatformFade(u8);
static void NewGameBirchSpeech_StartFadeOutTarget1InTarget2(u8, u8);
static void NewGameBirchSpeech_StartFadePlatformIn(u8, u8);
static void Task_NewGameBirchSpeech_SlidePlatformAway(u8);
static void Task_NewGameBirchSpeech_StartPlayerFadeIn(u8);
static void Task_NewGameBirchSpeech_BoyOrGirl(u8);
static void LoadMainMenuWindowFrameTiles(u8, u16);
static void LoadMainMenuStdWindowFrameTiles(u8, u16);
static void DrawMainMenuWindowBorder(const struct WindowTemplate *, u16, u8);
static void Task_HighlightSelectedMainMenuItem(u8);
static void Task_NewGameBirchSpeech_WaitToShowGenderMenu(u8);
static void Task_NewGameBirchSpeech_ChooseGender(u8);
static void NewGameBirchSpeech_ShowGenderSprites(u8);
static void NewGameBirchSpeech_UpdateGenderHighlight(u8);
static void Task_NewGameBirchSpeech_WaitForGenderContinue(u8);
static void NewGameBirchSpeech_SetGenderRunAnim(u8, u8);
static void Task_NewGameBirchSpeech_SlideGenderToCenter(u8);
static void Task_NewGameBirchSpeech_ConfirmGender(u8);
static void Task_NewGameBirchSpeech_CreateGenderYesNo(u8);
static void Task_NewGameBirchSpeech_ProcessGenderYesNo(u8);
static void Task_NewGameBirchSpeech_FadeOutGender(u8);
static void Task_NewGameBirchSpeech_StartGenderFadeIn(u8);
static void Task_NewGameBirchSpeech_FadeInLucas(u8);
static void Task_NewGameBirchSpeech_FadeInDawn(u8);
static void Task_NewGameBirchSpeech_ShowGenderTextbox(u8);
static void NewGameBirchSpeech_HideGenderYesNoBg(void);
static void NewGameBirchSpeech_CreateTopLeftYesNo(void);
static void NewGameBirchSpeech_StartFadeOutGender(u8);
static void NewGameBirchSpeech_FreezeGenderRunFrame(u8, u8);
static void NewGameBirchSpeech_SetGenderRunPaused(u8, bool8);
static void Task_NewGameBirchSpeech_WhatsYourName(u8);
static void Task_NewGameBirchSpeech_WaitForWhatsYourNameToPrint(u8);
static void Task_NewGameBirchSpeech_WaitPressBeforeNameChoice(u8);
static void Task_NewGameBirchSpeech_StartNamingScreen(u8);
static void CB2_NewGameBirchSpeech_ReturnFromNamingScreen(void);
static void Task_NewGameBirchSpeech_CreateNameYesNo(u8);
static void Task_NewGameBirchSpeech_ProcessNameYesNoMenu(u8);
void CreateYesNoMenuParameterized(u8, u8, u16, u16, u8, u8);
static void Task_NewGameBirchSpeech_SlidePlatformAway2(u8);
static void Task_NewGameBirchSpeech_ReshowBirchLotad(u8);
static void Task_NewGameBirchSpeech_WaitForNameContinue(u8);
static void Task_NewGameBirchSpeech_WaitForRowanThenYourePlayer(u8);
static void Task_NewGameBirchSpeech_WaitForSpriteFadeInAndTextPrinter(u8);
static void Task_NewGameBirchSpeech_ShowRival(u8);
static void Task_NewGameBirchSpeech_WaitForThisBoyHere(u8);
static void Task_NewGameBirchSpeech_WaitToShowRivalNameMenu(u8);
static void Task_NewGameBirchSpeech_ChooseRivalName(u8);
static void Task_NewGameBirchSpeech_StartRivalNamingScreen(u8);
static void Task_NewGameBirchSpeech_WhatsHisName(u8);
static void Task_NewGameBirchSpeech_SoItsRivalName(u8);
static void Task_NewGameBirchSpeech_CreateRivalNameYesNo(u8);
static void Task_NewGameBirchSpeech_ProcessRivalNameYesNoMenu(u8);
static void Task_NewGameBirchSpeech_RivalNameSlidePlatformAway(u8);
static void CB2_NewGameBirchSpeech_ReturnFromRivalNamingScreen(void);
static void Task_NewGameBirchSpeech_ReturnFromRivalNamingScreenShowTextbox(u8);
static void NewGameBirchSpeech_ShowRivalNameMenu(void);
static void NewGameBirchSpeech_ClearMenuWindow(u8, u8);
static void Task_NewGameBirchSpeech_AreYouReady(u8);
static void Task_NewGameBirchSpeech_ShrinkPlayer(u8);
static void SpriteCB_MovePlayerDownWhileShrinking(struct Sprite *);
static void Task_NewGameBirchSpeech_WaitForPlayerShrink(u8);
static void Task_NewGameBirchSpeech_FadePlayerToWhite(u8);
static void Task_NewGameBirchSpeech_Cleanup(u8);
static void Task_NewGameBirchSpeech_StartRowanTV(u8);
static void SpriteCB_Null(struct Sprite *);
static void SpriteCB_RowanTop(struct Sprite *);
static void SpriteCB_RowanBottom(struct Sprite *);
static void Task_NewGameBirchSpeech_ReturnFromNamingScreenShowTextbox(u8);
static void MainMenu_FormatSavegamePlayer(void);
static void MainMenu_FormatSavegamePokedex(void);
static void MainMenu_FormatSavegameTime(void);
static void MainMenu_FormatSavegameBadges(void);
static void UpdateBorderPulse(u8);

// .rodata

static const u16 sStdMainMenuTextWindow_Gfx[]  = INCGFX_U16("graphics/text_window/std.png", ".4bpp");
static const u16 sStdMainMenuTextWindow_Pal[]  = INCGFX_U16("graphics/text_window/std.png", ".gbapal");



static const u16 sBirchSpeechBgPals[][16] = {
    INCGFX_U16("graphics/birch_speech/bg0.pal", ".gbapal"),
    INCGFX_U16("graphics/birch_speech/bg1.pal", ".gbapal")
};

static const u32 sBirchSpeechShadowGfx[] = INCGFX_U32("graphics/birch_speech/shadow.png", ".4bpp.smol");
static const u32 sBirchSpeechBgMap[] = INCGFX_U32("graphics/birch_speech/map.bin", ".smolTM");
static const u16 sBirchSpeechBgGradientPal[] = INCGFX_U16("graphics/birch_speech/bg2.pal", ".gbapal");

static const u8 gText_SaveFileCorrupted[] = _("The save file is corrupted. The\nprevious save file will be loaded.");
static const u8 gText_SaveFileErased[] = _("The save file has been erased\ndue to corruption or damage.");
static const u8 gJPText_No1MSubCircuit[] = _("1Mサブきばんが ささっていません！");
static const u8 gText_BatteryRunDry[] = _("The internal battery has run dry.\nThe game can be played.\pHowever, clock-based events will\nno longer occur.");

static const u8 gText_MainMenuNewGame[] = _("NEW GAME");
static const u8 gText_MainMenuContinue[] = _("CONTINUE");
static const u8 gText_MainMenuOption[] = _("OPTION");
static const u8 gText_MainMenuMysteryGift[] = _("MYSTERY GIFT");
static const u8 gText_MainMenuMysteryGift2[] = _("MYSTERY GIFT");
static const u8 gText_MainMenuMysteryEvents[] = _("MYSTERY EVENTS");
static const u8 gText_WirelessNotConnected[] = _("The Wireless Adapter is not\nconnected.");
static const u8 gText_MysteryGiftCantUse[] = _("MYSTERY GIFT can't be used while\nthe Wireless Adapter is attached.");
static const u8 gText_MysteryEventsCantUse[] = _("MYSTERY EVENTS can't be used while\nthe Wireless Adapter is attached.");

static const u8 gText_ContinueMenuPlayer[] = _("PLAYER");
static const u8 gText_ContinueMenuTime[] = _("TIME");
static const u8 gText_ContinueMenuPokedex[] = _("POKéDEX");
static const u8 gText_ContinueMenuBadges[] = _("BADGES");

#define MENU_LEFT 2
#define MENU_TOP_WIN0 1
#define MENU_TOP_WIN1 5
#define MENU_TOP_WIN2 1
#define MENU_TOP_WIN3 13
#define MENU_TOP_WIN4 17
#define MENU_TOP_WIN5 19
#define MENU_TOP_WIN6 23
#define MENU_WIDTH 26
#define MENU_HEIGHT_WIN0 2
#define MENU_HEIGHT_WIN1 2
#define MENU_HEIGHT_WIN2 10
#define MENU_HEIGHT_WIN3 2
#define MENU_HEIGHT_WIN4 2
#define MENU_HEIGHT_WIN5 2
#define MENU_HEIGHT_WIN6 2

#define MENU_LEFT_ERROR 2
#define MENU_TOP_ERROR 15
#define MENU_WIDTH_ERROR 26
#define MENU_HEIGHT_ERROR 4

#define MENU_SHADOW_PADDING 1

#define MENU_WIN_HCOORDS WIN_RANGE(((MENU_LEFT - 1) * 8) + MENU_SHADOW_PADDING, (MENU_LEFT + MENU_WIDTH + 1) * 8 - MENU_SHADOW_PADDING)
#define MENU_WIN_VCOORDS(n) WIN_RANGE(((MENU_TOP_WIN##n - 1) * 8) + MENU_SHADOW_PADDING, (MENU_TOP_WIN##n + MENU_HEIGHT_WIN##n + 1) * 8 - MENU_SHADOW_PADDING)
#define MENU_SCROLL_SHIFT WIN_RANGE(32, 32)

static const struct WindowTemplate sWindowTemplates_MainMenu[] =
{
    // No saved game
    // NEW GAME
    {
        .bg = 0,
        .tilemapLeft = MENU_LEFT,
        .tilemapTop = MENU_TOP_WIN0,
        .width = MENU_WIDTH,
        .height = MENU_HEIGHT_WIN0,
        .paletteNum = 15,
        .baseBlock = 1
    },
    // OPTIONS
    {
        .bg = 0,
        .tilemapLeft = MENU_LEFT,
        .tilemapTop = MENU_TOP_WIN1,
        .width = MENU_WIDTH,
        .height = MENU_HEIGHT_WIN1,
        .paletteNum = 15,
        .baseBlock = 0x35
    },
    // Has saved game
    // CONTINUE
    {
        .bg = 0,
        .tilemapLeft = MENU_LEFT,
        .tilemapTop = MENU_TOP_WIN2,
        .width = MENU_WIDTH,
        .height = MENU_HEIGHT_WIN2,
        .paletteNum = 15,
        .baseBlock = 0x035
    },
    // NEW GAME
    {
        .bg = 0,
        .tilemapLeft = MENU_LEFT,
        .tilemapTop = MENU_TOP_WIN3,
        .width = MENU_WIDTH,
        .height = MENU_HEIGHT_WIN3,
        .paletteNum = 15,
        .baseBlock = 0x139
    },
    // OPTION / MYSTERY GIFT
    {
        .bg = 0,
        .tilemapLeft = MENU_LEFT,
        .tilemapTop = MENU_TOP_WIN4,
        .width = MENU_WIDTH,
        .height = MENU_HEIGHT_WIN4,
        .paletteNum = 15,
        .baseBlock = 0x16D
    },
    // OPTION / MYSTERY EVENTS
    {
        .bg = 0,
        .tilemapLeft = MENU_LEFT,
        .tilemapTop = MENU_TOP_WIN5,
        .width = MENU_WIDTH,
        .height = MENU_HEIGHT_WIN5,
        .paletteNum = 15,
        .baseBlock = 0x1A1
    },
    // OPTION
    {
        .bg = 0,
        .tilemapLeft = MENU_LEFT,
        .tilemapTop = MENU_TOP_WIN6,
        .width = MENU_WIDTH,
        .height = MENU_HEIGHT_WIN6,
        .paletteNum = 15,
        .baseBlock = 0x1D5
    },
    // Error message window
    {
        .bg = 0,
        .tilemapLeft = MENU_LEFT_ERROR,
        .tilemapTop = MENU_TOP_ERROR,
        .width = MENU_WIDTH_ERROR,
        .height = MENU_HEIGHT_ERROR,
        .paletteNum = 15,
        .baseBlock = 0x16D
    },
    DUMMY_WIN_TEMPLATE
};

static const struct WindowTemplate sNewGameBirchSpeechTextWindows[] =
{
    {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 15,
        .width = 27,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 1
    },
    // Unused since the BOY/GIRL menu was removed; kept so later windows keep their indices.
    {
        .bg = 0,
        .tilemapLeft = 3,
        .tilemapTop = 5,
        .width = 6,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x6D
    },
    {
        .bg = 0,
        .tilemapLeft = 3,
        .tilemapTop = 2,
        .width = 9,
        .height = 10,
        .paletteNum = 15,
        .baseBlock = 0x85
    },
    DUMMY_WIN_TEMPLATE
};

static const u16 sMainMenuBgPal[] = INCGFX_U16("graphics/interface/main_menu_bg.pal", ".gbapal");
static const u16 sMainMenuTextPal[] = INCGFX_U16("graphics/interface/main_menu_text.pal", ".gbapal");

static const u8 sTextColor_Headers[] = {TEXT_DYNAMIC_COLOR_1, TEXT_DYNAMIC_COLOR_2, TEXT_DYNAMIC_COLOR_3};
static const u8 sTextColor_MenuInfo[] = {TEXT_DYNAMIC_COLOR_1, TEXT_COLOR_WHITE, TEXT_DYNAMIC_COLOR_3};


// Platinum's main menu active border cycles through 8 colors from Mint Green to a light almost white-yellow

static const u16 sPlatinumBorderPulseSteps[8][3] = { 
    { RGB( 6, 17, 13), RGB(12, 28, 19), RGB(20, 31, 24) }, // Step 0: Mint green
    { RGB( 8, 18, 14), RGB(15, 28, 20), RGB(22, 31, 24) }, // Step 1: Fresh bright mint
    { RGB(11, 18, 14), RGB(17, 29, 20), RGB(23, 31, 25) }, // Step 2: Light spring mint
    { RGB(13, 19, 15), RGB(20, 29, 21), RGB(25, 31, 25) }, // Step 3: Soft pastel mint
    { RGB(15, 20, 16), RGB(22, 29, 21), RGB(26, 31, 26) }, // Step 4: Mint-ivory midpoint
    { RGB(17, 21, 17), RGB(25, 29, 22), RGB(28, 31, 26) }, // Step 5: Pale cream-mint
    { RGB(20, 21, 17), RGB(27, 30, 22), RGB(29, 31, 27) }, // Step 6: Light cream-yellow
    { RGB(22, 22, 18), RGB(30, 30, 23), RGB(31, 31, 27) }, // Step 7: Almost-white light yellow (peak)
};
static const struct BgTemplate sMainMenuBgTemplates[] = {
    {
        .bg = 0,
        .charBaseIndex = 2,
        .mapBaseIndex = 30,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0
    },
    {
        .bg = 1,
        .charBaseIndex = 0,
        .mapBaseIndex = 7,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 3,
        .baseTile = 0
    }
};

static const struct BgTemplate sBirchBgTemplate = {
    .bg = 0,
    .charBaseIndex = 3,
    .mapBaseIndex = 30,
    .screenSize = 0,
    .paletteMode = 0,
    .priority = 0,
    .baseTile = 0
};

// Layer for the gender confirmation YES/NO box. It shares BG0's tiles (window
// frame + window gfx) but has its own tilemap so it can be scrolled by a
// non-multiple of 8 to sit GENDER_YESNO_OFFSET pixels from the screen corner.
#define GENDER_YESNO_BG       2
#define GENDER_YESNO_MAP_BASE 31
#define GENDER_YESNO_OFFSET   12

static const struct BgTemplate sBirchGenderYesNoBgTemplate = {
    .bg = GENDER_YESNO_BG,
    .charBaseIndex = 3,
    .mapBaseIndex = GENDER_YESNO_MAP_BASE,
    .screenSize = 0,
    .paletteMode = 0,
    .priority = 0,
    .baseTile = 0
};

static const struct ScrollArrowsTemplate sScrollArrowsTemplate_MainMenu = {2, 0x78, 8, 3, 0x78, 0x98, 3, 4, 1, 1, 0};

static const union AffineAnimCmd sSpriteAffineAnim_PlayerShrink[] = {
    AFFINEANIMCMD_FRAME(-2, -2, 0, 0x30),
    AFFINEANIMCMD_END
};

static const union AffineAnimCmd *const sSpriteAffineAnimTable_PlayerShrink[] =
{
    sSpriteAffineAnim_PlayerShrink
};

// Gender selection running sprites. Each sheet is 4 frames of 64x128 laid out
// in a row. GBA OBJs max out at 64x64, so every character is drawn with a top
// and a bottom sprite. Converting with 8x8-tile metatiles orders the tiles as
// top frames 0-3 followed by bottom frames 0-3.
#define TAG_GENDER_RUN_LUCAS 0xB1E0
#define TAG_GENDER_RUN_DAWN  0xB1E1
#define GENDER_RUN_FRAMES    4
#define GENDER_RUN_FRAME_DURATION 10 // ~6 frames per second

static const u32 sLucasRun_Gfx[] = INCGFX_U32("graphics/birch_speech/lucas_run.png", ".4bpp", "-mwidth 8 -mheight 8");
static const u16 sLucasRun_Pal[] = INCGFX_U16("graphics/birch_speech/lucas_run.png", ".gbapal");
static const u32 sDawnRun_Gfx[] = INCGFX_U32("graphics/birch_speech/dawn_run.png", ".4bpp", "-mwidth 8 -mheight 8");
static const u16 sDawnRun_Pal[] = INCGFX_U16("graphics/birch_speech/dawn_run.png", ".gbapal");

static const struct SpritePalette sSpritePalette_LucasRun = {sLucasRun_Pal, TAG_GENDER_RUN_LUCAS};
static const struct SpritePalette sSpritePalette_DawnRun = {sDawnRun_Pal, TAG_GENDER_RUN_DAWN};

static const struct SpriteFrameImage sPicTable_LucasRunTop[] =
{
    overworld_frame(sLucasRun_Gfx, 8, 8, 0),
    overworld_frame(sLucasRun_Gfx, 8, 8, 1),
    overworld_frame(sLucasRun_Gfx, 8, 8, 2),
    overworld_frame(sLucasRun_Gfx, 8, 8, 3),
};

static const struct SpriteFrameImage sPicTable_LucasRunBottom[] =
{
    overworld_frame(sLucasRun_Gfx, 8, 8, 4),
    overworld_frame(sLucasRun_Gfx, 8, 8, 5),
    overworld_frame(sLucasRun_Gfx, 8, 8, 6),
    overworld_frame(sLucasRun_Gfx, 8, 8, 7),
};

static const struct SpriteFrameImage sPicTable_DawnRunTop[] =
{
    overworld_frame(sDawnRun_Gfx, 8, 8, 0),
    overworld_frame(sDawnRun_Gfx, 8, 8, 1),
    overworld_frame(sDawnRun_Gfx, 8, 8, 2),
    overworld_frame(sDawnRun_Gfx, 8, 8, 3),
};

static const struct SpriteFrameImage sPicTable_DawnRunBottom[] =
{
    overworld_frame(sDawnRun_Gfx, 8, 8, 4),
    overworld_frame(sDawnRun_Gfx, 8, 8, 5),
    overworld_frame(sDawnRun_Gfx, 8, 8, 6),
    overworld_frame(sDawnRun_Gfx, 8, 8, 7),
};

static const struct OamData sOam_GenderRun =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .shape = SPRITE_SHAPE(64x64),
    .size = SPRITE_SIZE(64x64),
    .priority = 0,
};

enum {
    GENDER_RUN_ANIM_IDLE,
    GENDER_RUN_ANIM_RUN,
};

static const union AnimCmd sAnim_GenderRun_Idle[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END
};

static const union AnimCmd sAnim_GenderRun_Run[] =
{
    ANIMCMD_FRAME(0, GENDER_RUN_FRAME_DURATION),
    ANIMCMD_FRAME(1, GENDER_RUN_FRAME_DURATION),
    ANIMCMD_FRAME(2, GENDER_RUN_FRAME_DURATION),
    ANIMCMD_FRAME(3, GENDER_RUN_FRAME_DURATION),
    ANIMCMD_JUMP(0)
};

static const union AnimCmd *const sAnims_GenderRun[] =
{
    [GENDER_RUN_ANIM_IDLE] = sAnim_GenderRun_Idle,
    [GENDER_RUN_ANIM_RUN]  = sAnim_GenderRun_Run,
};

static void SpriteCB_GenderRunBottom(struct Sprite *sprite);

static const struct SpriteTemplate sSpriteTemplate_LucasRunTop =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_GENDER_RUN_LUCAS,
    .oam = &sOam_GenderRun,
    .anims = sAnims_GenderRun,
    .images = sPicTable_LucasRunTop,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static const struct SpriteTemplate sSpriteTemplate_LucasRunBottom =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_GENDER_RUN_LUCAS,
    .oam = &sOam_GenderRun,
    .anims = sAnims_GenderRun,
    .images = sPicTable_LucasRunBottom,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_GenderRunBottom,
};

static const struct SpriteTemplate sSpriteTemplate_DawnRunTop =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_GENDER_RUN_DAWN,
    .oam = &sOam_GenderRun,
    .anims = sAnims_GenderRun,
    .images = sPicTable_DawnRunTop,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static const struct SpriteTemplate sSpriteTemplate_DawnRunBottom =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_GENDER_RUN_DAWN,
    .oam = &sOam_GenderRun,
    .anims = sAnims_GenderRun,
    .images = sPicTable_DawnRunBottom,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_GenderRunBottom,
};

// Entry 0 opens the naming screen; the rest are copied directly to the rival's name.
static const struct MenuAction sMenuActions_RivalName[] = {
    {COMPOUND_STRING("New name!"), {NULL}},
    {gText_ExpandedPlaceholder_Barry, {NULL}},
    {COMPOUND_STRING("Nolan"), {NULL}},
    {COMPOUND_STRING("Roy"), {NULL}},
    {COMPOUND_STRING("Gavin"), {NULL}}
};

static const u8 *const sMalePresetNames[] = {
    COMPOUND_STRING("STU"),
    COMPOUND_STRING("MILTON"),
    COMPOUND_STRING("TOM"),
    COMPOUND_STRING("KENNY"),
    COMPOUND_STRING("REID"),
    COMPOUND_STRING("JUDE"),
    COMPOUND_STRING("JAXSON"),
    COMPOUND_STRING("EASTON"),
    COMPOUND_STRING("WALKER"),
    COMPOUND_STRING("TERU"),
    COMPOUND_STRING("JOHNNY"),
    COMPOUND_STRING("BRETT"),
    COMPOUND_STRING("SETH"),
    COMPOUND_STRING("TERRY"),
    COMPOUND_STRING("CASEY"),
    COMPOUND_STRING("DARREN"),
    COMPOUND_STRING("LANDON"),
    COMPOUND_STRING("COLLIN"),
    COMPOUND_STRING("STANLEY"),
    COMPOUND_STRING("QUINCY")
};

static const u8 *const sFemalePresetNames[] = {
    COMPOUND_STRING("KIMMY"),
    COMPOUND_STRING("TIARA"),
    COMPOUND_STRING("BELLA"),
    COMPOUND_STRING("JAYLA"),
    COMPOUND_STRING("ALLIE"),
    COMPOUND_STRING("LIANNA"),
    COMPOUND_STRING("SARA"),
    COMPOUND_STRING("MONICA"),
    COMPOUND_STRING("CAMILA"),
    COMPOUND_STRING("AUBREE"),
    COMPOUND_STRING("RUTHIE"),
    COMPOUND_STRING("HAZEL"),
    COMPOUND_STRING("NADINE"),
    COMPOUND_STRING("TANJA"),
    COMPOUND_STRING("YASMIN"),
    COMPOUND_STRING("NICOLA"),
    COMPOUND_STRING("LILLIE"),
    COMPOUND_STRING("TERRA"),
    COMPOUND_STRING("LUCY"),
    COMPOUND_STRING("HALIE")
};

// The number of male vs. female names is assumed to be the same.
// If they aren't, the smaller of the two sizes will be used and any extra names will be ignored.
#define NUM_PRESET_NAMES min(ARRAY_COUNT(sMalePresetNames), ARRAY_COUNT(sFemalePresetNames))

enum
{
    HAS_NO_SAVED_GAME,  //NEW GAME, OPTION
    HAS_SAVED_GAME,     //CONTINUE, NEW GAME, OPTION
    HAS_MYSTERY_GIFT,   //CONTINUE, NEW GAME, MYSTERY GIFT, OPTION
    HAS_MYSTERY_EVENTS, //CONTINUE, NEW GAME, MYSTERY GIFT, MYSTERY EVENTS, OPTION
};

enum
{
    ACTION_NEW_GAME,
    ACTION_CONTINUE,
    ACTION_OPTION,
    ACTION_MYSTERY_GIFT,
    ACTION_MYSTERY_EVENTS,
    ACTION_EREADER,
    ACTION_INVALID
};

#define MAIN_MENU_BORDER_TILE   0x240
#define BIRCH_DLG_BASE_TILE_NUM 0xFC

static void CB2_MainMenu(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void VBlankCB_MainMenu(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

void CB2_InitMainMenu(void)
{
    InitMainMenu(FALSE);
}

void CB2_ReinitMainMenu(void)
{
    InitMainMenu(TRUE);
}

static u32 InitMainMenu(bool8 returningFromOptionsMenu)
{
    SetVBlankCallback(NULL);

    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    SetGpuReg(REG_OFFSET_BG2CNT, 0);
    SetGpuReg(REG_OFFSET_BG1CNT, 0);
    SetGpuReg(REG_OFFSET_BG0CNT, 0);
    SetGpuReg(REG_OFFSET_BG2HOFS, 0);
    SetGpuReg(REG_OFFSET_BG2VOFS, 0);
    SetGpuReg(REG_OFFSET_BG1HOFS, 0);
    SetGpuReg(REG_OFFSET_BG1VOFS, 0);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);

    DmaFill16(3, 0, (void *)VRAM, VRAM_SIZE);
    DmaFill32(3, 0, (void *)OAM, OAM_SIZE);
    DmaFill16(3, 0, (void *)(PLTT + 2), PLTT_SIZE - 2);

    ResetPaletteFade();
    LoadPalette(sMainMenuBgPal, BG_PLTT_ID(0), PLTT_SIZE_4BPP);
    LoadPalette(sMainMenuTextPal, BG_PLTT_ID(15), PLTT_SIZE_4BPP);
    ScanlineEffect_Stop();
    ResetTasks();
    ResetSpriteData();
    FreeAllSpritePalettes();
    if (returningFromOptionsMenu)
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0x10, 0, RGB_BLACK); // fade to black
    else
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0x10, 0, RGB_WHITEALPHA); // fade to white
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sMainMenuBgTemplates, ARRAY_COUNT(sMainMenuBgTemplates));
    ChangeBgX(0, 0, BG_COORD_SET);
    ChangeBgY(0, 0, BG_COORD_SET);
    ChangeBgX(1, 0, BG_COORD_SET);
    ChangeBgY(1, 0, BG_COORD_SET);
    InitWindows(sWindowTemplates_MainMenu);
    DeactivateAllTextPrinters();
    LoadMainMenuStdWindowFrameTiles(0, MAIN_MENU_BORDER_TILE);

    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WININ, 0);
    SetGpuReg(REG_OFFSET_WINOUT, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);

    EnableInterrupts(1);
    SetVBlankCallback(VBlankCB_MainMenu);
    SetMainCallback2(CB2_MainMenu);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    ShowBg(0);
    HideBg(1);
    CreateTask(Task_MainMenuCheckSaveFile, 0);

    return 0;
}

#define tMenuType data[0]
#define tCurrItem data[1]
#define tItemCount data[12]
#define tScrollArrowTaskId data[13]
#define tIsScrolled data[14]
#define tWirelessAdapterConnected data[15]

#define tArrowTaskIsScrolled data[15]   // For scroll indicator arrow task

static void UpdateBorderPulse(u8 timer)
{
    // Advance 1 step every 4 frames: 0 - 7 - 0 over 64 frames
    u8 idx = (timer >> 2) & 0x0F;
    if (idx >= 8)
        idx = 15 - idx;

    LoadPalette(&sPlatinumBorderPulseSteps[idx][1], BG_PLTT_ID(3) + 2, PLTT_SIZEOF(1));
    LoadPalette(&sPlatinumBorderPulseSteps[idx][2], BG_PLTT_ID(3) + 7, PLTT_SIZEOF(1));
}

static void Task_MainMenuCheckSaveFile(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (!gPaletteFade.active)
    {
        SetGpuReg(REG_OFFSET_WIN0H, 0);
        SetGpuReg(REG_OFFSET_WIN0V, 0);
        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG0 | WININ_WIN0_OBJ);
        SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG0 | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR);
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_EFFECT_DARKEN | BLDCNT_TGT1_BG0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        SetGpuReg(REG_OFFSET_BLDY, 7);

        if (IsWirelessAdapterConnected())
            tWirelessAdapterConnected = TRUE;
        switch (gSaveFileStatus)
        {
        case SAVE_STATUS_OK:
            tMenuType = HAS_SAVED_GAME;
            if (IsMysteryGiftEnabled())
                tMenuType++;
            gTasks[taskId].func = Task_MainMenuCheckBattery;
            break;
        case SAVE_STATUS_CORRUPT:
            CreateMainMenuErrorWindow(gText_SaveFileErased);
            tMenuType = HAS_NO_SAVED_GAME;
            gTasks[taskId].func = Task_WaitForSaveFileErrorWindow;
            break;
        case SAVE_STATUS_UPDATED:
            CreateMainMenuErrorWindow(gText_SaveFileOldUpdated);
            tMenuType = HAS_SAVED_GAME;
            gTasks[taskId].func = Task_WaitForSaveFileErrorWindow;
            break;
        case SAVE_STATUS_OUTDATED:
            CreateMainMenuErrorWindow(gText_SaveFileOldErrored);
            tMenuType = HAS_NO_SAVED_GAME;
            gTasks[taskId].func = Task_WaitForSaveFileErrorWindow;
            break;
        case SAVE_STATUS_ERROR:
            CreateMainMenuErrorWindow(gText_SaveFileCorrupted);
            gTasks[taskId].func = Task_WaitForSaveFileErrorWindow;
            tMenuType = HAS_SAVED_GAME;
            if (IsMysteryGiftEnabled() == TRUE)
                tMenuType++;
            break;
        case SAVE_STATUS_EMPTY:
        default:
            tMenuType = HAS_NO_SAVED_GAME;
            gTasks[taskId].func = Task_MainMenuCheckBattery;
            break;
        case SAVE_STATUS_NO_FLASH:
            CreateMainMenuErrorWindow(gJPText_No1MSubCircuit);
            gTasks[taskId].tMenuType = HAS_NO_SAVED_GAME;
            gTasks[taskId].func = Task_WaitForSaveFileErrorWindow;
            break;
        }
        if (sCurrItemAndOptionMenuCheck & OPTION_MENU_FLAG)   // are we returning from the options menu?
        {
            switch (tMenuType)  // if so, highlight the OPTIONS item
            {
            case HAS_NO_SAVED_GAME:
            case HAS_SAVED_GAME:
                sCurrItemAndOptionMenuCheck = tMenuType + 1;
                break;
            case HAS_MYSTERY_GIFT:
                sCurrItemAndOptionMenuCheck = 3;
                break;
            case HAS_MYSTERY_EVENTS:
                sCurrItemAndOptionMenuCheck = 4;
                break;
            }
        }
        sCurrItemAndOptionMenuCheck &= ~OPTION_MENU_FLAG;  // turn off the "returning from options menu" flag
        tCurrItem = sCurrItemAndOptionMenuCheck;
        tItemCount = tMenuType + 2;
    }
}

static void Task_WaitForSaveFileErrorWindow(u8 taskId)
{
    RunTextPrinters();
    if (!IsTextPrinterActiveOnWindow(7) && (JOY_NEW(A_BUTTON)))
    {
        ClearWindowTilemap(7);
        ClearMainMenuWindowTilemap(&sWindowTemplates_MainMenu[7]);
        gTasks[taskId].func = Task_MainMenuCheckBattery;
    }
}

static void Task_MainMenuCheckBattery(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        SetGpuReg(REG_OFFSET_WIN0H, 0);
        SetGpuReg(REG_OFFSET_WIN0V, 0);
        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG0 | WININ_WIN0_OBJ);
        SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG0 | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR);
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_EFFECT_DARKEN | BLDCNT_TGT1_BG0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        SetGpuReg(REG_OFFSET_BLDY, 7);

        if (!(RtcGetErrorStatus() & RTC_ERR_FLAG_MASK))
        {
            gTasks[taskId].func = Task_DisplayMainMenu;
        }
        else
        {
            CreateMainMenuErrorWindow(gText_BatteryRunDry);
            gTasks[taskId].func = Task_WaitForBatteryDryErrorWindow;
        }
    }
}

static void Task_WaitForBatteryDryErrorWindow(u8 taskId)
{
    RunTextPrinters();
    if (!IsTextPrinterActiveOnWindow(7) && (JOY_NEW(A_BUTTON)))
    {
        ClearWindowTilemap(7);
        ClearMainMenuWindowTilemap(&sWindowTemplates_MainMenu[7]);
        gTasks[taskId].func = Task_DisplayMainMenu;
    }
}

static void Task_DisplayMainMenu(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u16 palette;
    sBorderPulseTimer = 0; //initialise border pulse timer

    if (!gPaletteFade.active)
    {
        SetGpuReg(REG_OFFSET_WIN0H, 0);
        SetGpuReg(REG_OFFSET_WIN0V, 0);
        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG0 | WININ_WIN0_OBJ);
        SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG0 | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR);
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_EFFECT_DARKEN | BLDCNT_TGT1_BG0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        SetGpuReg(REG_OFFSET_BLDY, 3);

        palette = RGB_BLACK;
        LoadPalette(&palette, BG_PLTT_ID(15) + 14, PLTT_SIZEOF(1));

        palette = RGB_WHITE;
        LoadPalette(&palette, BG_PLTT_ID(15) + 10, PLTT_SIZEOF(1));

        palette = RGB(11, 11, 12);
        LoadPalette(&palette, BG_PLTT_ID(15) + 11, PLTT_SIZEOF(1));

        palette = RGB(21, 21, 22);
        LoadPalette(&palette, BG_PLTT_ID(15) + 12, PLTT_SIZEOF(1));

        // Note: If there is no save file, the save block is zeroed out,
        // so the default gender is MALE.
        if (gSaveBlock2Ptr->playerGender == MALE)
        {
            palette = RGB(6, 10, 31);
            LoadPalette(&palette, BG_PLTT_ID(15) + 1, PLTT_SIZEOF(1)); //blue text-fill
            palette = RGB(16, 20, 31);
            LoadPalette(&palette, BG_PLTT_ID(15) + 2, PLTT_SIZEOF(1)); //drop shadow
        }
        else
        {
            palette = RGB(31, 5, 5);
            LoadPalette(&palette, BG_PLTT_ID(15) + 1, PLTT_SIZEOF(1)); //red crimson text-fill
            palette = RGB(31, 21, 20);
            LoadPalette(&palette, BG_PLTT_ID(15) + 2, PLTT_SIZEOF(1)); //drop shadow
        }

        switch (gTasks[taskId].tMenuType)
        {
        case HAS_NO_SAVED_GAME:
        default:
            FillWindowPixelBuffer(0, PIXEL_FILL(0xA));
            FillWindowPixelBuffer(1, PIXEL_FILL(0xA));
            AddTextPrinterParameterized3(0, FONT_NORMAL, 0, 1, sTextColor_Headers, TEXT_SKIP_DRAW, gText_MainMenuNewGame);
            AddTextPrinterParameterized3(1, FONT_NORMAL, 0, 1, sTextColor_Headers, TEXT_SKIP_DRAW, gText_MainMenuOption);
            PutWindowTilemap(0);
            PutWindowTilemap(1);
            CopyWindowToVram(0, COPYWIN_GFX);
            CopyWindowToVram(1, COPYWIN_GFX);
            DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[0], MAIN_MENU_BORDER_TILE, 2);
            DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[1], MAIN_MENU_BORDER_TILE, 2);
            break;
        case HAS_SAVED_GAME:
            FillWindowPixelBuffer(2, PIXEL_FILL(0xA));
            FillWindowPixelBuffer(3, PIXEL_FILL(0xA));
            FillWindowPixelBuffer(4, PIXEL_FILL(0xA));
            AddTextPrinterParameterized3(2, FONT_NORMAL, 1, 1, sTextColor_Headers, TEXT_SKIP_DRAW, gText_MainMenuContinue);
            AddTextPrinterParameterized3(3, FONT_NORMAL, 1, 1, sTextColor_Headers, TEXT_SKIP_DRAW, gText_MainMenuNewGame);
            AddTextPrinterParameterized3(4, FONT_NORMAL, 1, 1, sTextColor_Headers, TEXT_SKIP_DRAW, gText_MainMenuOption);
            MainMenu_FormatSavegameText();
            PutWindowTilemap(2);
            PutWindowTilemap(3);
            PutWindowTilemap(4);
            CopyWindowToVram(2, COPYWIN_GFX);
            CopyWindowToVram(3, COPYWIN_GFX);
            CopyWindowToVram(4, COPYWIN_GFX);
            //Load active border frame when menu option selected
            DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[2], MAIN_MENU_BORDER_TILE, 2);
            DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[3], MAIN_MENU_BORDER_TILE, 2);
            DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[4], MAIN_MENU_BORDER_TILE, 2);
            break;
        case HAS_MYSTERY_GIFT:
            FillWindowPixelBuffer(2, PIXEL_FILL(0xA));
            FillWindowPixelBuffer(3, PIXEL_FILL(0xA));
            FillWindowPixelBuffer(4, PIXEL_FILL(0xA));
            FillWindowPixelBuffer(5, PIXEL_FILL(0xA));
            AddTextPrinterParameterized3(2, FONT_NORMAL, 0, 1, sTextColor_Headers, TEXT_SKIP_DRAW, gText_MainMenuContinue);
            AddTextPrinterParameterized3(3, FONT_NORMAL, 0, 1, sTextColor_Headers, TEXT_SKIP_DRAW, gText_MainMenuNewGame);
            AddTextPrinterParameterized3(4, FONT_NORMAL, 0, 1, sTextColor_Headers, TEXT_SKIP_DRAW, gText_MainMenuMysteryGift);
            AddTextPrinterParameterized3(5, FONT_NORMAL, 0, 1, sTextColor_Headers, TEXT_SKIP_DRAW, gText_MainMenuOption);
            MainMenu_FormatSavegameText();
            PutWindowTilemap(2);
            PutWindowTilemap(3);
            PutWindowTilemap(4);
            PutWindowTilemap(5);
            CopyWindowToVram(2, COPYWIN_GFX);
            CopyWindowToVram(3, COPYWIN_GFX);
            CopyWindowToVram(4, COPYWIN_GFX);
            CopyWindowToVram(5, COPYWIN_GFX);
            DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[2], MAIN_MENU_BORDER_TILE, 2);
            DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[3], MAIN_MENU_BORDER_TILE, 2);
            DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[4], MAIN_MENU_BORDER_TILE, 2);
            DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[5], MAIN_MENU_BORDER_TILE, 2);
            break;
        case HAS_MYSTERY_EVENTS:
            FillWindowPixelBuffer(2, PIXEL_FILL(0xA));
            FillWindowPixelBuffer(3, PIXEL_FILL(0xA));
            FillWindowPixelBuffer(4, PIXEL_FILL(0xA));
            FillWindowPixelBuffer(5, PIXEL_FILL(0xA));
            FillWindowPixelBuffer(6, PIXEL_FILL(0xA));
            AddTextPrinterParameterized3(2, FONT_NORMAL, 0, 1, sTextColor_Headers, TEXT_SKIP_DRAW, gText_MainMenuContinue);
            AddTextPrinterParameterized3(3, FONT_NORMAL, 0, 1, sTextColor_Headers, TEXT_SKIP_DRAW, gText_MainMenuNewGame);
            AddTextPrinterParameterized3(4, FONT_NORMAL, 0, 1, sTextColor_Headers, TEXT_SKIP_DRAW, gText_MainMenuMysteryGift2);
            AddTextPrinterParameterized3(5, FONT_NORMAL, 0, 1, sTextColor_Headers, TEXT_SKIP_DRAW, gText_MainMenuMysteryEvents);
            AddTextPrinterParameterized3(6, FONT_NORMAL, 0, 1, sTextColor_Headers, TEXT_SKIP_DRAW, gText_MainMenuOption);
            MainMenu_FormatSavegameText();
            PutWindowTilemap(2);
            PutWindowTilemap(3);
            PutWindowTilemap(4);
            PutWindowTilemap(5);
            PutWindowTilemap(6);
            CopyWindowToVram(2, COPYWIN_GFX);
            CopyWindowToVram(3, COPYWIN_GFX);
            CopyWindowToVram(4, COPYWIN_GFX);
            CopyWindowToVram(5, COPYWIN_GFX);
            CopyWindowToVram(6, COPYWIN_GFX);
            DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[2], MAIN_MENU_BORDER_TILE, 2);
            DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[3], MAIN_MENU_BORDER_TILE, 2);
            DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[4], MAIN_MENU_BORDER_TILE, 2);
            DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[5], MAIN_MENU_BORDER_TILE, 2);
            DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[6], MAIN_MENU_BORDER_TILE, 2);
            tScrollArrowTaskId = AddScrollIndicatorArrowPair(&sScrollArrowsTemplate_MainMenu, &sCurrItemAndOptionMenuCheck);
            gTasks[tScrollArrowTaskId].func = Task_ScrollIndicatorArrowPairOnMainMenu;
            if (sCurrItemAndOptionMenuCheck == 4)
            {
                ChangeBgY(0, 0x2000, BG_COORD_ADD);
                ChangeBgY(1, 0x2000, BG_COORD_ADD);
                tIsScrolled = TRUE;
                gTasks[tScrollArrowTaskId].tArrowTaskIsScrolled = TRUE;
            }
            break;
        }
        gTasks[taskId].func = Task_HighlightSelectedMainMenuItem;
    }
}

static void Task_HighlightSelectedMainMenuItem(u8 taskId)
{
    HighlightSelectedMainMenuItem(gTasks[taskId].tMenuType, gTasks[taskId].tCurrItem, gTasks[taskId].tIsScrolled);
    gTasks[taskId].func = Task_HandleMainMenuInput;
}

static bool8 HandleMainMenuInput(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (gPaletteFade.active)
      return FALSE;

    UpdateBorderPulse(sBorderPulseTimer++);

    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        IsWirelessAdapterConnected();   // why bother calling this here? debug? Task_HandleMainMenuAPressed will check too
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 0x10, RGB_BLACK);
        gTasks[taskId].func = Task_HandleMainMenuAPressed;
    }
    else if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 0x10, RGB_WHITEALPHA);
        SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(0, DISPLAY_WIDTH));
        SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(0, DISPLAY_HEIGHT));
        gTasks[taskId].func = Task_HandleMainMenuBPressed;
    }
    else if ((JOY_NEW(DPAD_UP)) && tCurrItem > 0)   
    {
        sBorderPulseTimer = 0; //Reset border timer when menu selection changed
        if (tMenuType == HAS_MYSTERY_EVENTS && tIsScrolled == TRUE && tCurrItem == 1)
        {
            ChangeBgY(0, 0x2000, BG_COORD_SUB);
            ChangeBgY(1, 0x2000, BG_COORD_SUB);
            gTasks[tScrollArrowTaskId].tArrowTaskIsScrolled = tIsScrolled = FALSE;
        }
        tCurrItem--;
        sCurrItemAndOptionMenuCheck = tCurrItem;
        return TRUE;
    }
    else if ((JOY_NEW(DPAD_DOWN)) && tCurrItem < tItemCount - 1)
    {
        sBorderPulseTimer = 0; //Reset border pulse timer when menu selection changed
        if (tMenuType == HAS_MYSTERY_EVENTS && tCurrItem == 3 && tIsScrolled == FALSE)
        {
            ChangeBgY(0, 0x2000, BG_COORD_ADD);
            ChangeBgY(1, 0x2000, BG_COORD_ADD);
            gTasks[tScrollArrowTaskId].tArrowTaskIsScrolled = tIsScrolled = TRUE;
        }
        tCurrItem++;
        sCurrItemAndOptionMenuCheck = tCurrItem;
        return TRUE;
    }
    return FALSE;
}

static void Task_HandleMainMenuInput(u8 taskId)
{
    if (HandleMainMenuInput(taskId))
        gTasks[taskId].func = Task_HighlightSelectedMainMenuItem;
}

static void Task_HandleMainMenuAPressed(u8 taskId)
{
    bool8 wirelessAdapterConnected;
    u8 action;

    if (!gPaletteFade.active)
    {
        if (gTasks[taskId].tMenuType == HAS_MYSTERY_EVENTS)
            RemoveScrollIndicatorArrowPair(gTasks[taskId].tScrollArrowTaskId);
        ClearStdWindowAndFrame(0, TRUE);
        ClearStdWindowAndFrame(1, TRUE);
        ClearStdWindowAndFrame(2, TRUE);
        ClearStdWindowAndFrame(3, TRUE);
        ClearStdWindowAndFrame(4, TRUE);
        ClearStdWindowAndFrame(5, TRUE);
        ClearStdWindowAndFrame(6, TRUE);
        ClearStdWindowAndFrame(7, TRUE);
        wirelessAdapterConnected = IsWirelessAdapterConnected();
        switch (gTasks[taskId].tMenuType)
        {
        case HAS_NO_SAVED_GAME:
        default:
            switch (gTasks[taskId].tCurrItem)
            {
            case 0:
            default:
                action = ACTION_NEW_GAME;
                break;
            case 1:
                action = ACTION_OPTION;
                break;
            }
            break;
        case HAS_SAVED_GAME:
            switch (gTasks[taskId].tCurrItem)
            {
            case 0:
            default:
                action = ACTION_CONTINUE;
                break;
            case 1:
                action = ACTION_NEW_GAME;
                break;
            case 2:
                action = ACTION_OPTION;
                break;
            }
            break;
        case HAS_MYSTERY_GIFT:
            switch (gTasks[taskId].tCurrItem)
            {
            case 0:
            default:
                action = ACTION_CONTINUE;
                break;
            case 1:
                action = ACTION_NEW_GAME;
                break;
            case 2:
                action = ACTION_MYSTERY_GIFT;
                if (!wirelessAdapterConnected)
                {
                    action = ACTION_INVALID;
                    gTasks[taskId].tMenuType = HAS_NO_SAVED_GAME;
                }
                break;
            case 3:
                action = ACTION_OPTION;
                break;
            }
            break;
        case HAS_MYSTERY_EVENTS:
            switch (gTasks[taskId].tCurrItem)
            {
            case 0:
            default:
                action = ACTION_CONTINUE;
                break;
            case 1:
                action = ACTION_NEW_GAME;
                break;
            case 2:
                if (gTasks[taskId].tWirelessAdapterConnected)
                {
                    action = ACTION_MYSTERY_GIFT;
                    if (!wirelessAdapterConnected)
                    {
                        action = ACTION_INVALID;
                        gTasks[taskId].tMenuType = HAS_NO_SAVED_GAME;
                    }
                }
                else if (wirelessAdapterConnected)
                {
                    action = ACTION_INVALID;
                    gTasks[taskId].tMenuType = HAS_SAVED_GAME;
                }
                else
                {
                    action = ACTION_EREADER;
                }
                break;
            case 3:
                if (wirelessAdapterConnected)
                {
                    action = ACTION_INVALID;
                    gTasks[taskId].tMenuType = HAS_MYSTERY_GIFT;
                }
                else
                {
                    action = ACTION_MYSTERY_EVENTS;
                }
                break;
            case 4:
                action = ACTION_OPTION;
                break;
            }
            break;
        }
        ChangeBgY(0, 0, BG_COORD_SET);
        ChangeBgY(1, 0, BG_COORD_SET);
        switch (action)
        {
        case ACTION_NEW_GAME:
        default:
            if (IS_FRLG)
            {
                DestroyTask(taskId);
                FreeAllWindowBuffers();
                if (action != ACTION_OPTION)
                    sCurrItemAndOptionMenuCheck = 0;
                else
                    sCurrItemAndOptionMenuCheck |= OPTION_MENU_FLAG;  // entering the options menu
                StartNewGameSceneFrlg();
                return;
            }

            gPlttBufferUnfaded[0] = RGB_BLACK;
            gPlttBufferFaded[0] = RGB_BLACK;
            gTasks[taskId].func = Task_NewGameBirchSpeech_Init;
            break;
        case ACTION_CONTINUE:
            gPlttBufferUnfaded[0] = RGB_BLACK;
            gPlttBufferFaded[0] = RGB_BLACK;
            SetMainCallback2(CB2_ContinueSavedGame);
            DestroyTask(taskId);
            break;
        case ACTION_OPTION:
            gMain.savedCallback = CB2_ReinitMainMenu;
            SetMainCallback2(CB2_InitOptionMenu);
            DestroyTask(taskId);
            break;
        case ACTION_MYSTERY_GIFT:
            SetMainCallback2(CB2_InitMysteryGift);
            DestroyTask(taskId);
            break;
        case ACTION_MYSTERY_EVENTS:
            SetMainCallback2(CB2_InitMysteryEventMenu);
            DestroyTask(taskId);
            break;
        case ACTION_EREADER:
            SetMainCallback2(CB2_InitEReader);
            DestroyTask(taskId);
            break;
        case ACTION_INVALID:
            gTasks[taskId].tCurrItem = 0;
            gTasks[taskId].func = Task_DisplayMainMenuInvalidActionError;
            gPlttBufferUnfaded[BG_PLTT_ID(15) + 1] = RGB_WHITE;
            gPlttBufferFaded[BG_PLTT_ID(15) + 1] = RGB_WHITE;
            SetGpuReg(REG_OFFSET_BG2HOFS, 0);
            SetGpuReg(REG_OFFSET_BG2VOFS, 0);
            SetGpuReg(REG_OFFSET_BG1HOFS, 0);
            SetGpuReg(REG_OFFSET_BG1VOFS, 0);
            SetGpuReg(REG_OFFSET_BG0HOFS, 0);
            SetGpuReg(REG_OFFSET_BG0VOFS, 0);
            BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
            return;
        }
        FreeAllWindowBuffers();
        if (action != ACTION_OPTION)
            sCurrItemAndOptionMenuCheck = 0;
        else
            sCurrItemAndOptionMenuCheck |= OPTION_MENU_FLAG;  // entering the options menu
    }
}

static void Task_HandleMainMenuBPressed(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        if (gTasks[taskId].tMenuType == HAS_MYSTERY_EVENTS)
            RemoveScrollIndicatorArrowPair(gTasks[taskId].tScrollArrowTaskId);
        sCurrItemAndOptionMenuCheck = 0;
        FreeAllWindowBuffers();
        SetMainCallback2(CB2_InitTitleScreen);
        DestroyTask(taskId);
    }
}

static void Task_DisplayMainMenuInvalidActionError(u8 taskId)
{
    switch (gTasks[taskId].tCurrItem)
    {
    case 0:
        FillBgTilemapBufferRect_Palette0(0, 0, 0, 0, DISPLAY_TILE_WIDTH, DISPLAY_TILE_HEIGHT);
        switch (gTasks[taskId].tMenuType)
        {
        case 0:
            CreateMainMenuErrorWindow(gText_WirelessNotConnected);
            break;
        case 1:
            CreateMainMenuErrorWindow(gText_MysteryGiftCantUse);
            break;
        case 2:
            CreateMainMenuErrorWindow(gText_MysteryEventsCantUse);
            break;
        }
        gTasks[taskId].tCurrItem++;
        break;
    case 1:
        if (!gPaletteFade.active)
            gTasks[taskId].tCurrItem++;
        break;
    case 2:
        RunTextPrinters();
        if (!IsTextPrinterActiveOnWindow(7))
            gTasks[taskId].tCurrItem++;
        break;
    case 3:
        if (JOY_NEW(A_BUTTON | B_BUTTON))
        {
            PlaySE(SE_SELECT);
            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
            gTasks[taskId].func = Task_HandleMainMenuBPressed;
        }
    }
}

#undef tMenuType
#undef tCurrItem
#undef tItemCount
#undef tScrollArrowTaskId
#undef tIsScrolled
#undef tWirelessAdapterConnected

#undef tArrowTaskIsScrolled

static void HighlightSelectedMainMenuItem(enum PartyMenuType menuType, u8 selectedMenuItem, s16 isScrolled)
{
    SetGpuReg(REG_OFFSET_WIN0H, MENU_WIN_HCOORDS);

    switch (menuType)
    {
    case HAS_NO_SAVED_GAME:
    default:
        switch (selectedMenuItem)
        {
        case 0:
        default:
          SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(0));
          break;
        case 1:
          SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(1));
          break;
       }
        DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[0], MAIN_MENU_BORDER_TILE, (selectedMenuItem == 0) ? 3 : 2);
        DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[1], MAIN_MENU_BORDER_TILE, (selectedMenuItem == 1) ? 3 : 2);
    break;
    case HAS_SAVED_GAME:
        switch (selectedMenuItem)
        {
        case 0:
        default:
            SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(2));
            break;
        case 1:
            SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(3));
            break;
        case 2:
            SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(4));
            break;
        }
         DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[2], MAIN_MENU_BORDER_TILE, (selectedMenuItem == 0) ? 3 : 2);
         DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[3], MAIN_MENU_BORDER_TILE, (selectedMenuItem == 1) ? 3 : 2);
         DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[4], MAIN_MENU_BORDER_TILE, (selectedMenuItem == 2) ? 3 : 2);
        break;
    case HAS_MYSTERY_GIFT:
        switch (selectedMenuItem)
        {
        case 0:
        default:
            SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(2));
            break;
        case 1:
            SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(3));
            break;
        case 2:
            SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(4));
            break;
        case 3:
            SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(5));
            break;
        }
         DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[2], MAIN_MENU_BORDER_TILE, (selectedMenuItem == 0) ? 3 : 2);
         DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[3], MAIN_MENU_BORDER_TILE, (selectedMenuItem == 1) ? 3 : 2);
         DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[4], MAIN_MENU_BORDER_TILE, (selectedMenuItem == 2) ? 3 : 2);
         DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[5], MAIN_MENU_BORDER_TILE, (selectedMenuItem == 3) ? 3 : 2);
        break;
    case HAS_MYSTERY_EVENTS:
        switch (selectedMenuItem)
        {
        case 0:
        default:
            SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(2));
            break;
        case 1:
            if (isScrolled)
                SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(3) - MENU_SCROLL_SHIFT);
            else
                SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(3));
            break;
        case 2:
            if (isScrolled)
                SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(4) - MENU_SCROLL_SHIFT);
            else
                SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(4));
            break;
        case 3:
            if (isScrolled)
                SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(5) - MENU_SCROLL_SHIFT);
            else
                SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(5));
            break;
        case 4:
            SetGpuReg(REG_OFFSET_WIN0V, MENU_WIN_VCOORDS(6) - MENU_SCROLL_SHIFT);
            break;
        }
         DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[2], MAIN_MENU_BORDER_TILE, (selectedMenuItem == 0) ? 3 : 2);
         DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[3], MAIN_MENU_BORDER_TILE, (selectedMenuItem == 1) ? 3 : 2);
         DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[4], MAIN_MENU_BORDER_TILE, (selectedMenuItem == 2) ? 3 : 2);
         DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[5], MAIN_MENU_BORDER_TILE, (selectedMenuItem == 3) ? 3 : 2);
         DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[6], MAIN_MENU_BORDER_TILE, (selectedMenuItem == 4) ? 3 : 2);
        break;
    }
    ScheduleBgCopyTilemapToVram(0); //redraw palette once menu option unselected
}

#define tPlayerSpriteId data[2]
#define tBG1HOFS data[4]
#define tIsDoneFadingSprites data[5]
#define tPlayerGender data[6]
#define tTimer data[7]
#define tBirchSpriteId data[8]
#define tLotadSpriteId data[9]
#define tBrendanSpriteId data[10]
#define tMaySpriteId data[11]
#define tRivalSpriteId data[12]
#define tLucasRunSpriteId data[13]
#define tDawnRunSpriteId data[14]

// Where the gender selection running sprites are centered (64x128 each).
#define GENDER_RUN_DAWN_X  68
#define GENDER_RUN_LUCAS_X 172
#define GENDER_RUN_Y       64
#define GENDER_RUN_CENTER_X 120

#define GENDER_SLIDE_FRAMES 30 // ~0.5 seconds
#define GENDER_FADE_FRAMES  32 // ~0.5 seconds (16 blend steps, one every 2 frames)

// The top gradient uses tilemap rows 0-3 with palette bank 1, tiles 1-4 (colors increasing),
// followed by solid flat color on rows 4+.
// The bottom gradient mirrors this but reversed and twice as tall (8 rows):
//   Rows 12-15: 4-step descending gradient (palette bank 2, tiles 4->3->2->1)
//   Rows 16-19: solid last color (palette bank 2, tile 1) matching how the top
//               transitions to flat after its 4 gradient rows.
#define BOTTOM_GRAD_PAL_BANK   3
#define BOTTOM_GRAD_START_ROW  12
#define BOTTOM_GRAD_NUM_ROWS   4

static void NewGameBirchSpeech_SetupBottomGradient(void)
{
    u16 reversedPal[16];
    u16 *tilemapBase;
    u8 row, col;

    // Build a reversed copy of sBirchSpeechBgGradientPal into palette bank 2.
    // Colors 1-7 are reversed so tile 1 = darkest (the "last" color at the very
    // bottom) and tile 4 = lightest (the first step of the gradient from above).
    reversedPal[0] = sBirchSpeechBgGradientPal[0];
    reversedPal[1] = sBirchSpeechBgGradientPal[7];
    reversedPal[2] = sBirchSpeechBgGradientPal[6];
    reversedPal[3] = sBirchSpeechBgGradientPal[5];
    reversedPal[4] = sBirchSpeechBgGradientPal[4];
    reversedPal[5] = sBirchSpeechBgGradientPal[3];
    reversedPal[6] = sBirchSpeechBgGradientPal[2];
    reversedPal[7] = sBirchSpeechBgGradientPal[1];
    reversedPal[8]  = 0;
    reversedPal[9]  = 0;
    reversedPal[10] = 0;
    reversedPal[11] = 0;
    reversedPal[12] = 0;
    reversedPal[13] = 0;
    reversedPal[14] = 0;
    reversedPal[15] = 0;
    LoadPalette(reversedPal, BG_PLTT_ID(BOTTOM_GRAD_PAL_BANK), PLTT_SIZE_4BPP);

    tilemapBase = (u16 *)BG_SCREEN_ADDR(7);

    // Rows 12-15: descending gradient steps, tile 1 up to tile 4.
    for (row = 0; row < BOTTOM_GRAD_NUM_ROWS; row++)
    {
        u16 tileIndex = row + 1; // 1, 2, 3, 4
        u16 entry = (BOTTOM_GRAD_PAL_BANK << 12) | tileIndex;
        for (col = 0; col < 32; col++)
            tilemapBase[(BOTTOM_GRAD_START_ROW + row) * 32 + col] = entry;
    }

    // Rows 16-19: solid last color (tile 4), mirroring how the top
    // gradient's flat region uses a single color after its 4 stepped rows.
    for (row = 0; row < BOTTOM_GRAD_NUM_ROWS; row++)
    {
        u16 entry = (BOTTOM_GRAD_PAL_BANK << 12) | BOTTOM_GRAD_NUM_ROWS;
        for (col = 0; col < 32; col++)
            tilemapBase[(BOTTOM_GRAD_START_ROW + BOTTOM_GRAD_NUM_ROWS + row) * 32 + col] = entry;
    }
}

#undef BOTTOM_GRAD_PAL_BANK
#undef BOTTOM_GRAD_START_ROW
#undef BOTTOM_GRAD_NUM_ROWS

static void Task_NewGameBirchSpeech_Init(u8 taskId)
{
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    InitBgFromTemplate(&sBirchBgTemplate);
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WININ, 0);
    SetGpuReg(REG_OFFSET_WINOUT, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);

    DecompressDataWithHeaderVram(sBirchSpeechShadowGfx, (void *)VRAM);
    DecompressDataWithHeaderVram(sBirchSpeechBgMap, (void *)(BG_SCREEN_ADDR(7)));
    // Disable palette transfer to hardware so that VBlank cannot flush real
    // colors to the screen while we load palettes. We zero gPlttBufferFaded
    // afterward to keep the screen black until the fade-in begins.
    gPaletteFade.bufferTransferDisabled = TRUE;
    LoadPalette(sBirchSpeechBgPals, BG_PLTT_ID(0), 2 * PLTT_SIZE_4BPP);
    LoadPalette(&sBirchSpeechBgGradientPal[1], BG_PLTT_ID(0) + 1, PLTT_SIZEOF(8));
    NewGameBirchSpeech_SetupBottomGradient();
    ScanlineEffect_Stop();
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetAllPicSprites();
    AddBirchSpeechObjects(taskId);
    {
        u8 spriteId = gTasks[taskId].tBirchSpriteId;
        gSprites[spriteId].x = 136;
        gSprites[spriteId].y = 60;
        gSprites[spriteId].invisible = FALSE;
        gSprites[spriteId].oam.objMode = ST_OAM_OBJ_NORMAL;
    }
    // Real colors are in gPlttBufferUnfaded. Keep gPlttBufferFaded all-black
    // so the screen stays dark until the fade-in. The textbox palette loaded
    // in ShowHelloThere will write into both buffers and become visible.
    CpuFill16(RGB_BLACK, gPlttBufferFaded, PLTT_SIZE);
    gPaletteFade.bufferTransferDisabled = FALSE;
    gTasks[taskId].tBG1HOFS = 0;
    gTasks[taskId].func = Task_NewGameBirchSpeech_ShowHelloThere;
    gTasks[taskId].tPlayerSpriteId = SPRITE_NONE;
    gTasks[taskId].data[3] = 0xFF;
    gTasks[taskId].tTimer = 0;
    PlayBGM(MUS_DP_ROWAN);
    ShowBg(0);
    ShowBg(1);
}

static void Task_NewGameBirchSpeech_ShowHelloThere(u8 taskId)
{
    InitWindows(sNewGameBirchSpeechTextWindows);
    //LoadMainMenuWindowFrameTiles(0, 0xF3);
    LoadMessageBoxGfx(0, BIRCH_DLG_BASE_TILE_NUM, BG_PLTT_ID(15));
    DrawDialogFrameWithCustomTile(0, TRUE, BIRCH_DLG_BASE_TILE_NUM);
    PutWindowTilemap(0);
    CopyWindowToVram(0, COPYWIN_GFX);
    NewGameBirchSpeech_ClearWindow(0);
    StringExpandPlaceholders(gStringVar4, gText_Birch_HelloThere);
    AddTextPrinterForMessage(TRUE);
    gTasks[taskId].func = Task_NewGameBirchSpeech_WaitForHelloThere;
}

static void Task_NewGameBirchSpeech_WaitForHelloThere(u8 taskId)
{
    if (!RunTextPrintersAndIsPrinter0Active())
    {
        // Clear the window interior and the border tiles drawn outside it.
        // Window 0: tilemapLeft=2, tilemapTop=15, width=27, height=4.
        // The border extends 2 left, 1 up, 1 right, 1 down beyond the window.
        FillBgTilemapBufferRect(0, 0, 0, 14, 30, 6, 0);
        CopyBgTilemapBufferToVram(0);
        FreeAllWindowBuffers();
        UnsetBgTilemapBuffer(0);
        BeginNormalPaletteFade(PALETTES_ALL, 16, 16, 0, RGB_BLACK);
        gTasks[taskId].func = Task_NewGameBirchSpeech_WaitToShowBirch;
    }
}

static void Task_NewGameBirchSpeech_WaitToShowBirch(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        gTasks[taskId].tIsDoneFadingSprites = TRUE;
        gTasks[taskId].tTimer = 60;
        gTasks[taskId].func = Task_NewGameBirchSpeech_WaitForSpriteFadeInWelcome;
    }
}

static void Task_NewGameBirchSpeech_WaitForSpriteFadeInWelcome(u8 taskId)
{
    if (gTasks[taskId].tIsDoneFadingSprites)
    {
        gSprites[gTasks[taskId].tBirchSpriteId].oam.objMode = ST_OAM_OBJ_NORMAL;
        if (gTasks[taskId].tTimer)
        {
            gTasks[taskId].tTimer--;
        }
        else
        {
            InitWindows(sNewGameBirchSpeechTextWindows);
            LoadMainMenuWindowFrameTiles(0, 0xF3);
            LoadMessageBoxGfx(0, BIRCH_DLG_BASE_TILE_NUM, BG_PLTT_ID(15));
            DrawDialogFrameWithCustomTile(0, TRUE, BIRCH_DLG_BASE_TILE_NUM);
            PutWindowTilemap(0);
            CopyWindowToVram(0, COPYWIN_GFX);
            NewGameBirchSpeech_ClearWindow(0);
            StringExpandPlaceholders(gStringVar4, gText_Birch_Welcome);
            AddTextPrinterForMessage(TRUE);
            gTasks[taskId].func = Task_NewGameBirchSpeech_ThisIsAPokemon;
        }
    }
}

static void Task_NewGameBirchSpeech_ThisIsAPokemon(u8 taskId)
{
    if (!gPaletteFade.active && !RunTextPrintersAndIsPrinter0Active())
    {
        gTasks[taskId].func = Task_NewGameBirchSpeech_MainSpeech;
        StringExpandPlaceholders(gStringVar4, gText_ThisIsAPokemon);
        AddTextPrinterWithCallbackForMessage(TRUE, NewGameBirchSpeech_WaitForThisIsPokemonText);
        sBirchSpeechMainTaskId = taskId;
    }
}

static void Task_NewGameBirchSpeech_MainSpeech(u8 taskId)
{
    if (!RunTextPrintersAndIsPrinter0Active())
    {
        StringExpandPlaceholders(gStringVar4, gText_Birch_MainSpeech);
        AddTextPrinterForMessage(TRUE);
        gTasks[taskId].func = Task_NewGameBirchSpeech_HideBoxAndFadeBuneary;
    }
}

#define tState data[0]

static void Task_NewGameBirchSpeechSub_InitPokeBall(u8 taskId)
{
    u8 spriteId = gTasks[sBirchSpeechMainTaskId].tLotadSpriteId;

    gSprites[spriteId].x = 100;
    gSprites[spriteId].y = 90;
    gSprites[spriteId].invisible = FALSE;
    gSprites[spriteId].data[0] = 0;

    CreatePokeballSpriteToReleaseMon(spriteId, gSprites[spriteId].oam.paletteNum, 112, 58, 0, 0, 32, PALETTES_BG, SPECIES_BUNEARY);
    // FODO: Play buneary sound
    gTasks[taskId].func = Task_NewGameBirchSpeechSub_WaitForLotad;
    gTasks[sBirchSpeechMainTaskId].tTimer = 0;
}

static void Task_NewGameBirchSpeechSub_WaitForLotad(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    struct Sprite *sprite = &gSprites[gTasks[sBirchSpeechMainTaskId].tLotadSpriteId];

    switch (tState)
    {
    case 0:
        if (sprite->callback != SpriteCallbackDummy)
            return;
        sprite->oam.affineMode = ST_OAM_AFFINE_OFF;
        break;
    case 1:
        if (gTasks[sBirchSpeechMainTaskId].tTimer >= 96)
        {
            DestroyTask(taskId);
            if (gTasks[sBirchSpeechMainTaskId].tTimer < 0x4000)
                gTasks[sBirchSpeechMainTaskId].tTimer++;
        }
        return;
    }
    tState++;
    if (gTasks[sBirchSpeechMainTaskId].tTimer < 0x4000)
        gTasks[sBirchSpeechMainTaskId].tTimer++;
}

#undef tState

static void Task_NewGameBirchSpeech_HideBoxAndFadeBuneary(u8 taskId)
{
    if (!RunTextPrintersAndIsPrinter0Active())
    {
        // Clear the message box and its border from VRAM immediately.
        FillBgTilemapBufferRect(0, 0, 0, 14, 30, 6, 0);
        CopyBgTilemapBufferToVram(0);
        // Store the palette bit and starting coeff in spare task data fields.
        // data[3] = OBJ palette bitmask (upper 16 bits, so shift by 16 + paletteNum)
        // data[1] = current blend coeff (0 = no blend, 16 = fully blended to target)
        // data[4] = delay timer (step every 2 frames for the "twice as slow" feel)
        gTasks[taskId].data[1] = 0;  // coeff starts at 0
        gTasks[taskId].data[4] = 0;  // delay timer
        gTasks[taskId].func = Task_NewGameBirchSpeech_WaitForBunearyFadeOut;
    }
}

static void Task_NewGameBirchSpeech_WaitForBunearyFadeOut(u8 taskId)
{
    u8 lotadSpriteId = gTasks[taskId].tLotadSpriteId;
    u32 bunearyPalBit = 1 << (16 + gSprites[lotadSpriteId].oam.paletteNum);
    s16 coeff = gTasks[taskId].data[1];

    if (coeff > 16)
    {
        // Fade complete — hide sprite, restore palette, start 1-second delay.
        gSprites[lotadSpriteId].invisible = TRUE;
        BlendPalettes(bunearyPalBit, 0, 0);
        gTasks[taskId].tTimer = 60;
        gTasks[taskId].func = Task_NewGameBirchSpeech_WaitAfterBunearyFade;
        return;
    }

    // Step every 2 frames (delay=1).
    if (gTasks[taskId].data[4])
    {
        gTasks[taskId].data[4] = 0;
    }
    else
    {
        gTasks[taskId].data[4] = 1;
        BlendPalettes(bunearyPalBit, coeff, sBirchSpeechBgPals[0][5]);
        gTasks[taskId].data[1]++;
    }
}

static void Task_NewGameBirchSpeech_WaitAfterBunearyFade(u8 taskId)
{
    if (gTasks[taskId].tTimer)
    {
        gTasks[taskId].tTimer--;
    }
    else
    {
        // Restore the dialogue window so AndYouAre can print into it.
        DrawDialogFrameWithCustomTile(0, TRUE, BIRCH_DLG_BASE_TILE_NUM);
        PutWindowTilemap(0);
        CopyWindowToVram(0, COPYWIN_GFX);
        gTasks[taskId].func = Task_NewGameBirchSpeech_AndYouAre;
    }
}

static void Task_NewGameBirchSpeech_AndYouAre(u8 taskId)
{
    if (!RunTextPrintersAndIsPrinter0Active())
    {
        sStartedPokeBallTask = FALSE;
        StringExpandPlaceholders(gStringVar4, gText_Birch_AndYouAre);
        AddTextPrinterForMessage(TRUE);
        gTasks[taskId].func = Task_NewGameBirchSpeech_StartBirchLotadPlatformFade;
    }
}

static void Task_NewGameBirchSpeech_StartBirchLotadPlatformFade(u8 taskId)
{
    if (!RunTextPrintersAndIsPrinter0Active())
    {
        gSprites[gTasks[taskId].tBirchSpriteId].oam.objMode = ST_OAM_OBJ_BLEND;
        gSprites[gTasks[taskId].tLotadSpriteId].oam.objMode = ST_OAM_OBJ_BLEND;
        NewGameBirchSpeech_StartFadeOutTarget1InTarget2(taskId, 2);
        NewGameBirchSpeech_StartFadePlatformIn(taskId, 1);
        gTasks[taskId].tTimer = 64;
        gTasks[taskId].func = Task_NewGameBirchSpeech_SlidePlatformAway;
    }
}

static void Task_NewGameBirchSpeech_SlidePlatformAway(u8 taskId)
{
    if (gTasks[taskId].tBG1HOFS > -60)
    {
        gTasks[taskId].tBG1HOFS -= 2;
        SetGpuReg(REG_OFFSET_BG1HOFS, gTasks[taskId].tBG1HOFS);
    }
    else
    {
        gTasks[taskId].tBG1HOFS = -60;
        gTasks[taskId].func = Task_NewGameBirchSpeech_StartPlayerFadeIn;
    }
}

static void Task_NewGameBirchSpeech_StartPlayerFadeIn(u8 taskId)
{
    if (gTasks[taskId].tIsDoneFadingSprites)
    {
        gSprites[gTasks[taskId].tBirchSpriteId].invisible = TRUE;
        gSprites[gTasks[taskId].tLotadSpriteId].invisible = TRUE;
        if (gTasks[taskId].tTimer)
        {
            gTasks[taskId].tTimer--;
        }
        else
        {
            gTasks[taskId].tPlayerSpriteId = gTasks[taskId].tBrendanSpriteId;
            gTasks[taskId].tPlayerGender = MALE;
            Task_NewGameBirchSpeech_StartGenderFadeIn(taskId);
        }
    }
}

// Staged entrance used both when the runners first appear and after "NO" on
// the gender confirmation: textbox hidden, Lucas fades in, then Dawn fades in,
// then the textbox comes back for "Are you a boy? Or are you a girl?".
//
// Fading uses a semi-transparent OBJ with no 1st blend target, so only the
// runner being faded is affected. Register writes here land immediately while
// OAM changes land a frame later, so mode switches are staggered by a frame to
// avoid one-frame pops.
static void Task_NewGameBirchSpeech_StartGenderFadeIn(u8 taskId)
{
    u8 lucasRunId = gTasks[taskId].tLucasRunSpriteId;

    // Every entry into the selection starts with Lucas (male) focused, even
    // if Dawn was picked before backing out of a confirmation.
    gTasks[taskId].tPlayerGender = MALE;

    HideBg(0);
    NewGameBirchSpeech_ClearWindow(0);
    NewGameBirchSpeech_ShowGenderSprites(taskId);
    gSprites[gTasks[taskId].tDawnRunSpriteId].invisible = TRUE;
    gSprites[lucasRunId].oam.objMode = ST_OAM_OBJ_BLEND;
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BD);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 16));
    SetGpuReg(REG_OFFSET_BLDY, 0);
    gTasks[taskId].tTimer = 0;
    gTasks[taskId].func = Task_NewGameBirchSpeech_FadeInLucas;
}

static void Task_NewGameBirchSpeech_FadeInLucas(u8 taskId)
{
    s16 step;

    gTasks[taskId].tTimer++;
    step = (gTasks[taskId].tTimer * 16) / GENDER_FADE_FRAMES;
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(step, 16 - step));
    if (gTasks[taskId].tTimer >= GENDER_FADE_FRAMES)
    {
        // Fully opaque now, so switching back to normal mode looks identical.
        gSprites[gTasks[taskId].tLucasRunSpriteId].oam.objMode = ST_OAM_OBJ_NORMAL;
        gTasks[taskId].tTimer = 0;
        gTasks[taskId].func = Task_NewGameBirchSpeech_FadeInDawn;
    }
}

static void Task_NewGameBirchSpeech_FadeInDawn(u8 taskId)
{
    u8 dawnRunId = gTasks[taskId].tDawnRunSpriteId;
    s16 step;

    if (gTasks[taskId].tTimer == 0)
    {
        // Lucas is back in normal mode by now, so the blend can be reset.
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 16));
        gSprites[dawnRunId].oam.objMode = ST_OAM_OBJ_BLEND;
        gSprites[dawnRunId].invisible = FALSE;
        gTasks[taskId].tTimer++;
        return;
    }

    step = (gTasks[taskId].tTimer * 16) / GENDER_FADE_FRAMES;
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(step, 16 - step));
    if (gTasks[taskId].tTimer >= GENDER_FADE_FRAMES)
    {
        gSprites[dawnRunId].oam.objMode = ST_OAM_OBJ_NORMAL;
        gTasks[taskId].func = Task_NewGameBirchSpeech_ShowGenderTextbox;
    }
    gTasks[taskId].tTimer++;
}

static void Task_NewGameBirchSpeech_ShowGenderTextbox(u8 taskId)
{
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    DrawDialogFrameWithCustomTile(0, TRUE, BIRCH_DLG_BASE_TILE_NUM);
    ShowBg(0);
    gTasks[taskId].func = Task_NewGameBirchSpeech_BoyOrGirl;
}

static void Task_NewGameBirchSpeech_BoyOrGirl(u8 taskId)
{
    // Also reached from "No" on the name confirmation, where only the chosen
    // trainer pic is on screen, so (re)show both runners in their idle pose.
    NewGameBirchSpeech_ShowGenderSprites(taskId);
    NewGameBirchSpeech_ClearWindow(0);
    StringExpandPlaceholders(gStringVar4, gText_Birch_BoyOrGirl);
    AddTextPrinterForMessage(TRUE);
    gTasks[taskId].func = Task_NewGameBirchSpeech_WaitToShowGenderMenu;
}

static void Task_NewGameBirchSpeech_WaitToShowGenderMenu(u8 taskId)
{
    if (!RunTextPrintersAndIsPrinter0Active())
        gTasks[taskId].func = Task_NewGameBirchSpeech_WaitForGenderContinue;
}

// Both runners stay on their first frame at full color until the player
// continues the dialogue; only then is the D-Pad selection unlocked.
static void Task_NewGameBirchSpeech_WaitForGenderContinue(u8 taskId)
{
    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        NewGameBirchSpeech_UpdateGenderHighlight(taskId);
        gTasks[taskId].func = Task_NewGameBirchSpeech_ChooseGender;
    }
}

// DPPt-style selection: Dawn (left) and Lucas (right) are both on screen. The
// focused one runs in place, the other holds its frame semi-transparent, and
// the D-Pad moves focus.
static void Task_NewGameBirchSpeech_ChooseGender(u8 taskId)
{
    u8 lucasRunId = gTasks[taskId].tLucasRunSpriteId;
    u8 dawnRunId = gTasks[taskId].tDawnRunSpriteId;

    if (JOY_NEW(A_BUTTON))
    {
        u8 selectedRunId;

        PlaySE(SE_SELECT);
        gSaveBlock2Ptr->playerGender = gTasks[taskId].tPlayerGender;
        if (gTasks[taskId].tPlayerGender == MALE)
        {
            gTasks[taskId].tPlayerSpriteId = gTasks[taskId].tBrendanSpriteId;
            gSprites[dawnRunId].invisible = TRUE;
            selectedRunId = lucasRunId;
        }
        else
        {
            gTasks[taskId].tPlayerSpriteId = gTasks[taskId].tMaySpriteId;
            gSprites[lucasRunId].invisible = TRUE;
            selectedRunId = dawnRunId;
        }
        gSprites[selectedRunId].oam.objMode = ST_OAM_OBJ_NORMAL;
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        // Freeze the selected runner on whatever frame it is showing.
        if (gSprites[selectedRunId].animNum == GENDER_RUN_ANIM_RUN)
            sGenderRunFrozenFrame = gSprites[selectedRunId].animCmdIndex % GENDER_RUN_FRAMES;
        else
            sGenderRunFrozenFrame = 0;
        NewGameBirchSpeech_FreezeGenderRunFrame(selectedRunId, sGenderRunFrozenFrame);
        gTasks[taskId].tTimer = 0;
        gTasks[taskId].func = Task_NewGameBirchSpeech_SlideGenderToCenter;
    }
    else if (JOY_NEW(DPAD_LEFT) && gTasks[taskId].tPlayerGender == MALE)
    {
        PlaySE(SE_SELECT);
        gTasks[taskId].tPlayerGender = FEMALE;
        NewGameBirchSpeech_UpdateGenderHighlight(taskId);
    }
    else if (JOY_NEW(DPAD_RIGHT) && gTasks[taskId].tPlayerGender != MALE)
    {
        PlaySE(SE_SELECT);
        gTasks[taskId].tPlayerGender = MALE;
        NewGameBirchSpeech_UpdateGenderHighlight(taskId);
    }
}

// Moves the selected runner to the middle of the screen while the
// "Are you a boy?" text stays in the textbox.
static void Task_NewGameBirchSpeech_SlideGenderToCenter(u8 taskId)
{
    u8 spriteId;
    s16 startX;

    if (gTasks[taskId].tPlayerGender == MALE)
    {
        spriteId = gTasks[taskId].tLucasRunSpriteId;
        startX = GENDER_RUN_LUCAS_X;
    }
    else
    {
        spriteId = gTasks[taskId].tDawnRunSpriteId;
        startX = GENDER_RUN_DAWN_X;
    }

    gTasks[taskId].tTimer++;
    gSprites[spriteId].x = startX + ((GENDER_RUN_CENTER_X - startX) * gTasks[taskId].tTimer) / GENDER_SLIDE_FRAMES;
    if (gTasks[taskId].tTimer >= GENDER_SLIDE_FRAMES)
        gTasks[taskId].func = Task_NewGameBirchSpeech_ConfirmGender;
}

static void Task_NewGameBirchSpeech_ConfirmGender(u8 taskId)
{
    NewGameBirchSpeech_ClearWindow(0);
    if (gTasks[taskId].tPlayerGender == MALE)
        StringExpandPlaceholders(gStringVar4, gText_Birch_SoYoureABoy);
    else
        StringExpandPlaceholders(gStringVar4, gText_Birch_SoYoureAGirl);
    AddTextPrinterForMessage(TRUE);
    gTasks[taskId].func = Task_NewGameBirchSpeech_CreateGenderYesNo;
}

static void Task_NewGameBirchSpeech_CreateGenderYesNo(u8 taskId)
{
    if (!RunTextPrintersAndIsPrinter0Active())
    {
        NewGameBirchSpeech_CreateTopLeftYesNo();
        gTasks[taskId].func = Task_NewGameBirchSpeech_ProcessGenderYesNo;
    }
}

// YES/NO box in the top left, GENDER_YESNO_OFFSET pixels from the corner.
// Used for both the gender and the player name confirmations.
static void NewGameBirchSpeech_CreateTopLeftYesNo(void)
{
    // Frame at tile (0,0) of the YES/NO layer, then scroll the layer so the
    // frame's corner lands GENDER_YESNO_OFFSET pixels from the screen corner.
    struct WindowTemplate template = CreateWindowTemplate(GENDER_YESNO_BG, 1, 1, 5, 4, 15, 0xDF);

    InitBgFromTemplate(&sBirchGenderYesNoBgTemplate);
    // After the naming screen, InitWindows can mark BG2 with the window
    // system's dummy tilemap: the naming screen leaves a stale BG2 tilemap
    // pointer behind, and GetBgTilemapBuffer() still returns it for a BG that
    // isn't set up. With that marker in place AddWindow never allocates a
    // tilemap, so the box would be invisible. No window is using BG2 at this
    // point, so clearing the marker is safe and makes AddWindow allocate one.
    gWindowBgTilemapBuffers[GENDER_YESNO_BG] = NULL;
    CpuFill16(0, (void *)BG_SCREEN_ADDR(GENDER_YESNO_MAP_BASE), BG_SCREEN_SIZE);
    ChangeBgX(GENDER_YESNO_BG, -(GENDER_YESNO_OFFSET * 256), BG_COORD_SET);
    ChangeBgY(GENDER_YESNO_BG, -(GENDER_YESNO_OFFSET * 256), BG_COORD_SET);
    CreateYesNoMenu(&template, 0xF3, 2, 0);
    ShowBg(GENDER_YESNO_BG);
}

static void NewGameBirchSpeech_HideGenderYesNoBg(void)
{
    HideBg(GENDER_YESNO_BG);
    ChangeBgX(GENDER_YESNO_BG, 0, BG_COORD_SET);
    ChangeBgY(GENDER_YESNO_BG, 0, BG_COORD_SET);
}

static void Task_NewGameBirchSpeech_ProcessGenderYesNo(u8 taskId)
{
    switch (Menu_ProcessInputNoWrapClearOnChoose())
    {
    case 0:
        PlaySE(SE_SELECT);
        NewGameBirchSpeech_HideGenderYesNoBg();
        gTasks[taskId].func = Task_NewGameBirchSpeech_WhatsYourName;
        break;
    case MENU_B_PRESSED:
    case 1:
        PlaySE(SE_SELECT);
        NewGameBirchSpeech_HideGenderYesNoBg();
        NewGameBirchSpeech_StartFadeOutGender(taskId);
        break;
    }
}

// Fades the runner (and the textbox, if still shown) out against the
// background, then replays the staged gender selection entrance.
static void NewGameBirchSpeech_StartFadeOutGender(u8 taskId)
{
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_OBJ | BLDCNT_TGT1_BG0 | BLDCNT_EFFECT_BLEND
                               | BLDCNT_TGT2_BG0 | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BD);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(16, 0));
    SetGpuReg(REG_OFFSET_BLDY, 0);
    gTasks[taskId].tTimer = 0;
    gTasks[taskId].func = Task_NewGameBirchSpeech_FadeOutGender;
}

static void Task_NewGameBirchSpeech_FadeOutGender(u8 taskId)
{
    s16 step;

    gTasks[taskId].tTimer++;
    step = (gTasks[taskId].tTimer * 16) / GENDER_FADE_FRAMES;
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(16 - step, step));
    if (gTasks[taskId].tTimer >= GENDER_FADE_FRAMES)
    {
        // Fully faded: hide the runner and textbox for real, then start the
        // staged entrance next frame (once the hidden runner is out of OAM).
        HideBg(0);
        gSprites[gTasks[taskId].tLucasRunSpriteId].invisible = TRUE;
        gSprites[gTasks[taskId].tDawnRunSpriteId].invisible = TRUE;
        gTasks[taskId].func = Task_NewGameBirchSpeech_StartGenderFadeIn;
    }
}

// Shows a specific running frame on both halves and holds it there.
// In the run anim, command index N displays frame N.
static void NewGameBirchSpeech_FreezeGenderRunFrame(u8 topSpriteId, u8 frame)
{
    u8 bottomSpriteId = gSprites[topSpriteId].data[0];

    StartSpriteAnim(&gSprites[topSpriteId], GENDER_RUN_ANIM_RUN);
    StartSpriteAnim(&gSprites[bottomSpriteId], GENDER_RUN_ANIM_RUN);
    SeekSpriteAnim(&gSprites[topSpriteId], frame);
    SeekSpriteAnim(&gSprites[bottomSpriteId], frame);
    gSprites[topSpriteId].animPaused = TRUE;
    gSprites[bottomSpriteId].animPaused = TRUE;
}

static void NewGameBirchSpeech_SetGenderRunAnim(u8 topSpriteId, u8 anim)
{
    u8 bottomSpriteId = gSprites[topSpriteId].data[0];

    // Top and bottom halves are restarted on the same frame so they stay in sync.
    gSprites[topSpriteId].animPaused = FALSE;
    gSprites[bottomSpriteId].animPaused = FALSE;
    StartSpriteAnim(&gSprites[topSpriteId], anim);
    StartSpriteAnim(&gSprites[bottomSpriteId], anim);
}

// Shows both runners on their first frame with no palette blend.
static void NewGameBirchSpeech_ShowGenderSprites(u8 taskId)
{
    u8 dawnRunId = gTasks[taskId].tDawnRunSpriteId;
    u8 lucasRunId = gTasks[taskId].tLucasRunSpriteId;

    gSprites[gTasks[taskId].tBrendanSpriteId].invisible = TRUE;
    gSprites[gTasks[taskId].tMaySpriteId].invisible = TRUE;

    gSprites[dawnRunId].x = GENDER_RUN_DAWN_X;
    gSprites[dawnRunId].y = GENDER_RUN_Y - 32;
    gSprites[dawnRunId].invisible = FALSE;
    gSprites[dawnRunId].oam.objMode = ST_OAM_OBJ_NORMAL;
    NewGameBirchSpeech_SetGenderRunAnim(dawnRunId, GENDER_RUN_ANIM_IDLE);

    gSprites[lucasRunId].x = GENDER_RUN_LUCAS_X;
    gSprites[lucasRunId].y = GENDER_RUN_Y - 32;
    gSprites[lucasRunId].invisible = FALSE;
    gSprites[lucasRunId].oam.objMode = ST_OAM_OBJ_NORMAL;
    NewGameBirchSpeech_SetGenderRunAnim(lucasRunId, GENDER_RUN_ANIM_IDLE);

    BlendPalette(OBJ_PLTT_ID(gSprites[dawnRunId].oam.paletteNum), 16, 0, RGB_BLACK);
    BlendPalette(OBJ_PLTT_ID(gSprites[lucasRunId].oam.paletteNum), 16, 0, RGB_BLACK);
}

static void NewGameBirchSpeech_UpdateGenderHighlight(u8 taskId)
{
    u8 focused, faded;

    if (gTasks[taskId].tPlayerGender == MALE)
    {
        focused = gTasks[taskId].tLucasRunSpriteId;
        faded = gTasks[taskId].tDawnRunSpriteId;
    }
    else
    {
        focused = gTasks[taskId].tDawnRunSpriteId;
        faded = gTasks[taskId].tLucasRunSpriteId;
    }
    NewGameBirchSpeech_SetGenderRunPaused(focused, FALSE);
    NewGameBirchSpeech_SetGenderRunPaused(faded, TRUE);

    // Unselected trainer is drawn at ~50% opacity over whatever is behind it.
    // Only semi-transparent OBJs blend (no 1st target), so the focused one is
    // unaffected.
    gSprites[focused].oam.objMode = ST_OAM_OBJ_NORMAL;
    gSprites[faded].oam.objMode = ST_OAM_OBJ_BLEND;
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG0 | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_BD);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(8, 8));
    SetGpuReg(REG_OFFSET_BLDY, 0);
}

// Runs or holds a runner without losing its place in the cycle: a held runner
// stays on its current frame and resumes from there when it runs again.
static void NewGameBirchSpeech_SetGenderRunPaused(u8 topSpriteId, bool8 paused)
{
    u8 bottomSpriteId = gSprites[topSpriteId].data[0];

    if (gSprites[topSpriteId].animNum != GENDER_RUN_ANIM_RUN)
    {
        // Still on the idle pose (frame 0): only start the cycle once it runs.
        if (paused)
            return;
        NewGameBirchSpeech_SetGenderRunAnim(topSpriteId, GENDER_RUN_ANIM_RUN);
        return;
    }
    gSprites[topSpriteId].animPaused = paused;
    gSprites[bottomSpriteId].animPaused = paused;
}

static void Task_NewGameBirchSpeech_WhatsYourName(u8 taskId)
{
    NewGameBirchSpeech_ClearWindow(0);
    StringExpandPlaceholders(gStringVar4, gText_Birch_WhatsYourName);
    AddTextPrinterForMessage(TRUE);
    gTasks[taskId].func = Task_NewGameBirchSpeech_WaitForWhatsYourNameToPrint;
}

static void Task_NewGameBirchSpeech_WaitForWhatsYourNameToPrint(u8 taskId)
{
    if (!RunTextPrintersAndIsPrinter0Active())
        gTasks[taskId].func = Task_NewGameBirchSpeech_WaitPressBeforeNameChoice;
}

static void Task_NewGameBirchSpeech_WaitPressBeforeNameChoice(u8 taskId)
{
    if ((JOY_NEW(A_BUTTON)) || (JOY_NEW(B_BUTTON)))
    {
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        gTasks[taskId].func = Task_NewGameBirchSpeech_StartNamingScreen;
    }
}

static void Task_NewGameBirchSpeech_StartNamingScreen(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        FreeAllWindowBuffers();
        FreeAndDestroyMonPicSprite(gTasks[taskId].tLotadSpriteId);
        NewGameBirchSpeech_SetDefaultPlayerName(Random() % NUM_PRESET_NAMES);
        DestroyTask(taskId);
        DoNamingScreen(NAMING_SCREEN_PLAYER, gSaveBlock2Ptr->playerName, gSaveBlock2Ptr->playerGender, 0, 0, CB2_NewGameBirchSpeech_ReturnFromNamingScreen);
    }
}

static void Task_NewGameBirchSpeech_SoItsPlayerName(u8 taskId)
{
    NewGameBirchSpeech_ClearWindow(0);
    StringExpandPlaceholders(gStringVar4, gText_Birch_SoItsPlayer);
    AddTextPrinterForMessage(TRUE);
    gTasks[taskId].func = Task_NewGameBirchSpeech_CreateNameYesNo;
}

static void Task_NewGameBirchSpeech_CreateNameYesNo(u8 taskId)
{
    if (!RunTextPrintersAndIsPrinter0Active())
        gTasks[taskId].func = Task_NewGameBirchSpeech_WaitForNameContinue;
}

// Unlike the gender question, "Your name is ...?" waits for A/B before the
// YES/NO box appears.
static void Task_NewGameBirchSpeech_WaitForNameContinue(u8 taskId)
{
    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        NewGameBirchSpeech_CreateTopLeftYesNo();
        gTasks[taskId].func = Task_NewGameBirchSpeech_ProcessNameYesNoMenu;
    }
}

static void Task_NewGameBirchSpeech_ProcessNameYesNoMenu(u8 taskId)
{
    switch (Menu_ProcessInputNoWrapClearOnChoose())
    {
    case 0:
        // Textbox goes away immediately, then the player fades out.
        PlaySE(SE_SELECT);
        NewGameBirchSpeech_HideGenderYesNoBg();
        HideBg(0);
        gSprites[gTasks[taskId].tPlayerSpriteId].oam.objMode = ST_OAM_OBJ_BLEND;
        NewGameBirchSpeech_StartFadeOutTarget1InTarget2(taskId, 2);
        NewGameBirchSpeech_StartFadePlatformIn(taskId, 1);
        gTasks[taskId].func = Task_NewGameBirchSpeech_SlidePlatformAway2;
        break;
    case MENU_B_PRESSED:
    case 1:
        // Drop the textbox right away, fade the runner out, then start the
        // gender selection over with the staged entrance.
        PlaySE(SE_SELECT);
        NewGameBirchSpeech_HideGenderYesNoBg();
        HideBg(0);
        NewGameBirchSpeech_StartFadeOutGender(taskId);
        break;
    }
}

static void Task_NewGameBirchSpeech_SlidePlatformAway2(u8 taskId)
{
    if (gTasks[taskId].tBG1HOFS)
    {
        gTasks[taskId].tBG1HOFS += 2;
        SetGpuReg(REG_OFFSET_BG1HOFS, gTasks[taskId].tBG1HOFS);
    }
    else
    {
        gTasks[taskId].func = Task_NewGameBirchSpeech_ReshowBirchLotad;
    }
}

static void Task_NewGameBirchSpeech_ReshowBirchLotad(u8 taskId)
{
    u8 spriteId;

    if (gTasks[taskId].tIsDoneFadingSprites)
    {
        gSprites[gTasks[taskId].tBrendanSpriteId].invisible = TRUE;
        gSprites[gTasks[taskId].tMaySpriteId].invisible = TRUE;
        gSprites[gTasks[taskId].tLucasRunSpriteId].invisible = TRUE;
        gSprites[gTasks[taskId].tDawnRunSpriteId].invisible = TRUE;
        spriteId = gTasks[taskId].tBirchSpriteId;
        gSprites[spriteId].x = 136;
        gSprites[spriteId].y = 60;
        gSprites[spriteId].invisible = FALSE;
        gSprites[spriteId].oam.objMode = ST_OAM_OBJ_BLEND;
        gSprites[gTasks[taskId].tLotadSpriteId].invisible = TRUE;
        NewGameBirchSpeech_StartFadeInTarget1OutTarget2(taskId, 2);
        NewGameBirchSpeech_StartFadePlatformOut(taskId, 1);
        gTasks[taskId].func = Task_NewGameBirchSpeech_WaitForRowanThenYourePlayer;
    }
}

// The textbox was hidden when the name was confirmed; bring it back with
// "OK... So, you're <name>?" once Rowan has fully faded in.
static void Task_NewGameBirchSpeech_WaitForRowanThenYourePlayer(u8 taskId)
{
    if (gTasks[taskId].tIsDoneFadingSprites)
    {
        DrawDialogFrameWithCustomTile(0, TRUE, BIRCH_DLG_BASE_TILE_NUM);
        ShowBg(0);
        NewGameBirchSpeech_ClearWindow(0);
        StringExpandPlaceholders(gStringVar4, gText_Birch_YourePlayer);
        AddTextPrinterForMessage(TRUE);
        gTasks[taskId].func = Task_NewGameBirchSpeech_WaitForSpriteFadeInAndTextPrinter;
    }
}

static void Task_NewGameBirchSpeech_WaitForSpriteFadeInAndTextPrinter(u8 taskId)
{
    if (gTasks[taskId].tIsDoneFadingSprites)
    {
        gSprites[gTasks[taskId].tBirchSpriteId].oam.objMode = ST_OAM_OBJ_NORMAL;
        gSprites[gTasks[taskId].tLotadSpriteId].oam.objMode = ST_OAM_OBJ_NORMAL;
        if (!RunTextPrintersAndIsPrinter0Active())
        {
            gSprites[gTasks[taskId].tBirchSpriteId].oam.objMode = ST_OAM_OBJ_BLEND;
            gSprites[gTasks[taskId].tLotadSpriteId].oam.objMode = ST_OAM_OBJ_BLEND;
            NewGameBirchSpeech_StartFadeOutTarget1InTarget2(taskId, 2);
            NewGameBirchSpeech_StartFadePlatformIn(taskId, 1);
            gTasks[taskId].tTimer = 64;
            gTasks[taskId].func = Task_NewGameBirchSpeech_ShowRival;
        }
    }
}

static void Task_NewGameBirchSpeech_ShowRival(u8 taskId)
{
    u8 spriteId;

    if (gTasks[taskId].tIsDoneFadingSprites)
    {
        gSprites[gTasks[taskId].tBirchSpriteId].invisible = TRUE;
        gSprites[gTasks[taskId].tLotadSpriteId].invisible = TRUE;
        if (gTasks[taskId].tTimer)
        {
            gTasks[taskId].tTimer--;
            return;
        }
        StringCopy(gSaveBlock2Ptr->rivalName, gText_ExpandedPlaceholder_Barry);
        spriteId = gTasks[taskId].tRivalSpriteId;
        gSprites[spriteId].x = 180;
        gSprites[spriteId].y = 60;
        gSprites[spriteId].invisible = FALSE;
        gSprites[spriteId].oam.objMode = ST_OAM_OBJ_BLEND;
        NewGameBirchSpeech_StartFadeInTarget1OutTarget2(taskId, 2);
        NewGameBirchSpeech_StartFadePlatformOut(taskId, 1);
        NewGameBirchSpeech_ClearWindow(0);
        StringExpandPlaceholders(gStringVar4, gText_Birch_ThisBoyHere);
        AddTextPrinterForMessage(TRUE);
        gTasks[taskId].func = Task_NewGameBirchSpeech_WaitForThisBoyHere;
    }
}

static void Task_NewGameBirchSpeech_WaitForThisBoyHere(u8 taskId)
{
    if (gTasks[taskId].tIsDoneFadingSprites)
    {
        gSprites[gTasks[taskId].tRivalSpriteId].oam.objMode = ST_OAM_OBJ_NORMAL;
        gTasks[taskId].func = Task_NewGameBirchSpeech_WaitToShowRivalNameMenu;
    }
}

static void Task_NewGameBirchSpeech_WaitToShowRivalNameMenu(u8 taskId)
{
    if (!RunTextPrintersAndIsPrinter0Active())
    {
        NewGameBirchSpeech_ShowRivalNameMenu();
        gTasks[taskId].func = Task_NewGameBirchSpeech_ChooseRivalName;
    }
}

static void Task_NewGameBirchSpeech_ChooseRivalName(u8 taskId)
{
    s8 input = Menu_ProcessInputNoWrap();

    switch (input)
    {
        case MENU_NOTHING_CHOSEN:
        case MENU_B_PRESSED:
            break;
        case 0: // New name!
            PlaySE(SE_SELECT);
            NewGameBirchSpeech_ClearMenuWindow(2, 1);
            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
            gTasks[taskId].func = Task_NewGameBirchSpeech_StartRivalNamingScreen;
            break;
        default:
            PlaySE(SE_SELECT);
            StringCopy(gSaveBlock2Ptr->rivalName, sMenuActions_RivalName[input].text);
            NewGameBirchSpeech_ClearMenuWindow(2, 1);
            gTasks[taskId].func = Task_NewGameBirchSpeech_SoItsRivalName;
            break;
    }
}

static void Task_NewGameBirchSpeech_StartRivalNamingScreen(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        FreeAllWindowBuffers();
        FreeAndDestroyMonPicSprite(gTasks[taskId].tLotadSpriteId);
        DestroyTask(taskId);
        DoNamingScreen(NAMING_SCREEN_RIVAL, gSaveBlock2Ptr->rivalName, 0, 0, 0, CB2_NewGameBirchSpeech_ReturnFromRivalNamingScreen);
    }
}

static void Task_NewGameBirchSpeech_WhatsHisName(u8 taskId)
{
    NewGameBirchSpeech_ClearWindow(0);
    StringExpandPlaceholders(gStringVar4, gText_Birch_WhatsHisName);
    AddTextPrinterForMessage(TRUE);
    gTasks[taskId].func = Task_NewGameBirchSpeech_WaitToShowRivalNameMenu;
}

static void Task_NewGameBirchSpeech_SoItsRivalName(u8 taskId)
{
    NewGameBirchSpeech_ClearWindow(0);
    StringExpandPlaceholders(gStringVar4, gText_Birch_SoItsRival);
    AddTextPrinterForMessage(TRUE);
    gTasks[taskId].func = Task_NewGameBirchSpeech_CreateRivalNameYesNo;
}

static void Task_NewGameBirchSpeech_CreateRivalNameYesNo(u8 taskId)
{
    if (!RunTextPrintersAndIsPrinter0Active())
    {
        CreateYesNoMenuParameterized(2, 1, 0xF3, 0xDF, 2, 15);
        gTasks[taskId].func = Task_NewGameBirchSpeech_ProcessRivalNameYesNoMenu;
    }
}

static void Task_NewGameBirchSpeech_ProcessRivalNameYesNoMenu(u8 taskId)
{
    switch (Menu_ProcessInputNoWrapClearOnChoose())
    {
        case 0:
            PlaySE(SE_SELECT);
            gSprites[gTasks[taskId].tRivalSpriteId].oam.objMode = ST_OAM_OBJ_BLEND;
            NewGameBirchSpeech_StartFadeOutTarget1InTarget2(taskId, 2);
            NewGameBirchSpeech_StartFadePlatformIn(taskId, 1);
            gTasks[taskId].func = Task_NewGameBirchSpeech_RivalNameSlidePlatformAway;
            break;
        case MENU_B_PRESSED:
        case 1:
            PlaySE(SE_SELECT);
            gTasks[taskId].func = Task_NewGameBirchSpeech_WhatsHisName;
    }
}

// After returning from the rival naming screen the platform is still
// offscreen-left (BG1HOFS -60); slide it back before the closing speech.
static void Task_NewGameBirchSpeech_RivalNameSlidePlatformAway(u8 taskId)
{
    if (gTasks[taskId].tBG1HOFS)
    {
        gTasks[taskId].tBG1HOFS += 2;
        SetGpuReg(REG_OFFSET_BG1HOFS, gTasks[taskId].tBG1HOFS);
    }
    else
    {
        gTasks[taskId].tTimer = 64;
        gTasks[taskId].func = Task_NewGameBirchSpeech_AreYouReady;
    }
}

static void Task_NewGameBirchSpeech_AreYouReady(u8 taskId)
{
    u8 spriteId;

    if (gTasks[taskId].tIsDoneFadingSprites)
    {
        gSprites[gTasks[taskId].tBirchSpriteId].invisible = TRUE;
        gSprites[gTasks[taskId].tLotadSpriteId].invisible = TRUE;
        gSprites[gTasks[taskId].tRivalSpriteId].invisible = TRUE;
        if (gTasks[taskId].tTimer)
        {
            gTasks[taskId].tTimer--;
            return;
        }
        if (gSaveBlock2Ptr->playerGender != MALE)
            spriteId = gTasks[taskId].tMaySpriteId;
        else
            spriteId = gTasks[taskId].tBrendanSpriteId;
        gSprites[spriteId].x = 120;
        gSprites[spriteId].y = 60;
        gSprites[spriteId].invisible = FALSE;
        gSprites[spriteId].oam.objMode = ST_OAM_OBJ_BLEND;
        gTasks[taskId].tPlayerSpriteId = spriteId;
        NewGameBirchSpeech_StartFadeInTarget1OutTarget2(taskId, 2);
        NewGameBirchSpeech_StartFadePlatformOut(taskId, 1);
        NewGameBirchSpeech_ClearWindow(0);
        StringExpandPlaceholders(gStringVar4, gText_Birch_AreYouReady);
        AddTextPrinterForMessage(TRUE);
        gTasks[taskId].func = Task_NewGameBirchSpeech_ShrinkPlayer;
    }
}

static void Task_NewGameBirchSpeech_ShrinkPlayer(u8 taskId)
{
    u8 spriteId;

    if (gTasks[taskId].tIsDoneFadingSprites)
    {
        gSprites[gTasks[taskId].tPlayerSpriteId].oam.objMode = ST_OAM_OBJ_NORMAL;
        if (!RunTextPrintersAndIsPrinter0Active())
        {
            spriteId = gTasks[taskId].tPlayerSpriteId;
            gSprites[spriteId].oam.affineMode = ST_OAM_AFFINE_NORMAL;
            gSprites[spriteId].affineAnims = sSpriteAffineAnimTable_PlayerShrink;
            InitSpriteAffineAnim(&gSprites[spriteId]);
            StartSpriteAffineAnim(&gSprites[spriteId], 0);
            gSprites[spriteId].callback = SpriteCB_MovePlayerDownWhileShrinking;
            BeginNormalPaletteFade(PALETTES_BG, 0, 0, 16, RGB_BLACK);
            FadeOutBGM(4);
            gTasks[taskId].func = Task_NewGameBirchSpeech_WaitForPlayerShrink;
        }
    }
}

static void Task_NewGameBirchSpeech_WaitForPlayerShrink(u8 taskId)
{
    u8 spriteId = gTasks[taskId].tPlayerSpriteId;

    if (gSprites[spriteId].affineAnimEnded)
        gTasks[taskId].func = Task_NewGameBirchSpeech_FadePlayerToWhite;
}

static void Task_NewGameBirchSpeech_FadePlayerToWhite(u8 taskId)
{
    u8 spriteId;

    if (!gPaletteFade.active)
    {
        spriteId = gTasks[taskId].tPlayerSpriteId;
        gSprites[spriteId].callback = SpriteCB_Null;
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
        BeginNormalPaletteFade(PALETTES_OBJECTS, 0, 0, 16, RGB_WHITEALPHA);
        gTasks[taskId].func = Task_NewGameBirchSpeech_Cleanup;
    }
}

static void Task_NewGameBirchSpeech_Cleanup(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        gTasks[taskId].func = Task_NewGameBirchSpeech_StartRowanTV;
    }
}

static void Task_NewGameBirchSpeech_StartRowanTV(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        FreeAllWindowBuffers();
        FreeAndDestroyMonPicSprite(gTasks[taskId].tLotadSpriteId);
        ResetAllPicSprites();
        DestroyTask(taskId);
        StartRowanTV(CB2_NewGame);
    }
}

static void NewGameBirchSpeech_ReturnFromNaming(bool8 nameRival)
{
    u8 taskId;
    u8 spriteId;

    ResetBgsAndClearDma3BusyFlags(0);
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    InitBgsFromTemplates(0, sMainMenuBgTemplates, ARRAY_COUNT(sMainMenuBgTemplates));
    InitBgFromTemplate(&sBirchBgTemplate);
    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_BG2CNT, 0);
    SetGpuReg(REG_OFFSET_BG1CNT, 0);
    SetGpuReg(REG_OFFSET_BG0CNT, 0);
    SetGpuReg(REG_OFFSET_BG2HOFS, 0);
    SetGpuReg(REG_OFFSET_BG2VOFS, 0);
    SetGpuReg(REG_OFFSET_BG1HOFS, 0);
    SetGpuReg(REG_OFFSET_BG1VOFS, 0);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
    DmaFill16(3, 0, VRAM, VRAM_SIZE);
    DmaFill32(3, 0, OAM, OAM_SIZE);
    DmaFill16(3, 0, PLTT, PLTT_SIZE);
    ResetPaletteFade();
    DecompressDataWithHeaderVram(sBirchSpeechShadowGfx, (u8 *)VRAM);
    DecompressDataWithHeaderVram(sBirchSpeechBgMap, (u8 *)(BG_SCREEN_ADDR(7)));
    LoadPalette(sBirchSpeechBgPals, BG_PLTT_ID(0), 2 * PLTT_SIZE_4BPP);
    LoadPalette(&sBirchSpeechBgGradientPal[1], BG_PLTT_ID(0) + 1, PLTT_SIZEOF(8));
    NewGameBirchSpeech_SetupBottomGradient();
    ResetTasks();
    if (nameRival)
        taskId = CreateTask(Task_NewGameBirchSpeech_ReturnFromRivalNamingScreenShowTextbox, 0);
    else
        taskId = CreateTask(Task_NewGameBirchSpeech_ReturnFromNamingScreenShowTextbox, 0);
    gTasks[taskId].tTimer = 5;
    gTasks[taskId].tBG1HOFS = -60;
    ScanlineEffect_Stop();
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetAllPicSprites();
    AddBirchSpeechObjects(taskId);
    if (nameRival)
    {
        spriteId = gTasks[taskId].tRivalSpriteId;
        gSprites[spriteId].y = 60;
    }
    else
    {
        // Bring back the chosen runner (top half; the bottom follows it),
        // still frozen on the frame it was selected on.
        if (gSaveBlock2Ptr->playerGender != MALE)
        {
            gTasks[taskId].tPlayerGender = FEMALE;
            spriteId = gTasks[taskId].tDawnRunSpriteId;
        }
        else
        {
            gTasks[taskId].tPlayerGender = MALE;
            spriteId = gTasks[taskId].tLucasRunSpriteId;
        }
        gTasks[taskId].tPlayerSpriteId = spriteId;
        gSprites[spriteId].y = GENDER_RUN_Y - 32;
        NewGameBirchSpeech_FreezeGenderRunFrame(spriteId, sGenderRunFrozenFrame);
    }
    gSprites[spriteId].x = nameRival ? 180 : GENDER_RUN_CENTER_X;
    gSprites[spriteId].invisible = FALSE;
    SetGpuReg(REG_OFFSET_BG1HOFS, -60);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WININ, 0);
    SetGpuReg(REG_OFFSET_WINOUT, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    ShowBg(0);
    ShowBg(1);
    IntrEnable(INTR_FLAG_VBLANK);
    SetVBlankCallback(VBlankCB_MainMenu);
    SetMainCallback2(CB2_MainMenu);
    InitWindows(sNewGameBirchSpeechTextWindows);
    LoadMainMenuWindowFrameTiles(0, 0xF3);
    LoadMessageBoxGfx(0, BIRCH_DLG_BASE_TILE_NUM, BG_PLTT_ID(15));
    PutWindowTilemap(0);
    CopyWindowToVram(0, COPYWIN_FULL);
}

static void CB2_NewGameBirchSpeech_ReturnFromNamingScreen(void)
{
    NewGameBirchSpeech_ReturnFromNaming(FALSE);
}

static void CB2_NewGameBirchSpeech_ReturnFromRivalNamingScreen(void)
{
    NewGameBirchSpeech_ReturnFromNaming(TRUE);
}

static void SpriteCB_Null(struct Sprite *sprite)
{
}

static void SpriteCB_RowanTop(struct Sprite *sprite)
{
    sprite->y2 = -32;
}

static void SpriteCB_RowanBottom(struct Sprite *sprite)
{
    u8 topId = sprite->data[0];
    struct Sprite *top = &gSprites[topId];
    sprite->x = top->x;
    sprite->y = top->y + 32;
    sprite->invisible = top->invisible;
    sprite->oam.objMode = top->oam.objMode;
    sprite->oam.priority = top->oam.priority;
}

// Bottom half of a gender selection runner follows its top half (data[0]).
static void SpriteCB_GenderRunBottom(struct Sprite *sprite)
{
    struct Sprite *top = &gSprites[sprite->data[0]];
    sprite->x = top->x;
    sprite->y = top->y + 64;
    sprite->invisible = top->invisible;
    sprite->oam.objMode = top->oam.objMode;
    sprite->oam.priority = top->oam.priority;
}

static u8 CreateGenderRunSprite(const struct SpriteTemplate *topTemplate, const struct SpriteTemplate *bottomTemplate, s16 x)
{
    u8 topId = CreateSprite(topTemplate, x, GENDER_RUN_Y - 32, 0);
    u8 bottomId = CreateSprite(bottomTemplate, x, GENDER_RUN_Y + 32, 0);

    gSprites[topId].data[0] = bottomId;
    gSprites[topId].invisible = TRUE;
    gSprites[bottomId].data[0] = topId;
    gSprites[bottomId].invisible = TRUE;
    return topId;
}

static void SpriteCB_MovePlayerDownWhileShrinking(struct Sprite *sprite)
{
    u32 y;

    y = (sprite->y << 16) + sprite->data[0] + 0xC000;
    sprite->y = y >> 16;
    sprite->data[0] = y;
}

static u8 NewGameBirchSpeech_CreateLotadSprite(u8 x, u8 y)
{
    return CreateMonPicSprite_Affine(SPECIES_BUNEARY, FALSE, 0, MON_PIC_AFFINE_FRONT, x, y, 14, TAG_NONE);
}

static void AddBirchSpeechObjects(u8 taskId)
{
    u8 birchSpriteId;
    u8 lotadSpriteId;
    u8 brendanSpriteId;
    u8 maySpriteId;
    u8 rivalSpriteId;

    birchSpriteId = AddNewGameBirchObject(0x88, 0x3C, 1);
    gSprites[birchSpriteId].callback = SpriteCB_RowanTop;
    gSprites[birchSpriteId].oam.priority = 0;
    gSprites[birchSpriteId].invisible = TRUE;
    gTasks[taskId].tBirchSpriteId = birchSpriteId;
    {
        u8 bottomId = gSprites[birchSpriteId].data[0];
        gSprites[bottomId].callback = SpriteCB_RowanBottom;
        gSprites[bottomId].data[0] = birchSpriteId;
    }
    lotadSpriteId = NewGameBirchSpeech_CreateLotadSprite(100, 0x4B);
    gSprites[lotadSpriteId].callback = SpriteCB_Null;
    gSprites[lotadSpriteId].oam.priority = 0;
    gSprites[lotadSpriteId].invisible = TRUE;
    gTasks[taskId].tLotadSpriteId = lotadSpriteId;
    brendanSpriteId = CreateTrainerSprite(FacilityClassToPicIndex(FACILITY_CLASS_LUCAS), 120, 60, 0, NULL);
    gSprites[brendanSpriteId].callback = SpriteCB_Null;
    gSprites[brendanSpriteId].invisible = TRUE;
    gSprites[brendanSpriteId].oam.priority = 0;
    gTasks[taskId].tBrendanSpriteId = brendanSpriteId;
    maySpriteId = CreateTrainerSprite(FacilityClassToPicIndex(FACILITY_CLASS_DAWN), 120, 60, 0, NULL);
    gSprites[maySpriteId].callback = SpriteCB_Null;
    gSprites[maySpriteId].invisible = TRUE;
    gSprites[maySpriteId].oam.priority = 0;
    gTasks[taskId].tMaySpriteId = maySpriteId;
    rivalSpriteId = CreateTrainerSprite(FacilityClassToPicIndex(FACILITY_CLASS_BARRY), 120, 60, 0, NULL);
    gSprites[rivalSpriteId].callback = SpriteCB_Null;
    gSprites[rivalSpriteId].invisible = TRUE;
    gSprites[rivalSpriteId].oam.priority = 0;
    gTasks[taskId].tRivalSpriteId = rivalSpriteId;
    LoadSpritePalette(&sSpritePalette_LucasRun);
    LoadSpritePalette(&sSpritePalette_DawnRun);
    gTasks[taskId].tLucasRunSpriteId = CreateGenderRunSprite(&sSpriteTemplate_LucasRunTop, &sSpriteTemplate_LucasRunBottom, GENDER_RUN_LUCAS_X);
    gTasks[taskId].tDawnRunSpriteId = CreateGenderRunSprite(&sSpriteTemplate_DawnRunTop, &sSpriteTemplate_DawnRunBottom, GENDER_RUN_DAWN_X);
}

#undef tPlayerSpriteId
#undef tBG1HOFS
#undef tPlayerGender
#undef tBirchSpriteId
#undef tLotadSpriteId
#undef tBrendanSpriteId
#undef tLucasRunSpriteId
#undef tDawnRunSpriteId
#undef tMaySpriteId
#undef tRivalSpriteId

#define tMainTask data[0]
#define tAlphaCoeff1 data[1]
#define tAlphaCoeff2 data[2]
#define tDelay data[3]
#define tDelayTimer data[4]

static void Task_NewGameBirchSpeech_FadeOutTarget1InTarget2(u8 taskId)
{
    int alphaCoeff2;

    if (gTasks[taskId].tAlphaCoeff1 == 0)
    {
        gTasks[gTasks[taskId].tMainTask].tIsDoneFadingSprites = TRUE;
        DestroyTask(taskId);
    }
    else if (gTasks[taskId].tDelayTimer)
    {
        gTasks[taskId].tDelayTimer--;
    }
    else
    {
        gTasks[taskId].tDelayTimer = gTasks[taskId].tDelay;
        gTasks[taskId].tAlphaCoeff1--;
        gTasks[taskId].tAlphaCoeff2++;
        alphaCoeff2 = gTasks[taskId].tAlphaCoeff2 << 8;
        SetGpuReg(REG_OFFSET_BLDALPHA, gTasks[taskId].tAlphaCoeff1 + alphaCoeff2);
    }
}

static void NewGameBirchSpeech_StartFadeOutTarget1InTarget2(u8 taskId, u8 delay)
{
    u8 taskId2;

    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_BG1 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_OBJ);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(16, 0));
    SetGpuReg(REG_OFFSET_BLDY, 0);
    gTasks[taskId].tIsDoneFadingSprites = 0;
    taskId2 = CreateTask(Task_NewGameBirchSpeech_FadeOutTarget1InTarget2, 0);
    gTasks[taskId2].tMainTask = taskId;
    gTasks[taskId2].tAlphaCoeff1 = 16;
    gTasks[taskId2].tAlphaCoeff2 = 0;
    gTasks[taskId2].tDelay = delay;
    gTasks[taskId2].tDelayTimer = delay;
}

static void Task_NewGameBirchSpeech_FadeInTarget1OutTarget2(u8 taskId)
{
    int alphaCoeff2;

    if (gTasks[taskId].tAlphaCoeff1 == 16)
    {
        gTasks[gTasks[taskId].tMainTask].tIsDoneFadingSprites = TRUE;
        DestroyTask(taskId);
    }
    else if (gTasks[taskId].tDelayTimer)
    {
        gTasks[taskId].tDelayTimer--;
    }
    else
    {
        gTasks[taskId].tDelayTimer = gTasks[taskId].tDelay;
        gTasks[taskId].tAlphaCoeff1++;
        gTasks[taskId].tAlphaCoeff2--;
        alphaCoeff2 = gTasks[taskId].tAlphaCoeff2 << 8;
        SetGpuReg(REG_OFFSET_BLDALPHA, gTasks[taskId].tAlphaCoeff1 + alphaCoeff2);
    }
}

static void NewGameBirchSpeech_StartFadeInTarget1OutTarget2(u8 taskId, u8 delay)
{
    u8 taskId2;

    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_BG1 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_OBJ);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 16));
    SetGpuReg(REG_OFFSET_BLDY, 0);
    gTasks[taskId].tIsDoneFadingSprites = 0;
    taskId2 = CreateTask(Task_NewGameBirchSpeech_FadeInTarget1OutTarget2, 0);
    gTasks[taskId2].tMainTask = taskId;
    gTasks[taskId2].tAlphaCoeff1 = 0;
    gTasks[taskId2].tAlphaCoeff2 = 16;
    gTasks[taskId2].tDelay = delay;
    gTasks[taskId2].tDelayTimer = delay;
}

#undef tMainTask
#undef tAlphaCoeff1
#undef tAlphaCoeff2
#undef tDelay
#undef tDelayTimer

#undef tIsDoneFadingSprites

#define tMainTask data[0]
#define tPalIndex data[1]
#define tDelayBefore data[2]
#define tDelay data[3]
#define tDelayTimer data[4]

static void Task_NewGameBirchSpeech_FadePlatformIn(u8 taskId)
{
    DestroyTask(taskId);
}

static void NewGameBirchSpeech_StartFadePlatformIn(u8 taskId, u8 delay)
{
    u8 taskId2;

    taskId2 = CreateTask(Task_NewGameBirchSpeech_FadePlatformIn, 0);
    gTasks[taskId2].tMainTask = taskId;
    gTasks[taskId2].tPalIndex = 0;
    gTasks[taskId2].tDelayBefore = 0;
    gTasks[taskId2].tDelay = 0;
    gTasks[taskId2].tDelayTimer = 0;
}

static void Task_NewGameBirchSpeech_FadePlatformOut(u8 taskId)
{
    DestroyTask(taskId);
}

static void NewGameBirchSpeech_StartFadePlatformOut(u8 taskId, u8 delay)
{
    u8 taskId2;

    taskId2 = CreateTask(Task_NewGameBirchSpeech_FadePlatformOut, 0);
    gTasks[taskId2].tMainTask = taskId;
    gTasks[taskId2].tPalIndex = 8;
    gTasks[taskId2].tDelayBefore = 0;
    gTasks[taskId2].tDelay = 0;
    gTasks[taskId2].tDelayTimer = 0;
}

#undef tMainTask
#undef tPalIndex
#undef tDelayBefore
#undef tDelay
#undef tDelayTimer

static void NewGameBirchSpeech_ShowRivalNameMenu(void)
{
    DrawMainMenuWindowBorder(&sNewGameBirchSpeechTextWindows[2], 0xF3, 2);
    FillWindowPixelBuffer(2, PIXEL_FILL(1));
    PrintMenuTable(2, ARRAY_COUNT(sMenuActions_RivalName), sMenuActions_RivalName);
    InitMenuInUpperLeftCornerNormal(2, ARRAY_COUNT(sMenuActions_RivalName), 0);
    PutWindowTilemap(2);
    CopyWindowToVram(2, COPYWIN_FULL);
}

static void NewGameBirchSpeech_ClearMenuWindowTilemap(u8 bg, u8 x, u8 y, u8 width, u8 height, u8 unused)
{
    FillBgTilemapBufferRect(bg, 0, x + 255, y + 255, width + 2, height + 2, 2);
}

static void NewGameBirchSpeech_ClearMenuWindow(u8 windowId, bool8 copyToVram)
{
    CallWindowFunction(windowId, NewGameBirchSpeech_ClearMenuWindowTilemap);
    FillWindowPixelBuffer(windowId, PIXEL_FILL(1));
    ClearWindowTilemap(windowId);
    if (copyToVram == TRUE)
        CopyWindowToVram(windowId, COPYWIN_FULL);
}

void NewGameBirchSpeech_SetDefaultPlayerName(u8 nameId)
{
    const u8 *name;
    u8 i;

    if (gSaveBlock2Ptr->playerGender == MALE)
        name = sMalePresetNames[nameId];
    else
        name = sFemalePresetNames[nameId];
    for (i = 0; i < PLAYER_NAME_LENGTH; i++)
        gSaveBlock2Ptr->playerName[i] = name[i];
    gSaveBlock2Ptr->playerName[PLAYER_NAME_LENGTH] = EOS;
}

static void CreateMainMenuErrorWindow(const u8 *str)
{
    FillWindowPixelBuffer(7, PIXEL_FILL(1));
    AddTextPrinterParameterized(7, FONT_NORMAL, str, 0, 1, 2, 0);
    PutWindowTilemap(7);
    CopyWindowToVram(7, COPYWIN_GFX);
    DrawMainMenuWindowBorder(&sWindowTemplates_MainMenu[7], MAIN_MENU_BORDER_TILE, 2);
    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(9, DISPLAY_WIDTH - 9));
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(113, DISPLAY_HEIGHT - 1));
}

static void MainMenu_FormatSavegameText(void)
{
    MainMenu_FormatSavegamePlayer();
    MainMenu_FormatSavegamePokedex();
    MainMenu_FormatSavegameTime();
    MainMenu_FormatSavegameBadges();
}

static void MainMenu_FormatSavegamePlayer(void)
{
    StringExpandPlaceholders(gStringVar4, gText_ContinueMenuPlayer);
    AddTextPrinterParameterized3(2, FONT_NORMAL, 16, 16, sTextColor_MenuInfo, TEXT_SKIP_DRAW, gStringVar4);
    AddTextPrinterParameterized3(2, FONT_NORMAL, GetStringRightAlignXOffset(FONT_NORMAL, gSaveBlock2Ptr->playerName, 168), 16, sTextColor_MenuInfo, TEXT_SKIP_DRAW, gSaveBlock2Ptr->playerName);
}

static void MainMenu_FormatSavegameTime(void)
{
    u8 str[0x20];
    u8 *ptr;

    StringExpandPlaceholders(gStringVar4, gText_ContinueMenuTime);
    AddTextPrinterParameterized3(2, FONT_NORMAL, 16, 32, sTextColor_MenuInfo, TEXT_SKIP_DRAW, gStringVar4);
    ptr = ConvertIntToDecimalStringN(str, gSaveBlock2Ptr->playTimeHours, STR_CONV_MODE_LEFT_ALIGN, 3);
    *ptr = 0xF0;
    ConvertIntToDecimalStringN(ptr + 1, gSaveBlock2Ptr->playTimeMinutes, STR_CONV_MODE_LEADING_ZEROS, 2);
    AddTextPrinterParameterized3(2, FONT_NORMAL, GetStringRightAlignXOffset(FONT_NORMAL, str, 168), 32, sTextColor_MenuInfo, TEXT_SKIP_DRAW, str);
}

static void MainMenu_FormatSavegamePokedex(void)
{
    u8 str[0x20];
    u16 dexCount;
    u8 countType = SINNOH_DEX_ENABLED ? FLAG_GET_SEEN : FLAG_GET_CAUGHT;
    u8 yOffset = SINNOH_DEX_ENABLED ? 64 : 48;

  //Set Pokedex count to mons seen when Sinnoh Dex enabled to match Platinum  
    if (FlagGet(FLAG_SYS_POKEDEX_GET) == TRUE)
    {
        if (IsNationalPokedexEnabled())
            dexCount = GetNationalPokedexCount(countType);
        else 
            dexCount = GetRegionalPokedexCount(countType);

        StringExpandPlaceholders(gStringVar4, gText_ContinueMenuPokedex);
        AddTextPrinterParameterized3(2, FONT_NORMAL, 16, yOffset, sTextColor_MenuInfo, TEXT_SKIP_DRAW, gStringVar4);
        ConvertIntToDecimalStringN(str, dexCount, STR_CONV_MODE_LEFT_ALIGN, 4);
        AddTextPrinterParameterized3(2, FONT_NORMAL, GetStringRightAlignXOffset(FONT_NORMAL, str, 168), yOffset, sTextColor_MenuInfo, TEXT_SKIP_DRAW, str);
    }
}

static void MainMenu_FormatSavegameBadges(void)
{
    u8 str[0x20];
    u8 badgeCount = 0;
    u8 yOffset;
    u32 i;
    //Dex count is shown above badge count in Platinum
    if(SINNOH_DEX_ENABLED || FlagGet(FLAG_SYS_POKEDEX_GET) == FALSE) {
       yOffset = 48;
    }
    else {
       yOffset = 64;
    }

    for (i = FLAG_BADGE01_GET; i < FLAG_BADGE01_GET + NUM_BADGES; i++)
    {
        if (FlagGet(i))
            badgeCount++;
    }
    StringExpandPlaceholders(gStringVar4, gText_ContinueMenuBadges);
    AddTextPrinterParameterized3(2, FONT_NORMAL, 16, yOffset, sTextColor_MenuInfo, TEXT_SKIP_DRAW, gStringVar4);
    ConvertIntToDecimalStringN(str, badgeCount, STR_CONV_MODE_LEADING_ZEROS, 1);
    AddTextPrinterParameterized3(2, FONT_NORMAL, GetStringRightAlignXOffset(FONT_NORMAL, str, 168), yOffset, sTextColor_MenuInfo, TEXT_SKIP_DRAW, str);
}

static void LoadMainMenuWindowFrameTiles(u8 bgId, u16 tileOffset)
{
    LoadBgTiles(bgId, GetWindowFrameTilesPal(gSaveBlock2Ptr->optionsWindowFrameType)->tiles, 0x120, tileOffset);
    LoadPalette(GetWindowFrameTilesPal(gSaveBlock2Ptr->optionsWindowFrameType)->pal, BG_PLTT_ID(2), PLTT_SIZE_4BPP);
} 

//Load standard platinum window frame and palette for main menu - intro will use user selected window frame and corresponding palette
static void LoadMainMenuStdWindowFrameTiles(u8 bgId, u16 tileOffset) 
{
  LoadBgTiles(bgId, sStdMainMenuTextWindow_Gfx, 0x120, tileOffset);
  LoadPalette(sStdMainMenuTextWindow_Pal, BG_PLTT_ID(2), PLTT_SIZE_4BPP);
  LoadPalette(sStdMainMenuTextWindow_Pal, BG_PLTT_ID(3), PLTT_SIZE_4BPP);
}

static void DrawMainMenuWindowBorder(const struct WindowTemplate *template, u16 baseTileNum, u8 paletteNum)
{
    u16 r9 = 1 + baseTileNum;
    u16 r10 = 2 + baseTileNum;
    u16 sp18 = 3 + baseTileNum;
    u16 spC = 5 + baseTileNum;
    u16 sp10 = 6 + baseTileNum;
    u16 sp14 = 7 + baseTileNum;
    u16 r6 = 8 + baseTileNum;

    FillBgTilemapBufferRect(template->bg, baseTileNum, template->tilemapLeft - 1, template->tilemapTop - 1, 1, 1, paletteNum);
    FillBgTilemapBufferRect(template->bg, r9, template->tilemapLeft, template->tilemapTop - 1, template->width, 1, paletteNum);
    FillBgTilemapBufferRect(template->bg, r10, template->tilemapLeft + template->width, template->tilemapTop - 1, 1, 1, paletteNum);
    FillBgTilemapBufferRect(template->bg, sp18, template->tilemapLeft - 1, template->tilemapTop, 1, template->height, paletteNum);
    FillBgTilemapBufferRect(template->bg, spC, template->tilemapLeft + template->width, template->tilemapTop, 1, template->height, paletteNum);
    FillBgTilemapBufferRect(template->bg, sp10, template->tilemapLeft - 1, template->tilemapTop + template->height, 1, 1, paletteNum);
    FillBgTilemapBufferRect(template->bg, sp14, template->tilemapLeft, template->tilemapTop + template->height, template->width, 1, paletteNum);
    FillBgTilemapBufferRect(template->bg, r6, template->tilemapLeft + template->width, template->tilemapTop + template->height, 1, 1, paletteNum);
    CopyBgTilemapBufferToVram(template->bg);
}

static void ClearMainMenuWindowTilemap(const struct WindowTemplate *template)
{
    FillBgTilemapBufferRect(template->bg, 0, template->tilemapLeft - 1, template->tilemapTop - 1, template->tilemapLeft + template->width + 1, template->tilemapTop + template->height + 1, 2);
    CopyBgTilemapBufferToVram(template->bg);
}

static void NewGameBirchSpeech_ClearWindow(u8 windowId)
{
    u8 bgColor = GetFontAttribute(FONT_NORMAL, FONTATTR_COLOR_BACKGROUND);
    u8 maxCharWidth = GetFontAttribute(FONT_NORMAL, FONTATTR_MAX_LETTER_WIDTH);
    u8 maxCharHeight = GetFontAttribute(FONT_NORMAL, FONTATTR_MAX_LETTER_HEIGHT);
    u8 winWidth = GetWindowAttribute(windowId, WINDOW_WIDTH);
    u8 winHeight = GetWindowAttribute(windowId, WINDOW_HEIGHT);

    FillWindowPixelRect(windowId, bgColor, 0, 0, maxCharWidth * winWidth, maxCharHeight * winHeight);
    CopyWindowToVram(windowId, COPYWIN_GFX);
}

static void NewGameBirchSpeech_WaitForThisIsPokemonText(struct TextPrinterTemplate *printer, u16 renderCmd)
{
    // Wait for Birch's "This is a Pokémon" text to reach the pause
    // Then start the PokéBall release (if it hasn't been started already)
    if (*(printer->currentChar - 2) == EXT_CTRL_CODE_PAUSE && !sStartedPokeBallTask)
    {
        sStartedPokeBallTask = TRUE;
        CreateTask(Task_NewGameBirchSpeechSub_InitPokeBall, 0);
    }
}

void CreateYesNoMenuParameterized(u8 x, u8 y, u16 baseTileNum, u16 baseBlock, u8 yesNoPalNum, u8 winPalNum)
{
    struct WindowTemplate template = CreateWindowTemplate(0, x + 1, y + 1, 5, 4, winPalNum, baseBlock);
    CreateYesNoMenu(&template, baseTileNum, yesNoPalNum, 0);
}

static void Task_NewGameBirchSpeech_ReturnFromNamingScreenShowTextbox(u8 taskId)
{
    if (gTasks[taskId].tTimer-- <= 0)
    {
        DrawDialogFrameWithCustomTile(0, TRUE, BIRCH_DLG_BASE_TILE_NUM);
        gTasks[taskId].func = Task_NewGameBirchSpeech_SoItsPlayerName;
    }
}

static void Task_NewGameBirchSpeech_ReturnFromRivalNamingScreenShowTextbox(u8 taskId)
{
    if (gTasks[taskId].tTimer-- <= 0)
    {
        DrawDialogFrameWithCustomTile(0, TRUE, BIRCH_DLG_BASE_TILE_NUM);
        gTasks[taskId].func = Task_NewGameBirchSpeech_SoItsRivalName;
    }
}

#undef tTimer
