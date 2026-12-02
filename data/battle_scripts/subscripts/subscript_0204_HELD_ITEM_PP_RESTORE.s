#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    PlayBattleAnimation BATTLER_CATEGORY_MSG_TEMP, BATTLE_ANIMATION_HELD_ITEM
    Wait
    CheckAbility CHECK_OPCODE_NOT_HAVE, BATTLER_CATEGORY_MSG_TEMP, ABILITY_RIPEN, _restorePP
    AbilityPopup BATTLER_CATEGORY_MSG_TEMP

_restorePP:
    // {0} restored {2}’s PP using its {1}!
    PrintMessage 902, TAG_NICKNAME_ITEM_MOVE, BATTLER_CATEGORY_MSG_TEMP, BATTLER_CATEGORY_MSG_TEMP, BATTLER_CATEGORY_MSG_TEMP
    Wait 
    WaitButtonABTime 30
    Call BATTLE_SUBSCRIPT_CHEEK_POUCH
    Call BATTLE_SUBSCRIPT_PLUCK_CHECK
    End  
