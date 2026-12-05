#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_Start:
    Popup POPUP_TYPE_ABILITY, BATTLER_CATEGORY_DEFENDER
    // {0} endured the hit!
    PrintMessage 445, TAG_NICKNAME, BATTLER_CATEGORY_DEFENDER
    Wait
    WaitButtonABTime 30
    End
