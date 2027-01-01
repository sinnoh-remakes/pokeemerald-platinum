#ifndef GUARD_CONFIG_START_MENU_H
#define GUARD_CONFIG_START_MENU_H

// Display Diamond/Pearl/Platinum-style icons beside Start Menu entries.
#define START_MENU_USE_ICONS             TRUE

// Layout settings used only when START_MENU_USE_ICONS is enabled.
#define START_MENU_ICON_WINDOW_OFFSET    2
#define START_MENU_ICON_TEXT_X           22
#define START_MENU_ICON_SPRITE_X         8
#define START_MENU_ICON_PALETTE_TAG      0x8654
#define START_MENU_FRAME_PALETTE_TAG     0x8655
#define START_MENU_ICON_SELECTED_OFFSET  7

//Diamond/Pearl/Platinum uses dark grey text for save info regardless of gender
#define SAVE_INFO_COLORED_GENDER_TEXT FALSE

#endif // GUARD_CONFIG_START_MENU_H
