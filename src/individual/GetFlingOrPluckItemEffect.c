#include "types.h"

#include "constants/battle_script_constants.h"

#include "battle.h"
#include "pokemon.h"

void GetFlingOrPluckItemEffect(struct BattleSystem *bsys, struct BattleStruct *ctx, int target, int effect, int mod, u16 item)
{
    BOOL ripened = IS_BERRY_RIPENED(ctx, target, item);

    ctx->flingScript = 0;
    ctx->flingData = 0;

    switch (effect) {
    case STEAL_EFFECT_RESTORE_HP:
    case STEAL_EFFECT_RESTORE_HP_PERCENT:
    case STEAL_EFFECT_RESTORE_SPICY:
    case STEAL_EFFECT_RESTORE_DRY:
    case STEAL_EFFECT_RESTORE_SWEET:
    case STEAL_EFFECT_RESTORE_BITTER:
    case STEAL_EFFECT_RESTORE_SOUR:
        if (ctx->battlemon[target].hp == (s32)ctx->battlemon[target].maxhp) {
            return;
        }
        break;
    default:
        break;
    }

    switch (effect) {
    case STEAL_EFFECT_RESTORE_HP: // Oran Berry
        ctx->flingData = mod;
        ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        break;
    case STEAL_EFFECT_RESTORE_HP_PERCENT: // Sitrus Berry
        ctx->flingData = BattleDamageDivide(ctx->battlemon[target].maxhp * mod, 100);
        ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        break;
    case STEAL_EFFECT_CURE_PARALYSIS: // Cheri Berry
        if (ctx->battlemon[target].condition & STATUS_PARALYSIS) {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_PRZ_RESTORE;
        }
        break;
    case STEAL_EFFECT_CURE_SLEEP: // Chesto Berry
        if (ctx->battlemon[target].condition & STATUS_SLEEP) {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_SLP_RESTORE;
        }
        break;
    case STEAL_EFFECT_CURE_POISON: // Pecha Berry
        if (ctx->battlemon[target].condition & STATUS_POISON_ALL) {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_PSN_RESTORE;
        }
        break;
    case STEAL_EFFECT_CURE_BURN: // Rawst Berry
        if (ctx->battlemon[target].condition & STATUS_BURN) {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_BRN_RESTORE;
        }
        break;
    case STEAL_EFFECT_CURE_FREEZE: // Aspear Berry
        if (ctx->battlemon[target].condition & STATUS_FREEZE) {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_FRZ_RESTORE;
        }
        break;
    case STEAL_EFFECT_RESTORE_PP: // Leppa Berry
    {
        int index;
        int missingPP = 0;
        // Gen 5+ restored first missing PP
        for (index = 0; index < 4; index++) { // 4 == MAX_MON_MOVES
            if (ctx->battlemon[target].move[index]) {
                missingPP = GetMoveMaxPP(ctx->battlemon[target].move[index], ctx->battlemon[target].pp_count[index]) - ctx->battlemon[target].pp[index];
                if (missingPP > 0) {
                    break;
                }
            }
        }
        if (index < 4) {
            if (ripened) {
                mod *= 2;
            }
            if (mod > missingPP) {
                mod = missingPP;
            }
            ctx->battlemon[target].pp[index] += mod;
            CopyBattleMonToPartyMon(bsys, ctx, target);
            ctx->waza_work = ctx->battlemon[target].move[index];
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_PP_RESTORE;
        }
        break;
    }
    case STEAL_EFFECT_CURE_CONFUSION: // Persim Berry
        if (ctx->battlemon[target].condition2 & STATUS2_CONFUSION) {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_CNF_RESTORE;
        }
        break;
    case STEAL_EFFECT_CURE_ALL: // Lum Berry
        if ((ctx->battlemon[target].condition & STATUS_ALL) || (ctx->battlemon[target].condition2 & STATUS2_CONFUSION)) {
            if (ctx->battlemon[target].condition & STATUS_PARALYSIS) {
                ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_PRZ_RESTORE;
            }
            if (ctx->battlemon[target].condition & STATUS_SLEEP) {
                ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_SLP_RESTORE;
            }
            if (ctx->battlemon[target].condition & STATUS_POISON_ALL) {
                ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_PSN_RESTORE;
            }
            if (ctx->battlemon[target].condition & STATUS_BURN) {
                ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_BRN_RESTORE;
            }
            if (ctx->battlemon[target].condition & STATUS_FREEZE) {
                ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_FRZ_RESTORE;
            }
            if (ctx->battlemon[target].condition2 & STATUS2_CONFUSION) {
                ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_CNF_RESTORE;
            }
            if ((ctx->battlemon[target].condition & STATUS_ALL) && (ctx->battlemon[target].condition2 & STATUS2_CONFUSION)) {
                ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_MULTI_RESTORE;
            }
        }
        break;
    case STEAL_EFFECT_RESTORE_SPICY: // Figy Berry
        ctx->flingData = BattleDamageDivide(ctx->battlemon[target].maxhp, mod);
        ctx->msg_work = FLAVOR_SPICY;
        if (GetFlavorPreferenceFromPID(ctx->battlemon[target].personal_rnd, FLAVOR_SPICY) == -1) {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
        } else {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        }
        break;
    case STEAL_EFFECT_RESTORE_DRY: // Wiki Berry
        ctx->flingData = BattleDamageDivide(ctx->battlemon[target].maxhp, mod);
        ctx->msg_work = FLAVOR_DRY;
        if (GetFlavorPreferenceFromPID(ctx->battlemon[target].personal_rnd, FLAVOR_DRY) == -1) {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
        } else {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        }
        break;
    case STEAL_EFFECT_RESTORE_SWEET: // Mago Berry
        ctx->flingData = BattleDamageDivide(ctx->battlemon[target].maxhp, mod);
        ctx->msg_work = FLAVOR_SWEET;
        if (GetFlavorPreferenceFromPID(ctx->battlemon[target].personal_rnd, FLAVOR_SWEET) == -1) {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
        } else {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        }
        break;
    case STEAL_EFFECT_RESTORE_BITTER: // Aguav Berry
        ctx->flingData = BattleDamageDivide(ctx->battlemon[target].maxhp, mod);
        ctx->msg_work = FLAVOR_BITTER;
        if (GetFlavorPreferenceFromPID(ctx->battlemon[target].personal_rnd, FLAVOR_BITTER) == -1) {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
        } else {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        }
        break;
    case STEAL_EFFECT_RESTORE_SOUR: // Iapapa Berry
        ctx->flingData = BattleDamageDivide(ctx->battlemon[target].maxhp, mod);
        ctx->msg_work = FLAVOR_SOUR;
        if (GetFlavorPreferenceFromPID(ctx->battlemon[target].personal_rnd, FLAVOR_SOUR) == -1) {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR;
        } else {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE;
        }
        break;
    case STEAL_EFFECT_RESET_STATS: // White Herb
    {
        int stat;
        for (stat = 0; stat < 8; stat++) {
            if (ctx->battlemon[target].states[stat] < 6) {
                ctx->battlemon[target].states[stat] = 6;
                ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_STATDOWN_RESTORE;
            }
        }
    } break;
    case STEAL_EFFECT_CURE_MENTAL_CONDITIONS: // Mental Herb
        if (ctx->battlemon[target].condition2 & STATUS2_ATTRACT
            || ctx->battlemon[target].condition2 & STATUS2_TORMENT
            || ctx->battlemon[target].moveeffect.tauntTurns
            || ctx->battlemon[target].moveeffect.encoredTurns
            || ctx->battlemon[target].moveeffect.healBlockTurns
            || ctx->battlemon[target].moveeffect.disabledTurns) {
            ctx->msg_work = 6; // TODO: Check if this msg_work should have an infatuate const.
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_HEAL_MENTAL_CONDITIONS;
        }
        break;
    case STEAL_EFFECT_FLINCH: // King's Rock, Razor Fang
        ctx->state_client = target;
        ctx->addeffect_type = SIDE_EFFECT_TYPE_INDIRECT;
        ctx->flingScript = BATTLE_SUBSCRIPT_FLINCH_MON;
        break;
    case STEAL_EFFECT_PARALYZE: // Light Ball
        ctx->state_client = target;
        ctx->addeffect_type = SIDE_EFFECT_TYPE_INDIRECT;
        ctx->flingScript = BATTLE_SUBSCRIPT_PARALYZE;
        break;
    case STEAL_EFFECT_POISON: // Poison Barb
        ctx->state_client = target;
        ctx->addeffect_type = SIDE_EFFECT_TYPE_INDIRECT;
        ctx->flingScript = BATTLE_SUBSCRIPT_POISON;
        break;
    case STEAL_EFFECT_BAD_POISON: // Toxic Orb
        ctx->state_client = target;
        ctx->addeffect_type = SIDE_EFFECT_TYPE_INDIRECT;
        ctx->flingScript = BATTLE_SUBSCRIPT_BADLY_POISON;
        break;
    case STEAL_EFFECT_BURN: // Flame Orb
        ctx->state_client = target;
        ctx->addeffect_type = SIDE_EFFECT_TYPE_INDIRECT;
        ctx->flingScript = BATTLE_SUBSCRIPT_BURN;
        break;
    case STEAL_EFFECT_ATK_UP: // Liechi Berry
        if (ctx->battlemon[target].states[STAT_ATTACK] < 12) {
            ctx->msg_work = STAT_ATTACK;
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
        }
        break;
    case STEAL_EFFECT_DEF_UP: // Ganlon Berry, Kee Berry
        if (ctx->battlemon[target].states[STAT_DEFENSE] < 12) {
            ctx->msg_work = STAT_DEFENSE;
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
        }
        break;
    case STEAL_EFFECT_SPEED_UP: // Salac Berry
        if (ctx->battlemon[target].states[STAT_SPEED] < 12) {
            ctx->msg_work = STAT_SPEED;
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
        }
        break;
    case STEAL_EFFECT_SPATK_UP: // Petaya Berry
        if (ctx->battlemon[target].states[STAT_SPECIAL_ATTACK] < 12) {
            ctx->msg_work = STAT_SPECIAL_ATTACK;
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
        }
        break;
    case STEAL_EFFECT_SPDEF_UP: // Apicot Berry, Maranga Berry
        if (ctx->battlemon[target].states[STAT_SPECIAL_DEFENSE] < 12) {
            ctx->msg_work = STAT_SPECIAL_DEFENSE;
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_STAT;
        }
        break;
    case STEAL_EFFECT_RANDOM_UP: // Starf Berry
    {
        int stat;
        for (stat = 0; stat < 5; stat++) {
            if (ctx->battlemon[target].states[1 + stat] < 12) {
                break;
            }
        }
        if (stat != 5) {
            do {
                stat = BattleRand(bsys) % 5;
            } while (ctx->battlemon[target].states[1 + stat] == 12);
            ctx->msg_work = stat + 1;
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_SHARPLY_RAISE_STAT;
        }
        break;
    }
    case STEAL_EFFECT_CRITRATE_UP: // Lansat Berry
        if (!(ctx->battlemon[target].condition2 & STATUS2_FOCUS_ENERGY)) {
            ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_RAISE_CRIT;
        }
        break;
    case STEAL_EFFECT_ACC_UP: // Micle Berry
        ctx->flingScript = BATTLE_SUBSCRIPT_HELD_ITEM_TEMP_ACC_UP;
        break;
    default:
        break;
    }

    if (ripened && (ctx->flingScript == BATTLE_SUBSCRIPT_HELD_ITEM_HP_RESTORE || ctx->flingScript == BATTLE_SUBSCRIPT_HELD_ITEM_DISLIKE_FLAVOR)) {
        ctx->flingData *= 2;
    }
}
