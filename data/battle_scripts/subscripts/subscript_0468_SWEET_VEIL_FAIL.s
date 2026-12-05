#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    PrintAttackMessage
    Wait
    WaitButtonABTime 30

    Popup POPUP_TYPE_ABILITY, BATTLER_CATEGORY_ABILITY_MON

    // {0} can’t fall asleep due to a veil of sweetness!
    PrintMessage 1594, TAG_NICKNAME, BATTLER_CATEGORY_MSG_BATTLER_TEMP
    Wait
    WaitButtonABTime 30
    End
