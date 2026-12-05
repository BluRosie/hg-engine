#include "config.h"
#include "debug.h"
#include "types.h"

#include "constants/ability.h"
#include "constants/battle_message_constants.h"
#include "constants/battle_script_constants.h"
#include "constants/hold_item_effects.h"
#include "constants/item.h"
#include "constants/move_effects.h"
#include "constants/moves.h"
#include "constants/species.h"
#include "constants/weather_numbers.h"

#include "battle.h"
#include "pokemon.h"
#include "save.h"

BOOL StatStageAbilityCheck(struct BattleStruct *sp, int client, u32 ability);

/**
 *  @brief script command to set up the stat boost animation/message
 *
 *  @param bw battle work structure
 *  @param sp global battle structure
 *  @return FALSE
 */
BOOL __attribute__((section(".init"))) btl_scr_cmd_33_statbuffchange(void *bw, struct BattleStruct *sp)
{
    // debug_printf("in btl_scr_cmd_33_statbuffchange %d\n", sp->state_client);
    int address1;
    int address2;
    int address3;
    int abilityBlockAddress;
    int abilityBlockAbilityAddress;
    int abilityBlockNoPopupAddress;
    int stattochange;
    int statchange;
    int flag;
    struct BattlePokemon *battlemon = &sp->battlemon[sp->state_client];

    IncrementBattleScriptPtr(sp, 1);

    address1 = read_battle_script_param(sp);
    address2 = read_battle_script_param(sp);
    address3 = read_battle_script_param(sp);
    abilityBlockAddress = read_battle_script_param(sp);
    abilityBlockAbilityAddress = read_battle_script_param(sp);
    abilityBlockNoPopupAddress = read_battle_script_param(sp);

    flag = 0;

    sp->server_status_flag &= ~(SERVER_STATUS_FLAG_STAT_CHANGE_NEGATIVE);

    // debug_printf("\naddeffect_param: %d\n", sp->addeffect_param);

    // 6 steps up
    if (sp->addeffect_param == MOVE_SUBSCRIPT_PTR_BOOST_STATS_SPEED_UP_6) {
        stattochange = STAT_SPEED - STAT_ATTACK;
        statchange = 6;
        sp->temp_work = STATUS_EFF_UP;
        // debug_printf("6 steps up\n");
    }
    // 3 steps down
    else if (sp->addeffect_param >= MOVE_SUBSCRIPT_PTR_ATTACK_DOWN_3_STAGES) {
        stattochange = sp->addeffect_param - MOVE_SUBSCRIPT_PTR_ATTACK_DOWN_3_STAGES;
        statchange = -3;
        sp->temp_work = STATUS_EFF_DOWN;
        // debug_printf("3 steps down\n");
    }
    // 3 steps up
    else if (sp->addeffect_param >= MOVE_SUBSCRIPT_PTR_ATTACK_UP_3_STAGES) {
        stattochange = sp->addeffect_param - MOVE_SUBSCRIPT_PTR_ATTACK_UP_3_STAGES;
        statchange = 3;
        sp->temp_work = STATUS_EFF_UP;
        // debug_printf("3 steps up\n");
    }
    // 2 steps down
    else if (sp->addeffect_param >= MOVE_SUBSCRIPT_PTR_ATTACK_DOWN_2_STAGES) {
        stattochange = sp->addeffect_param - MOVE_SUBSCRIPT_PTR_ATTACK_DOWN_2_STAGES;
        statchange = -2;
        sp->temp_work = STATUS_EFF_DOWN;
        // debug_printf("2 steps down\n");
    }
    // 2 steps up
    else if (sp->addeffect_param >= MOVE_SUBSCRIPT_PTR_ATTACK_UP_2_STAGES) {
        stattochange = sp->addeffect_param - MOVE_SUBSCRIPT_PTR_ATTACK_UP_2_STAGES;
        statchange = 2;
        sp->temp_work = STATUS_EFF_UP;
        // debug_printf("2 steps up\n");
    }
    // 1 step down
    else if (sp->addeffect_param >= MOVE_SUBSCRIPT_PTR_ATTACK_DOWN_1_STAGE) {
        stattochange = sp->addeffect_param - MOVE_SUBSCRIPT_PTR_ATTACK_DOWN_1_STAGE;
        statchange = -1;
        sp->temp_work = STATUS_EFF_DOWN;
        // debug_printf("1 step down\n");
    }
    // 1 step up
    else {
        stattochange = sp->addeffect_param - MOVE_SUBSCRIPT_PTR_ATTACK_UP_1_STAGE;
        statchange = 1;
        sp->temp_work = STATUS_EFF_UP;
        // debug_printf("1 step up\n");
    }

    if (sp->addeffect_type == SIDE_EFFECT_TYPE_HELD_ITEM && IS_ITEM_BERRY(sp->item_work)
        && GetBattlerAbility(sp, sp->state_client) == ABILITY_RIPEN) {
        statchange *= 2;
    }

    if (StatStageAbilityCheck(sp, sp->state_client, ABILITY_SIMPLE)) {
        statchange *= 2;
    }

    if (StatStageAbilityCheck(sp, sp->state_client, ABILITY_CONTRARY)) {
        // statchange
        statchange = -statchange;

        // sp->temp_work
        if (sp->temp_work == STATUS_EFF_UP) {
            sp->temp_work = STATUS_EFF_DOWN;
        } else if (sp->temp_work == STATUS_EFF_DOWN) {
            sp->temp_work = STATUS_EFF_UP;
        }
    }

    // try and handle defiant lol
    if ((GetBattlerAbility(sp, sp->state_client) == ABILITY_DEFIANT || GetBattlerAbility(sp, sp->state_client) == ABILITY_COMPETITIVE)
        && sp->oneSelfFlag[sp->state_client].defiant_flag == 0
        && statchange < 0
        && (HeldItemHoldEffectGet(sp, sp->state_client) != HOLD_EFFECT_PREVENT_STAT_DROPS)
        && (sp->addeffect_type == SIDE_EFFECT_TYPE_STICKY_WEB
            || sp->addeffect_type == SIDE_EFFECT_TYPE_CONTACT_PROTECTED
            || sp->addeffect_type == SIDE_EFFECT_TYPE_OCTOLOCK
            || sp->addeffect_type == SIDE_EFFECT_TYPE_SYRUP_BOMB
            || (sp->state_client != sp->attack_client // can't raise own stats
                && sp->state_client != BattleWorkPartnerClientNoGet(bw, sp->attack_client) // can't raise partner's stats
                && ((sp->waza_status_flag & WAZA_STATUS_FLAG_NO_OUT) == 0)
                && ((sp->server_status_flag & SERVER_STATUS_FLAG_x20) == 0)))) {
        sp->oneSelfFlag[sp->state_client].defiant_flag = 1;
    } else {
        sp->oneSelfFlag[sp->state_client].defiant_flag = 0;
    }

    // debug_printf("statchange: %d\n", statchange);
    // debug_printf("stattochange: %d\n", stattochange);

    if (statchange > 0) {
        if (battlemon->states[STAT_ATTACK + stattochange] == 12) {
            sp->server_status_flag |= SERVER_STATUS_FLAG_STAT_CHANGE_NEGATIVE;

            if ((sp->addeffect_type == SIDE_EFFECT_TYPE_INDIRECT)
                || (sp->addeffect_type == SIDE_EFFECT_TYPE_ABILITY)) {
                IncrementBattleScriptPtr(sp, address2);
                sp->oneSelfFlag[sp->state_client].defiant_flag = 0;
                return FALSE;
            } else {
                sp->mp.id = BATTLE_MSG_STAT_WONT_GO_HIGHER;
                sp->mp.tag = TAG_NICKNAME_STAT;
                sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                sp->mp.param[1] = STAT_ATTACK + stattochange;
                sp->oneSelfFlag[sp->state_client].defiant_flag = 0;
                IncrementBattleScriptPtr(sp, address1);
                return FALSE;
            }
        } else {
            // Cap stat change here so that message below is correct
            if (battlemon->states[STAT_ATTACK + stattochange] + statchange > 12) {
                // debug_printf("\n\nCapped\n\n");
                statchange = 12 - battlemon->states[STAT_ATTACK + stattochange];
            }
            if (sp->addeffect_type == SIDE_EFFECT_TYPE_ABILITY) {
                switch (statchange) {
                case 1:
                    sp->mp.id = BATTLE_MSG_STAT_RAISED;
                    break;
                case 2:
                    sp->mp.id = BATTLE_MSG_STAT_RAISED_SHARPLY;
                    break;
                default:
                    sp->mp.id = BATTLE_MSG_STAT_RAISED_DRASTICALLY;
                    break;
                }
                sp->mp.tag = TAG_NICKNAME_STAT;
                sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                sp->mp.param[1] = STAT_ATTACK + stattochange;
            } else if (sp->addeffect_type == SIDE_EFFECT_TYPE_HELD_ITEM) {
                switch (statchange) {
                case 1:
                    sp->mp.id = BATTLE_MSG_ITEM_RAISED_STAT;
                    break;
                case 2:
                    sp->mp.id = BATTLE_MSG_ITEM_SHARPLY_RAISED_STAT;
                    break;
                default:
                    sp->mp.id = BATTLE_MSG_ITEM_DRASTICALLY_RAISED_STAT;
                    break;
                }
                sp->mp.tag = TAG_NICKNAME_ITEM_STAT;
                sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                sp->mp.param[1] = sp->item_work;
                sp->mp.param[2] = STAT_ATTACK + stattochange;
            } else {
                switch (statchange) {
                case 1:
                    sp->mp.id = BATTLE_MSG_STAT_RAISED;
                    break;
                case 2:
                    sp->mp.id = BATTLE_MSG_STAT_RAISED_SHARPLY;
                    break;
                default:
                    sp->mp.id = BATTLE_MSG_STAT_RAISED_DRASTICALLY;
                    break;
                }
                sp->mp.tag = TAG_NICKNAME_STAT;
                sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                sp->mp.param[1] = STAT_ATTACK + stattochange;
            }
            battlemon->states[STAT_ATTACK + stattochange] += statchange;
            if (battlemon->states[STAT_ATTACK + stattochange] > 12) {
                battlemon->states[STAT_ATTACK + stattochange] = 12;
            }
        }
    } else {
        // Cap stat change here so that message below is correct
        if (battlemon->states[STAT_ATTACK + stattochange] + statchange < 0) {
            // debug_printf("\n\nCapped\n\n");
            statchange = -battlemon->states[STAT_ATTACK + stattochange];
        }
        // debug_printf("sp->addeffect_flag: %d\n", sp->addeffect_flag);
        if ((sp->addeffect_flag & SIDE_EFFECT_NO_ABILITY) == 0) {
            // debug_printf("move check\n");
            if (sp->attack_client != sp->state_client
                && sp->addeffect_type != SIDE_EFFECT_TYPE_ABILITY
                && sp->addeffect_type != SIDE_EFFECT_TYPE_PRINT_WORK_ABILITY) {
                // infiltrator bypasses mist
                if (sp->scw[IsClientEnemy(bw, sp->state_client)].mistCount && GetBattlerAbility(sp, sp->attack_client) != ABILITY_INFILTRATOR) {
                    sp->mp.id = BATTLE_MSG_PROTECTED_BY_MIST;
                    sp->mp.tag = TAG_NICKNAME;
                    sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                    flag = 1;
                } else if ((StatStageAbilityCheck(sp, sp->state_client, ABILITY_FLOWER_VEIL) == TRUE
                               || StatStageAbilityCheck(sp, BATTLER_ALLY(sp->state_client), ABILITY_FLOWER_VEIL) == TRUE) // any enemy has flower veil (accounting for mold breaker, otherwise would just CheckSideAbility)
                    && HasType(sp, sp->state_client, TYPE_GRASS)) // and target has grass type
                {
                    if (sp->addeffect_type == SIDE_EFFECT_TYPE_ABILITY) {
                        sp->mp.id = BATTLE_MSG_FLOWER_VEIL_PETALS;
                        sp->mp.tag = TAG_NICKNAME;
                        sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                    }
                    flag = 1;
                } else if ((StatStageAbilityCheck(sp, sp->state_client, ABILITY_CLEAR_BODY) == TRUE)
                    || (StatStageAbilityCheck(sp, sp->state_client, ABILITY_WHITE_SMOKE) == TRUE)
                    || (GetBattlerAbility(sp, sp->state_client) == ABILITY_FULL_METAL_BODY)) // Full Metal Body cannot be ignored
                {
                    sp->mp.id = BATTLE_MSG_STATS_NOT_LOWERED;
                    sp->mp.tag = TAG_NICKNAME;
                    sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                    flag = 3;
                } else if (HeldItemHoldEffectGet(sp, sp->state_client) == HOLD_EFFECT_PREVENT_STAT_DROPS && sp->temp_work == STATUS_EFF_DOWN) {
                    statchange = 0;
                    sp->mp.id = BATTLE_MSG_ITEM_PREVENTS_STAT_LOSS;
                    sp->mp.tag = TAG_NICKNAME_ITEM_STAT;
                    sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                    sp->mp.param[1] = CreateNicknameTag(sp, GetBattleMonItem(sp, sp->state_client));
                    sp->mp.param[2] = STAT_ATTACK + stattochange;
                    flag = 1;
                } else if ((StatStageAbilityCheck(sp, sp->state_client, ABILITY_HYPER_CUTTER) == TRUE) && ((STAT_ATTACK + stattochange) == STAT_ATTACK)) {
                    sp->mp.id = BATTLE_MSG_ATTACK_NOT_LOWERED;
                    sp->mp.tag = TAG_NICKNAME;
                    sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                    flag = 3;
                } else if ((StatStageAbilityCheck(sp, sp->state_client, ABILITY_BIG_PECKS) == TRUE) && ((STAT_ATTACK + stattochange) == STAT_DEFENSE)) {
                    sp->mp.id = BATTLE_MSG_DEFENSE_NOT_LOWERED;
                    sp->mp.tag = TAG_NICKNAME;
                    sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                    flag = 3;
                } else if (((StatStageAbilityCheck(sp, sp->state_client, ABILITY_KEEN_EYE) == TRUE)
                               || (StatStageAbilityCheck(sp, sp->state_client, ABILITY_MINDS_EYE) == TRUE)
                               || (StatStageAbilityCheck(sp, sp->state_client, ABILITY_ILLUMINATE) == TRUE))
                    && ((STAT_ATTACK + stattochange) == STAT_ACCURACY)) {
                    sp->mp.id = BATTLE_MSG_ACCURACY_NOT_LOWERED;
                    sp->mp.tag = TAG_NICKNAME;
                    sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                    flag = 3;
                } else if (battlemon->states[STAT_ATTACK + stattochange] == 0) {
                    sp->server_status_flag |= SERVER_STATUS_FLAG_STAT_CHANGE_NEGATIVE;
                    if ((sp->addeffect_type == SIDE_EFFECT_TYPE_INDIRECT)
                        || (sp->addeffect_type == SIDE_EFFECT_TYPE_ABILITY)) {
                        sp->oneSelfFlag[sp->state_client].defiant_flag = 0;
                        IncrementBattleScriptPtr(sp, address2);
                        return FALSE;
                    } else {
                        sp->mp.id = BATTLE_MSG_STAT_WONT_GO_LOWER;
                        sp->mp.tag = TAG_NICKNAME_STAT;
                        sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                        sp->mp.param[1] = STAT_ATTACK + stattochange;
                        sp->oneSelfFlag[sp->state_client].defiant_flag = 0;
                        IncrementBattleScriptPtr(sp, address1);
                        return FALSE;
                    }
                } else if ((StatStageAbilityCheck(sp, sp->state_client, ABILITY_SHIELD_DUST) == TRUE)
                    && (sp->addeffect_type == SIDE_EFFECT_TYPE_INDIRECT)) {
                    flag = 1;
                } else if (CheckSubstitute(sp, sp->state_client) == TRUE) {
                    flag = 2;
                }
            } else if (battlemon->states[STAT_ATTACK + stattochange] == 0) {
                sp->server_status_flag |= SERVER_STATUS_FLAG_STAT_CHANGE_NEGATIVE;
                if ((sp->addeffect_type == SIDE_EFFECT_TYPE_INDIRECT)
                    || (sp->addeffect_type == SIDE_EFFECT_TYPE_ABILITY)) {
                    sp->oneSelfFlag[sp->state_client].defiant_flag = 0;
                    IncrementBattleScriptPtr(sp, address2);
                    return FALSE;
                } else {
                    sp->mp.id = BATTLE_MSG_STAT_WONT_GO_LOWER;
                    sp->mp.tag = TAG_NICKNAME_STAT;
                    sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                    sp->mp.param[1] = STAT_ATTACK + stattochange;
                    sp->oneSelfFlag[sp->state_client].defiant_flag = 0;
                    IncrementBattleScriptPtr(sp, address1);
                    return FALSE;
                }
            }
            if (flag == 3) {
                sp->oneSelfFlag[sp->state_client].defiant_flag = 0;
                if (sp->addeffect_type == SIDE_EFFECT_TYPE_OCTOLOCK || sp->addeffect_type == SIDE_EFFECT_TYPE_SYRUP_BOMB) {
                    sp->ability_client = sp->state_client;
                    IncrementBattleScriptPtr(sp, abilityBlockAbilityAddress);
                } else {
                    IncrementBattleScriptPtr(sp, abilityBlockAddress);
                }
                return FALSE;
            }
            if ((flag == 2) && (sp->addeffect_type == SIDE_EFFECT_TYPE_DIRECT)) {
                sp->oneSelfFlag[sp->state_client].defiant_flag = 0;
                IncrementBattleScriptPtr(sp, address3);
                return FALSE;
            } else if ((flag) && (sp->addeffect_type == SIDE_EFFECT_TYPE_INDIRECT)) {
                sp->oneSelfFlag[sp->state_client].defiant_flag = 0;
                IncrementBattleScriptPtr(sp, address2);
                return FALSE;
            } else if (flag) {
                sp->oneSelfFlag[sp->state_client].defiant_flag = 0;
                IncrementBattleScriptPtr(sp, address1);
                return FALSE;
            }
        }
        if (sp->addeffect_type == SIDE_EFFECT_TYPE_ABILITY && sp->battlerIdTemp == sp->state_client) {
            // debug_printf("in self stat drop check\n");
            sp->mp.id = BATTLE_MSG_STAT_FELL;
            sp->mp.tag = TAG_NICKNAME_STAT;
            sp->mp.param[0] = CreateNicknameTag(sp, sp->battlerIdTemp);
            sp->mp.param[1] = STAT_ATTACK + stattochange;
        } else {
            // debug_printf("in ability checks\n");

            if (sp->addeffect_type == SIDE_EFFECT_TYPE_ABILITY || sp->addeffect_type == SIDE_EFFECT_TYPE_PRINT_WORK_ABILITY) {
                BOOL prevented = FALSE;
                BOOL noPopup = FALSE;
                int popupClient = sp->state_client;
                if (sp->scw[IsClientEnemy(bw, sp->state_client)].mistCount) {
                    sp->mp.id = BATTLE_MSG_PROTECTED_BY_MIST;
                    sp->mp.tag = TAG_NICKNAME;
                    sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                    prevented = TRUE;
                    noPopup = TRUE;
                } else if (CheckSideAbility(bw, sp, CHECK_ABILITY_SAME_SIDE_HP, sp->state_client, ABILITY_FLOWER_VEIL) != 0 && HasType(sp, sp->state_client, TYPE_GRASS)) // and target has grass type
                {
                    popupClient = (GetBattlerAbility(sp, sp->state_client) == ABILITY_FLOWER_VEIL) ? sp->state_client : BATTLER_ALLY(sp->state_client);
                    sp->mp.id = BATTLE_MSG_FLOWER_VEIL_PETALS;
                    sp->mp.tag = TAG_NICKNAME;
                    sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                    prevented = TRUE;
                } else if ((GetBattlerAbility(sp, sp->state_client) == ABILITY_CLEAR_BODY)
                    || (GetBattlerAbility(sp, sp->state_client) == ABILITY_WHITE_SMOKE)
                    || (GetBattlerAbility(sp, sp->state_client) == ABILITY_FULL_METAL_BODY)) {
                    sp->mp.id = BATTLE_MSG_STATS_NOT_LOWERED;
                    sp->mp.tag = TAG_NICKNAME;
                    sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                    prevented = TRUE;
                } else if (HeldItemHoldEffectGet(sp, sp->state_client) == HOLD_EFFECT_PREVENT_STAT_DROPS) {
                    sp->mp.id = BATTLE_MSG_ITEM_PREVENTS_STAT_LOSS;
                    sp->mp.tag = TAG_NICKNAME_ITEM_STAT;
                    sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                    sp->mp.param[1] = CreateNicknameTag(sp, GetBattleMonItem(sp, sp->state_client));
                    sp->mp.param[2] = STAT_ATTACK + stattochange;
                    prevented = TRUE;
                } else if ((GetBattlerAbility(sp, sp->state_client) == ABILITY_HYPER_CUTTER) && ((STAT_ATTACK + stattochange) == STAT_ATTACK)) {
                    sp->mp.id = BATTLE_MSG_ATTACK_NOT_LOWERED;
                    sp->mp.tag = TAG_NICKNAME;
                    sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                    prevented = TRUE;
                } else if ((GetBattlerAbility(sp, sp->state_client) == ABILITY_BIG_PECKS) && ((STAT_ATTACK + stattochange) == STAT_DEFENSE)) {
                    sp->mp.id = BATTLE_MSG_DEFENSE_NOT_LOWERED;
                    sp->mp.tag = TAG_NICKNAME;
                    sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                    prevented = TRUE;
                } else if (((GetBattlerAbility(sp, sp->state_client) == ABILITY_KEEN_EYE)
                               || (GetBattlerAbility(sp, sp->state_client) == ABILITY_MINDS_EYE)
                               || (GetBattlerAbility(sp, sp->state_client) == ABILITY_ILLUMINATE))
                    && ((STAT_ATTACK + stattochange) == STAT_ACCURACY)) {
                    sp->mp.id = BATTLE_MSG_ACCURACY_NOT_LOWERED;
                    sp->mp.tag = TAG_NICKNAME;
                    sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
                    prevented = TRUE;
                }

                if (prevented) {
                    sp->oneSelfFlag[sp->state_client].defiant_flag = 0;
                    sp->ability_client = popupClient;
                    IncrementBattleScriptPtr(sp, noPopup ? abilityBlockNoPopupAddress : abilityBlockAbilityAddress);
                    return FALSE;
                }
            }

            switch (statchange) {
            case -1:
                sp->mp.id = BATTLE_MSG_STAT_FELL;
                break;
            case -2:
                sp->mp.id = BATTLE_MSG_STAT_HARSHLY_FELL;
                break;
            default:
                sp->mp.id = BATTLE_MSG_STAT_LOWERED_SEVERELY;
                break;
            }
            sp->mp.tag = TAG_NICKNAME_STAT;
            sp->mp.param[0] = CreateNicknameTag(sp, sp->state_client);
            sp->mp.param[1] = STAT_ATTACK + stattochange;
        }

        battlemon->states[STAT_ATTACK + stattochange] += statchange;
        if (battlemon->states[STAT_ATTACK + stattochange] < 0) {
            battlemon->states[STAT_ATTACK + stattochange] = 0;
        }

        sp->moveConditionsFlags[sp->state_client].anyStatLoweredThisTurn = TRUE;
        sp->moveConditionsFlags[sp->state_client].ejectPackFlag = TRUE;
    }

    // debug_printf("Final: %d\n", battlemon->states[STAT_ATTACK + stattochange]);

    return 0;
}

BOOL StatStageAbilityCheck(struct BattleStruct *sp, int client, u32 ability)
{
    if (sp->addeffect_type == SIDE_EFFECT_TYPE_OCTOLOCK || sp->addeffect_type == SIDE_EFFECT_TYPE_SYRUP_BOMB) {
        return GetBattlerAbility(sp, client) == ability;
    }
    return MoldBreakerAbilityCheck(sp, sp->attack_client, client, ability);
}
