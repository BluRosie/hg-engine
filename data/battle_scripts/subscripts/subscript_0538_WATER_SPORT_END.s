#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    SetFieldCondition2 OPCODE_FLAG_OFF, FIELD_CONDITION_2_WATER_SPORT
    // The effects of Water Sport have faded.
    PrintMessage 1824, TAG_NONE
    Wait
    WaitButtonABTime 30
    End
