#include "types.h"

#include "constants/battle_script_constants.h"
#include "constants/hold_item_effects.h"

#include "battle.h"
#include "pokemon.h"
#include "system.h"

BOOL btl_scr_cmd_114_stuffCheeks(void *bsys, struct BattleStruct *ctx)
{
    IncrementBattleScriptPtr(ctx, 1);
    u32 failAddress = read_battle_script_param(ctx);

    u32 script = 0;
    // stuff cheeks already made sure there is a berry
    u32 itemHeldEffect = HeldItemHoldEffectGet(ctx, ctx->attack_client);
    u32 boost = HeldItemAtkGet(ctx, ctx->attack_client, ATK_CHECK_NORMAL);
    // TODO: ripen

    switch (itemHeldEffect) {
    case HOLD_EFFECT_HP_RESTORE: // oran berry
        ctx->hp_calc_work = boost;
        script = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        break;
    case HOLD_EFFECT_HP_PCT_RESTORE: // sitrus berry
        ctx->hp_calc_work = BattleDamageDivide(ctx->battlemon[ctx->attack_client].maxhp * boost, 100);
        script = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        break;
    case HOLD_EFFECT_PRZ_RESTORE: // cheri berry
        if (ctx->battlemon[ctx->attack_client].condition & STATUS_PARALYSIS) {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_PRZ_RESTORE;
        }
        break;
    case HOLD_EFFECT_SLP_RESTORE: // chesto berry
        if (ctx->battlemon[ctx->attack_client].condition & STATUS_SLEEP) {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_SLP_RESTORE;
        }
        break;
    case HOLD_EFFECT_PSN_RESTORE: // pecha berry
        if (ctx->battlemon[ctx->attack_client].condition & STATUS_POISON_ALL) {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_PSN_RESTORE;
        }
        break;
    case HOLD_EFFECT_BRN_RESTORE: // rawst berry
        if (ctx->battlemon[ctx->attack_client].condition & STATUS_BURN) {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_BRN_RESTORE;
        }
        break;
    case HOLD_EFFECT_FRZ_RESTORE: // aspear berry
        if (ctx->battlemon[ctx->attack_client].condition & STATUS_FREEZE) {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_FRZ_RESTORE;
        }
        break;
    case HOLD_EFFECT_PP_RESTORE: // leppa berry
    {
        int index;
        for (index = 0; index < CLIENT_MAX; index++) {
            if (ctx->battlemon[ctx->attack_client].move[index] && !ctx->battlemon[ctx->attack_client].pp[index]) {
                break;
            }
        }
        if (index != CLIENT_MAX) {
            BattleMon_AddVar(&ctx->battlemon[ctx->attack_client], BMON_DATA_CUR_PP_1 + index, boost);
            CopyBattleMonToPartyMon(bsys, ctx, ctx->attack_client);
            ctx->waza_work = ctx->battlemon[ctx->attack_client].move[index];
            script = BATTLE_SUBSCRIPT_HELD_ITEM_PP_RESTORE;
        }
        break;
    }
    case HOLD_EFFECT_CONFUSE_RESTORE: // persim berry
        if (ctx->battlemon[ctx->attack_client].condition2 & STATUS2_CONFUSION) {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_CNF_RESTORE;
        }
        break;
    case HOLD_EFFECT_STATUS_RESTORE: // lum berry
        if ((ctx->battlemon[ctx->attack_client].condition & STATUS_ALL) || (ctx->battlemon[ctx->attack_client].condition2 & STATUS2_CONFUSION)) {
            if (ctx->battlemon[ctx->attack_client].condition & STATUS_PARALYSIS) {
                script = BATTLE_SUBSCRIPT_HELD_ITEM_PRZ_RESTORE;
            }
            if (ctx->battlemon[ctx->attack_client].condition & STATUS_SLEEP) {
                script = BATTLE_SUBSCRIPT_HELD_ITEM_SLP_RESTORE;
            }
            if (ctx->battlemon[ctx->attack_client].condition & STATUS_POISON_ALL) {
                script = BATTLE_SUBSCRIPT_HELD_ITEM_PSN_RESTORE;
            }
            if (ctx->battlemon[ctx->attack_client].condition & STATUS_BURN) {
                script = BATTLE_SUBSCRIPT_HELD_ITEM_BRN_RESTORE;
            }
            if (ctx->battlemon[ctx->attack_client].condition & STATUS_FREEZE) {
                script = BATTLE_SUBSCRIPT_HELD_ITEM_FRZ_RESTORE;
            }
            if (ctx->battlemon[ctx->attack_client].condition2 & STATUS2_CONFUSION) {
                script = BATTLE_SUBSCRIPT_HELD_ITEM_CNF_RESTORE;
            }
            if ((ctx->battlemon[ctx->attack_client].condition & STATUS_ALL) && (ctx->battlemon[ctx->attack_client].condition2 & STATUS2_CONFUSION)) {
                script = BATTLE_SUBSCRIPT_HELD_ITEM_MULTI_RESTORE;
            }
        }
        break;
    case HOLD_EFFECT_HP_RESTORE_SPICY: // figy berry
        ctx->hp_calc_work = BattleDamageDivide(ctx->battlemon[ctx->attack_client].maxhp, boost);
        ctx->msg_work = 0;
        if (GetFlavorPreferenceFromPID(ctx->battlemon[ctx->attack_client].personal_rnd, FLAVOR_SPICY) == -1) {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
        } else {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        }
        break;
    case HOLD_EFFECT_HP_RESTORE_DRY: // wiki berry
        ctx->hp_calc_work = BattleDamageDivide(ctx->battlemon[ctx->attack_client].maxhp, boost);
        ctx->msg_work = 1;
        if (GetFlavorPreferenceFromPID(ctx->battlemon[ctx->attack_client].personal_rnd, FLAVOR_DRY) == -1) {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
        } else {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        }
        break;
    case HOLD_EFFECT_HP_RESTORE_SWEET: // mago berry
        ctx->hp_calc_work = BattleDamageDivide(ctx->battlemon[ctx->attack_client].maxhp, boost);
        ctx->msg_work = 2;
        if (GetFlavorPreferenceFromPID(ctx->battlemon[ctx->attack_client].personal_rnd, FLAVOR_SWEET) == -1) {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
        } else {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        }
        break;
    case HOLD_EFFECT_HP_RESTORE_BITTER: // aguav berry
        ctx->hp_calc_work = BattleDamageDivide(ctx->battlemon[ctx->attack_client].maxhp, boost);
        ctx->msg_work = 3;
        if (GetFlavorPreferenceFromPID(ctx->battlemon[ctx->attack_client].personal_rnd, FLAVOR_BITTER) == -1) {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
        } else {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        }
        break;
    case HOLD_EFFECT_HP_RESTORE_SOUR: // iapapa berry
        ctx->hp_calc_work = BattleDamageDivide(ctx->battlemon[ctx->attack_client].maxhp, boost);
        ctx->msg_work = 4;
        if (GetFlavorPreferenceFromPID(ctx->battlemon[ctx->attack_client].personal_rnd, FLAVOR_SOUR) == -1) {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
        } else {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        }
        break;
    case HOLD_EFFECT_PINCH_ATK_UP: // liechi berry
        if (ctx->battlemon[ctx->attack_client].states[1] < BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE) {
            ctx->msg_work = 1;
            script = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
        }
        break;
    case HOLD_EFFECT_PINCH_DEF_UP: // ganlon berry
        if (ctx->battlemon[ctx->attack_client].states[2] < BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE) {
            ctx->msg_work = 2;
            script = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
        }
        break;
    case HOLD_EFFECT_PINCH_SPEED_UP: // salac berry
        if (ctx->battlemon[ctx->attack_client].states[3] < BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE) {
            ctx->msg_work = 3;
            script = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
        }
        break;
    case HOLD_EFFECT_PINCH_SPATK_UP: // petaya berry
        if (ctx->battlemon[ctx->attack_client].states[4] < BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE) {
            ctx->msg_work = 4;
            script = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
        }
        break;
    case HOLD_EFFECT_PINCH_SPDEF_UP: // apicot berry
        if (ctx->battlemon[ctx->attack_client].states[5] < BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE) {
            ctx->msg_work = 5;
            script = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
        }
        break;
    case HOLD_EFFECT_PINCH_CRITRATE_UP: // lansat berry
        if (!(ctx->battlemon[ctx->attack_client].condition2 & STATUS2_FOCUS_ENERGY)) {
            script = BATTLE_SUBSCRIPT_HELD_ITEM_SHARPLY_RAISE_STAT;
        }
        break;
    case HOLD_EFFECT_PINCH_RANDOM_UP: // starf berry
    {
        int stat;
        for (stat = 0; stat < 5; stat++) {
            if (ctx->battlemon[ctx->attack_client].states[1 + stat] < BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE) {
                break;
            }
        }
        if (stat != 5) {
            do {
                stat = BattleRand(bsys) % 5;
            } while (ctx->battlemon[ctx->attack_client].states[1 + stat] == BATTLE_SUBSCRIPT_UPDATE_STAT_STAGE);
            ctx->msg_work = stat + 1;
            script = BATTLE_SUBSCRIPT_HELD_ITEM_SHARPLY_RAISE_STAT;
        }
    } break;
    // TODO: confirm these do nothing
    case HOLD_EFFECT_PINCH_PRIORITY: // custap
    case HOLD_EFFECT_RECOIL_PHYSICAL: // rowap
    case HOLD_EFFECT_RECOIL_SPECIAL: // jaboca
    case HOLD_EFFECT_PINCH_ACC_UP: // micle berry
    default:
        break;
    }

    if (itemHeldEffect != 0) {
        ctx->onceOnlyMoveConditionFlags[SanitizeClientForTeamAccess(bsys, ctx->attack_client)][ctx->sel_mons_no[ctx->attack_client]].berryEatenAndCanBelch = TRUE;
    }

    if (script) {
        ctx->temp_work = script;
        ctx->battlerIdTemp = ctx->attack_client;
    } else {
        IncrementBattleScriptPtr(ctx, failAddress);
    }

    return FALSE;
}
