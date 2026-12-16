#ifndef GUARD_POKETCH_H
#define GUARD_POKETCH_H

#include "constants/poketch.h"

bool32 TryOpenPoketch(void);
void PoketchIncrementStepCount(void);
bool32 IsPoketchAppInstalled(enum PoketchApp app);

#endif // GUARD_POKETCH_H
