#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    SetFieldCondition2 OPCODE_FLAG_ON, FIELD_CONDITION_2_MUD_SPORT
    // Electricity’s power was weakened!
    BufferMessage 587, TAG_NONE
    UpdateVar OPCODE_SET, BSCRIPT_VAR_SIDE_EFFECT_FLAGS_INDIRECT, MOVE_SIDE_EFFECT_ON_HIT|MOVE_SUBSCRIPT_PTR_PRINT_MESSAGE_AND_PLAY_ANIMATION
    End 
