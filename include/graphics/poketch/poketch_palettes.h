#ifndef GUARD_POKETCH_PALETTES_H
#define GUARD_POKETCH_PALETTES_H

// Four LCD colors per Kecleon theme, derived from the supplied Platinum palette reference.
static const u16 sPoketchThemePalettes[8][4] = {
    // GREEN
    { 0x3ACE, 0x2A0A, 0x1947, 0x0CA2 },
    // YELLOW
    { 0x3AD7, 0x2210, 0x1949, 0x0884 },
    // ORANGE
    { 0x3658, 0x1D91, 0x150A, 0x0885 },
    // RED
    { 0x39DB, 0x2535, 0x108C, 0x0844 },
    // PURPLE
    { 0x59D4, 0x414F, 0x28C9, 0x1044 },
    // BLUE
    { 0x7E31, 0x5D48, 0x34E7, 0x1062 },
    // TURQUOISE
    { 0x62EB, 0x4604, 0x3162, 0x0464 },
    // WHITE
    { 0x5294, 0x3DEF, 0x294A, 0x0C63 },
};

#define POKETCH_FEMALE_ACCENT_COLOR 0x415F
#define POKETCH_MALE_ACCENT_COLOR   0x5E09

#endif // GUARD_POKETCH_PALETTES_H
