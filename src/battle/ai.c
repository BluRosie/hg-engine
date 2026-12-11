#include "config.h"
#include "debug.h"
#include "types.h"

#include "constants/ability.h"
#include "constants/battle_script_constants.h"
#include "constants/file.h"
#include "constants/hold_item_effects.h"
#include "constants/item.h"
#include "constants/move_effects.h"
#include "constants/moves.h"
#include "constants/species.h"

#include "battle.h"
#include "pokemon.h"

void BattleSystem_ApplyTypeChart(struct BattleStruct *ctx, u32 move, u32 type, int atkAbility, int defAbility, int held_effect, int type1, int type2, int type3, u32 *flag);

/**
 *  @brief set up type calc flags for AI to respect and make decisions based on
 *
 *  @param ctx global battle structure
 *  @param move index of the move being used
 *  @param atkAbility ability of the attacker
 *  @param defAbility ability of the defender
 *  @param held_effect held item effect of the defender
 *  @param type1 primary type of defender
 *  @param type2 secondary type of defender
 *  @param type3 tertiary type of defender (defaults to TYPE_TYPELESS)
 *  @param flag flags to modify so that the AI knows what decision to make
 */
void BattleSystem_ApplyTypeChart(struct BattleStruct *ctx, u32 move, u32 type, int atkAbility, int defAbility, int held_effect, int type1, int type2, int type3, u32 *flag)
{
    if (move == MOVE_STRUGGLE) {
        return;
    }

    u8 typeLocal = GetAdjustedMoveTypeBasics(ctx, move, atkAbility, type); // not just normalize, now others

    if ((atkAbility != ABILITY_MOLD_BREAKER)
        && (defAbility == ABILITY_LEVITATE || defAbility == ABILITY_EELEVATE)
        && (typeLocal == TYPE_GROUND)
        && ((ctx->field_condition & FIELD_CONDITION_GRAVITY) == 0)
        && (held_effect != HOLD_EFFECT_SPEED_DOWN_GROUNDED)
        && !(ctx->moveConditionsFlags[ctx->defence_client].grounded)) {
        flag[0] |= MOVE_STATUS_NO_EFFECT;
    } else if ((typeLocal == TYPE_GROUND)
        && ((ctx->field_condition & FIELD_CONDITION_GRAVITY) == 0)
        && !(ctx->moveConditionsFlags[ctx->defence_client].grounded)
        && (held_effect == HOLD_EFFECT_UNGROUND_DESTROYED_ON_HIT)) {
        flag[0] |= MOVE_STATUS_NO_EFFECT;
    } else {
        int index = 0;
        while (TypeEffectivenessTable[index][0] != TYPE_ENDTABLE) {
            if (TypeEffectivenessTable[index][0] == TYPE_RING_TARGET) {
                if (held_effect == HOLD_EFFECT_LOSE_TYPE_IMMUNITIES) {
                    break;
                } else {
                    index++;
                    continue;
                }
            } else if (TypeEffectivenessTable[index][0] == TYPE_FORESIGHT) {
                if (atkAbility == ABILITY_SCRAPPY || atkAbility == ABILITY_MINDS_EYE) {
                    break;
                } else {
                    index++;
                    continue;
                }
            }
            // TODO: Handle Primal Weathers so that the AI knows about them
            if (TypeEffectivenessTable[index][0] == typeLocal) {
                if (TypeEffectivenessTable[index][1] == type1) {
                    if (AI_ShouldUseNormalTypeEffCalc(ctx, held_effect, index) == TRUE) {
                        u8 typeEffectiveness = UpdateTypeEffectiveness(move, type1, TypeEffectivenessTable[index][2]);
                        AI_TypeCheckCalc(typeEffectiveness, flag);
                    }
                } else if (TypeEffectivenessTable[index][1] == type2) {
                    if (AI_ShouldUseNormalTypeEffCalc(ctx, held_effect, index) == TRUE) {
                        u8 typeEffectiveness = UpdateTypeEffectiveness(move, type2, TypeEffectivenessTable[index][2]);
                        AI_TypeCheckCalc(typeEffectiveness, flag);
                    }
                } else if (TypeEffectivenessTable[index][1] == type3) {
                    if (AI_ShouldUseNormalTypeEffCalc(ctx, held_effect, index) == TRUE) {
                        u8 typeEffectiveness = UpdateTypeEffectiveness(move, type3, TypeEffectivenessTable[index][2]);
                        AI_TypeCheckCalc(typeEffectiveness, flag);
                    }
                }
            }
            index++;
        }
    }

    if ((atkAbility != ABILITY_MOLD_BREAKER)
        && (defAbility == ABILITY_WONDER_GUARD)
        && (ShouldDelayTurnEffectivenessChecking(ctx, move))
        && (((flag[0] & MOVE_STATUS_SUPER_EFFECTIVE) == 0) || ((flag[0] & (MOVE_STATUS_SUPER_EFFECTIVE | MOVE_STATUS_NOT_VERY_EFFECTIVE)) == (MOVE_STATUS_SUPER_EFFECTIVE | MOVE_STATUS_NOT_VERY_EFFECTIVE)))) {
        flag[0] |= MOVE_STATUS_NO_EFFECT; // not "not very effective", ineffective
    }

    return;
}

/**
 *  @brief see if bind should restrain switching for AI
 *
 *  @param bw battle work structure
 *  @param ctx global battle structure
 *  @param battler battler whose bind counter to check
 *  @return TRUE if the switch should not be able to happen, FALSE otherwise
 */
BOOL SeeIfBindShouldRestrainSwitch(struct BattleSystem *bw UNUSED, struct BattleStruct *ctx, u32 battler)
{
    // debug_printf("Battler %d can%s switch out.\n", battler, (ctx->binding_turns[battler] != 0) ? "'t" : "");
    return ctx->binding_turns[battler] != 0 || ctx->moveConditionsFlags[battler].octolockFlags.isActive;
}
