#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    PrintAttackMessage
    Wait
    WaitButtonABTime 30
    Popup POPUP_TYPE_ABILITY, BATTLER_CATEGORY_MSG_TEMP
    // {0}’s Defense was not lowered!
    PrintMessage 1505, TAG_NICKNAME, BATTLER_CATEGORY_MSG_TEMP
    Wait
    WaitButtonABTime 30
    End
