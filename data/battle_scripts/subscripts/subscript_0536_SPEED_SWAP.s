#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    SetMoveConditionFlag MOVE_SPEED_SWAP, BATTLER_CATEGORY_DEFENDER
    // {0} switched Speed with its target!
    PrintMessage 1820, TAG_NICKNAME, BATTLER_CATEGORY_ATTACKER
    Wait
    WaitButtonABTime 30
    End
