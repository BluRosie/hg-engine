#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    UpdateVar OPCODE_FLAG_ON, BSCRIPT_VAR_BATTLE_STATUS, BATTLE_STATUS_NO_BLINK
    Popup POPUP_TYPE_ITEM, BATTLER_CATEGORY_ATTACKER
    Call BATTLE_SUBSCRIPT_UPDATE_HP
    //{0} lost some of its HP!
    PrintMessage 1607, TAG_NICKNAME, BATTLER_CATEGORY_ATTACKER
    Wait
    WaitButtonABTime 30
    CompareVarToValue OPCODE_FLAG_NOT, BSCRIPT_VAR_BATTLE_STATUS, BATTLE_STATUS_FAINTED, _end
    Call BATTLE_SUBSCRIPT_FAINT_MON

_end:
    End
