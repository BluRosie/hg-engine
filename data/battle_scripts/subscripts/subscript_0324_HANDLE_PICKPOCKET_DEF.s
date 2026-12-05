#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    Popup POPUP_TYPE_ABILITY, BATTLER_CATEGORY_MSG_BATTLER_TEMP
    PlayMoveAnimation BATTLER_CATEGORY_ATTACKER
    Wait
    // {0} had its {1} stolen!
    PrintBufferedMessage
    Wait
    WaitButtonABTime 30
    End
