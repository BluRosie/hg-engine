#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    TryKnockOff _stickyHold
    PrintBufferedMessage
    Wait
    WaitButtonABTime 30
    End

_stickyHold:
    Popup POPUP_TYPE_ABILITY, BATTLER_CATEGORY_DEFENDER
    PrintBufferedMessage
    Wait
    WaitButtonABTime 30
    End
