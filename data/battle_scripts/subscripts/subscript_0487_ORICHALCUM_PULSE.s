#include "constants/battle_constants.h"
.include "battle_commands.inc"

.data

_Start:
    // From Drought
    CompareVarToValue OPCODE_FLAG_SET, BSCRIPT_VAR_FIELD_CONDITION, FIELD_CONDITION_EXTREMELY_HARSH_SUNLIGHT, _PreventWeatherChange
    CompareVarToValue OPCODE_FLAG_SET, BSCRIPT_VAR_FIELD_CONDITION, FIELD_CONDITION_HEAVY_RAIN, _PreventWeatherChange
    CompareVarToValue OPCODE_FLAG_SET, BSCRIPT_VAR_FIELD_CONDITION, FIELD_CONDITION_STRONG_WINDS, _PreventWeatherChange
    Popup POPUP_TYPE_ABILITY, BATTLER_CATEGORY_ABILITY_MON
    CompareVarToValue OPCODE_FLAG_SET, BSCRIPT_VAR_FIELD_CONDITION, FIELD_CONDITION_SUN_ALL, _AlreadySunny
    CompareVarToValue OPCODE_FLAG_SET, BSCRIPT_VAR_FIELD_CONDITION, FIELD_CONDITION_OVERWORLD_WEATHER_ANY, _OverworldWeather
    PlayBattleAnimation BATTLER_CATEGORY_PLAYER, BATTLE_ANIMATION_WEATHER_SUN
    Wait
    // Orichalcum Pulse will still show the "The sunlight is harsh!" message before showing the unique message
    Call BATTLE_SUBSCRIPT_HANDLE_SUN_TEMPORARY
    // {0} turned the sunlight harsh, sending its ancient pulse into a frenzy!
    PrintMessage 1695, TAG_NICKNAME, BATTLER_CATEGORY_ABILITY_MON
    Wait
    WaitButtonABTime 30
    End

_AlreadySunny:
    // {0} basked in the sunlight, sending its ancient pulse into a frenzy!
    PrintMessage 1698, TAG_NICKNAME, BATTLER_CATEGORY_ABILITY_MON
    Wait
    WaitButtonABTime 30
    End

_OverworldWeather:
    // But it failed!
    PrintMessage 796, TAG_NONE
    Wait
    WaitButtonABTime 30
    End

_PreventWeatherChange:
    // Does not print basked in sunlight message when there is extremely harsh sunlight
    Call BATTLE_SUBSCRIPT_PREVENT_CHANGING_WEATHER
    End
