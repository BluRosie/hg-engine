#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    PlayBattleAnimation BATTLER_CATEGORY_MSG_TEMP, BATTLE_ANIMATION_HELD_ITEM
    Wait 
    UpdateVar OPCODE_FLAG_ON, BSCRIPT_VAR_BATTLE_STATUS, BATTLE_STATUS_NO_BLINK
    CompareVarToValue OPCODE_EQU, BSCRIPT_VAR_MSG_ITEM_TEMP, ITEM_BERRY_JUICE, _eatBerry
    CheckAbility CHECK_OPCODE_NOT_HAVE, BATTLER_CATEGORY_MSG_TEMP, ABILITY_RIPEN, _eatBerry
    AbilityPopup BATTLER_CATEGORY_MSG_TEMP

_eatBerry:
    Call BATTLE_SUBSCRIPT_UPDATE_HP
    // {0} restored its health using its {1}!
    PrintMessage 899, TAG_NICKNAME_ITEM, BATTLER_CATEGORY_MSG_TEMP, BATTLER_CATEGORY_MSG_TEMP
    Wait 
    WaitButtonABTime 30
    Call BATTLE_SUBSCRIPT_CHEEK_POUCH
    Call BATTLE_SUBSCRIPT_PLUCK_CHECK
    End 
