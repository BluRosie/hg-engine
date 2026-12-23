#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_000:
    Popup POPUP_TYPE_ITEM, BATTLER_CATEGORY_MSG_TEMP
    PlayBattleAnimation BATTLER_CATEGORY_MSG_TEMP, BATTLE_ANIMATION_HELD_ITEM
    Wait
    // {0}’s {1} snapped it out of confusion!
    PrintMessage 890, TAG_NICKNAME_ITEM, BATTLER_CATEGORY_MSG_TEMP, BATTLER_CATEGORY_MSG_TEMP
    Wait
    WaitButtonABTime 30
    UpdateMonData OPCODE_FLAG_OFF, BATTLER_CATEGORY_MSG_TEMP, BMON_DATA_STATUS2, STATUS2_CONFUSION
    Call BATTLE_SUBSCRIPT_CHEEK_POUCH
    Call BATTLE_SUBSCRIPT_PLUCK_CHECK
    End
