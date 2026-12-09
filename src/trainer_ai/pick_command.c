#include "../../include/battle.h"
#include "../../include/config.h"
#include "../../include/constants/ability.h"
#include "../../include/constants/battle_message_constants.h"
#include "../../include/constants/battle_script_constants.h"
#include "../../include/constants/species.h"
#include "../../include/mega.h"
#include "../../include/pokemon.h"
#include "../../include/test_battle.h"
#include "../../include/trainer_ai.h"
#include "../../include/types.h"

BOOL TrainerAI_ShouldSwitch(struct BattleSystem *battleSystem, struct BattleStruct *ctx, int attacker);
int BattleAI_PostKOSwitchIn(struct BattleSystem *battleSystem, int battler);
BOOL TrainerAI_ShouldUseItem(struct BattleSystem *battleSystem, int battler);

BOOL AI_PerishSongKO(struct BattleStruct *ctx, int battler);
BOOL AI_CannotDamageWonderGuard(struct BattleSystem *battleSystem, struct BattleStruct *ctx, int battler);
BOOL AI_OnlyIneffectiveMoves(struct BattleSystem *battleSystem, struct BattleStruct *ctx, int battler);
BOOL AI_HasAbsorbAbilityInParty(struct BattleSystem *battleSystem, struct BattleStruct *ctx, int battler);
BOOL AI_IsAsleepWithNaturalCure(struct BattleSystem *battleSystem, struct BattleStruct *ctx, int battler);
BOOL AI_HasSuperEffectiveMove(struct BattleSystem *battleSystem, struct BattleStruct *ctx, int battler, BOOL memorizedTypeChart);
BOOL AI_IsHeavilyStatBoosted(struct BattleSystem *battleSystem, struct BattleStruct *ctx, int battler);
BOOL AI_HasPartyMemberWithSuperEffectiveMove(struct BattleSystem *battleSystem, struct BattleStruct *ctx, int battler, u32 checkEffectiveness, u8 rand);

int TypeMatchupMultiplier(u8 attackingType, u8 defendingType1, u8 defendingType2, u8 defendingType3);

int TrainerAI_PickCommand(struct BattleSystem *battleSystem, int attacker)
{
#ifdef DEBUG_BATTLE_SCENARIOS
    return TestBattle_AIPickCommand(battleSystem, attacker);
#endif
    struct BattleStruct *ctx = battleSystem->sp;

    u32 battleType = BattleTypeGet(battleSystem);
    if ((battleType & BATTLE_TYPE_TRAINER) || !BATTLER_IS_ENEMY(attacker)) {
        if (TrainerAI_ShouldSwitch(battleSystem, ctx, attacker)) {
            // If this is a switch which should use the post-KO switch logic, then do so.
            // If there is no valid battler, pick the first one in party order.
            if (ctx->aiSwitchedPartySlot[attacker] == 6) {
                int partySlot = BattleAI_PostKOSwitchIn(battleSystem, attacker);
                if (partySlot == 6) {
                    u8 battler1 = attacker;
                    u8 battler2 = (battleType & BATTLE_TYPE_TAG || battleType & BATTLE_TYPE_MULTI) ? battler1 : BATTLER_ALLY(attacker);

                    for (partySlot = 0; partySlot < Battle_GetClientPartySize(battleSystem, attacker); partySlot++) {
                        struct PartyPokemon *mon = Battle_GetClientPartyMon(battleSystem, attacker, partySlot);

                        if (GetMonData(mon, MON_DATA_HP, 0) != 0
                            && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0) != SPECIES_NONE
                            && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0) != SPECIES_EGG
                            && partySlot != ctx->sel_mons_no[battler1]
                            && partySlot != ctx->sel_mons_no[battler2]
                            && partySlot != ctx->aiSwitchedPartySlot[battler1]
                            && partySlot != ctx->aiSwitchedPartySlot[battler2]) {
                            break;
                        }
                    }
                }

                ctx->aiSwitchedPartySlot[attacker] = partySlot;
            }

            return PLAYER_INPUT_PARTY;
        }

        // Check if the AI determines that it should use an item
        if (TrainerAI_ShouldUseItem(battleSystem, attacker)) {
            return PLAYER_INPUT_ITEM;
        }
    }
#ifdef DEBUG_TRAINER_AI
    debug_printf("AI decided to fight!\n");
#endif
    return PLAYER_INPUT_FIGHT;
}

BOOL TrainerAI_ShouldSwitch(struct BattleSystem *battleSystem, struct BattleStruct *ctx, int attacker)
{
    u32 battleType = BattleTypeGet(battleSystem);
    if ((battleType & BATTLE_TYPE_TRAINER) || IsClientEnemy(battleSystem, attacker) == 0) {
        // Don't try to make illegal switches.
        // This includes binding conditions, Ingrain, Shadow Tag, Arena Trap, and Magnet Pull.
        BattleMessage message = { 0 };
        BattleMessage *msg = &message;

        if (CantEscape(battleSystem, ctx, attacker, msg)) {
            return FALSE;
        }

        int aliveMons = 0;
        u8 battler1 = attacker;
        u8 battler2 = (battleType & BATTLE_TYPE_TAG || battleType & BATTLE_TYPE_MULTI) ? battler1 : BATTLER_ALLY(battler1);

        for (int partySlot = 0; partySlot < Battle_GetClientPartySize(battleSystem, attacker); partySlot++) {
            struct PartyPokemon *mon = Battle_GetClientPartyMon(battleSystem, attacker, partySlot);
            if (GetMonData(mon, MON_DATA_HP, 0) != 0
                && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0) != SPECIES_NONE
                && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0) != SPECIES_EGG
                && partySlot != ctx->sel_mons_no[battler1]
                && partySlot != ctx->sel_mons_no[battler2]
                && partySlot != ctx->aiSwitchedPartySlot[battler1]
                && partySlot != ctx->aiSwitchedPartySlot[battler2]) {
                aliveMons++;
            }
        }

        // If able to switch and the current state of battle is very bad: switch out!
        if (aliveMons) {
            if (AI_PerishSongKO(ctx, attacker)) {
                return TRUE;
            }

            if (AI_CannotDamageWonderGuard(battleSystem, ctx, attacker)) {
                return TRUE;
            }

            if (AI_OnlyIneffectiveMoves(battleSystem, ctx, attacker)) {
                return TRUE;
            }

            if (AI_HasAbsorbAbilityInParty(battleSystem, ctx, attacker)) {
                return TRUE;
            }

            if (AI_IsAsleepWithNaturalCure(battleSystem, ctx, attacker)) {
                return TRUE;
            }

            // Do not switch if we have a super-effective move.
            // Note that this has a 10% chance of returning FALSE for each of our moves that are super-effective against either opponent.
            if (AI_HasSuperEffectiveMove(battleSystem, ctx, attacker, FALSE)) {
                return FALSE;
            }

            // Never switch if the active battler has 4+ positive stat stages.
            if (AI_IsHeavilyStatBoosted(battleSystem, ctx, attacker)) {
                return FALSE;
            }

            // 33% of the time, switch to a party member with an immunity to the last move that hit this battler which also has a super-effective move against an opposing Pokemon.
            if (AI_HasPartyMemberWithSuperEffectiveMove(battleSystem, ctx, attacker, MOVE_STATUS_NOT_VERY_EFFECTIVE, 2)) {
                return TRUE;
            }

            // 25% of the time, switch to a party member with an immunity to the last move that hit this battler which also has a super-effective move against an opposing Pokemon.
            if (AI_HasPartyMemberWithSuperEffectiveMove(battleSystem, ctx, attacker, MOVE_STATUS_NO_EFFECT, 3)) {
                return TRUE;
            }
        }

        if (ctx->aiSwitchedPartySlot[attacker] != 6) {
            return TRUE;
        }
    }
    return FALSE;
}

int BattleAI_PostKOSwitchIn(struct BattleSystem *battleSystem, int attacker)
{
#ifdef DEBUG_BATTLE_SCENARIOS
    return TestBattle_PostKOSwitchIn(battleSystem, attacker);
#endif
    struct BattleStruct *ctx = battleSystem->sp;

    u8 maxScore = 0;
    u8 picked = 6;

    u8 battler1 = attacker;
    u8 battler2 = BattleTypeGet(battleSystem) & (BATTLE_TYPE_TAG | BATTLE_TYPE_MULTI) ? battler1 : BATTLER_ALLY(attacker);

    u8 defender = BATTLER_OPPONENT(attacker); // BattleSystem_RandomOpponent(battleSystem, ctx, attacker);
    int partySize = Battle_GetClientPartySize(battleSystem, attacker);
    u8 battlersDisregarded = 0;

    // Stage 1: Loop through all the party slots and find the one with the most favorable
    // offensive type-matchup against the chosen defender which also has a super-effective
    // move against that defender. Choose the Pokemon with the highest such score, breaking
    // ties by party-order. If no such Pokemon exists, proceed to Stage 2.
    //
    // Mono-type Pokemon are regarded as being dual-type of the same type.
    while (battlersDisregarded != 0x3F) {
        maxScore = 0;
        picked = 6;

        int partySlot;
        for (partySlot = 0; partySlot < partySize; partySlot++) {
            struct PartyPokemon *mon = Battle_GetClientPartyMon(battleSystem, attacker, partySlot);
            u16 monSpecies = GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0);

            if (monSpecies != SPECIES_NONE
                && monSpecies != SPECIES_EGG
                && GetMonData(mon, MON_DATA_HP, 0)
                && (battlersDisregarded & No2Bit(partySlot)) == FALSE
                && partySlot != ctx->sel_mons_no[battler1]
                && partySlot != ctx->sel_mons_no[battler2]
                && partySlot != ctx->aiSwitchedPartySlot[battler1]
                && partySlot != ctx->aiSwitchedPartySlot[battler2]) {

                u8 defenderType1 = ctx->battlemon[defender].type1;
                u8 defenderType2 = ctx->battlemon[defender].type2;
                u8 defenderType3 = TYPE_TYPELESS; // TODO

                u8 score = TypeMatchupMultiplier(GetMonData(mon, MON_DATA_TYPE_1, 0), defenderType1, defenderType2, defenderType3);
                score += TypeMatchupMultiplier(GetMonData(mon, MON_DATA_TYPE_2, 0), defenderType1, defenderType2, defenderType3);
                score += TypeMatchupMultiplier(TYPE_TYPELESS, defenderType1, defenderType2, defenderType3); // TODO

                if (maxScore < score) {
                    maxScore = score;
                    picked = partySlot;
                }
            } else {
                battlersDisregarded |= No2Bit(partySlot);
            }
        }

        if (picked != 6) {
            // Determine if this mon has any super-effective moves against the defender
            struct PartyPokemon *mon = Battle_GetClientPartyMon(battleSystem, attacker, partySlot);

            for (int moveSlot = 0; moveSlot < CLIENT_MAX; moveSlot++) {
                u16 move = GetMonData(mon, MON_DATA_MOVE1 + moveSlot, NULL);
                int moveType = ctx->moveTbl[move].effect;
                if (move) {
                    u32 moveStatusFlags = 0;

                    BattleSystem_ApplyTypeChart(ctx,
                        move,
                        moveType,
                        GetMonData(mon, MON_DATA_ABILITY, 0),
                        ctx->battlemon[defender].ability,
                        BattleItemDataGet(ctx, GetMonData(mon, MON_DATA_HELD_ITEM, 0), 1),
                        GetMonData(mon, MON_DATA_TYPE_1, 0),
                        GetMonData(mon, MON_DATA_TYPE_2, 0),
                        ctx->battlemon[defender].type3,
                        &moveStatusFlags);

                    if (moveStatusFlags & MOVE_STATUS_SUPER_EFFECTIVE) {
                        break;
                    }
                }
            }

            // If this mon has no moves which would be super-effective against the
            // defender, mark it as disregarded and move to the next in priority.
            if (partySlot == CLIENT_MAX) {
                battlersDisregarded |= No2Bit(picked);
            } else {
                return picked;
            }
        } else {
            // No valid battlers to further-evaluate, break out
            battlersDisregarded = 0x3F;
        }
    }

    maxScore = 0;
    picked = 6;

    // Stage 2: Loop through all the party slots and score them by how much damage would be done
    // by the maximum non-critical roll of each of their moves if it were used by the battler
    // which just fainted. Choose the Pokemon with the highest such score, breaking ties by
    // party-order.
    for (int partySlot = 0; partySlot < partySize; partySlot++) {
        struct PartyPokemon *mon = Battle_GetClientPartyMon(battleSystem, attacker, partySlot);
        u16 monSpecies = GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0);

        if (monSpecies != SPECIES_NONE
            && monSpecies != SPECIES_EGG
            && GetMonData(mon, MON_DATA_HP, 0)
            && (battlersDisregarded & No2Bit(partySlot)) == FALSE
            && partySlot != ctx->sel_mons_no[battler1]
            && partySlot != ctx->sel_mons_no[battler2]
            && partySlot != ctx->aiSwitchedPartySlot[battler1]
            && partySlot != ctx->aiSwitchedPartySlot[battler2]) {
            for (int moveSlot = 0; moveSlot < CLIENT_MAX; moveSlot++) {
                u16 move = GetMonData(mon, MON_DATA_MOVE1 + moveSlot, NULL);

                u8 score = 0;
                if (move && ctx->moveTbl[move].power != 1) {
                    score = CalcBaseDamage(battleSystem, ctx, move, ctx->side_condition[BATTLER_IS_ENEMY(defender)], ctx->field_condition, ctx->moveTbl[move].power, ctx->moveTbl[move].type, attacker, defender, 0);

                    u32 moveStatusFlags = 0;
                    score = TypeCalc(battleSystem, ctx, move, 0, attacker, defender, score, &moveStatusFlags); // BattleSystem_ApplyTypeChart

                    if (moveStatusFlags & MOVE_STATUS_NO_EFFECT) {
                        score = 0;
                    }
                }

                if (maxScore < score) {
                    maxScore = score;
                    picked = partySlot;
                }
            }
        }
    }

    return picked;
}

/**
 * @brief Determine if the AI should use an item on its active battler.
 *
 * Several buffers will be filled, if an item should be used:
 * 1. The item type (e.g., Full Restore, Potion, etc.)
 * 2. Any parameters for the item, e.g. what status condition it heals
 * 3. What item number is used
 *
 * The trainer's pocket of items will also be updated appropriately.
 *
 * @param battleSystem
 * @param battler   The AI's battler.
 * @return          TRUE if an item should be used, FALSE if not.
 */

BOOL TrainerAI_ShouldUseItem(struct BattleSystem *battleSystem, int battler)
{
    struct BattleStruct *ctx = battleSystem->sp;

    int battleType = BattleTypeGet(battleSystem);
    ctx->trainerAIData.usedItemCondition[battler >> 1] = 0;
    BOOL result = FALSE;

    if (battleType & (BATTLE_TYPE_DOUBLES | BATTLE_TYPE_MULTI | BATTLE_TYPE_TAG)) {
        return result;
    }

    // Don't let the AI partners ever use items in battle against trainers.
    if (battleType & (BATTLE_TYPE_DOUBLES | BATTLE_TYPE_MULTI | BATTLE_TYPE_TAG)
        && battler == BATTLER_PLAYER2) {
        return result;
    }

    // Don't try to use items if it's illegal to do so.
    if (ctx->battlemon[battler].effect_of_moves & MOVE_EFFECT_FLAG_EMBARGO) {
        return result;
    }

    u8 aliveMons = 0;
    for (int partySlot = 0; partySlot < Battle_GetClientPartySize(battleSystem, battler); partySlot++) {
        struct PartyPokemon *mon = Battle_GetClientPartyMon(battleSystem, battler, partySlot);
        if (GetMonData(mon, MON_DATA_HP, NULL) != 0
            && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, NULL) != SPECIES_NONE
            && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, NULL) != SPECIES_EGG) {
            aliveMons++;
        }
    }

    for (int itemSlot = 0; itemSlot < 4; itemSlot++) { // MAX_TRAINER_ITEMS
        if (itemSlot == 0 || aliveMons <= ctx->trainerAIData.trainerItemCounts[battler >> 1] - itemSlot + 1) {
            u16 item = ctx->trainerAIData.trainerItems[battler >> 1][itemSlot];

            if (item == ITEM_NONE) {
                continue;
            }

            if (item == ITEM_FULL_RESTORE) {
                if (ctx->battlemon[battler].hp < (s32)(ctx->battlemon[battler].maxhp / 4)
                    && ctx->battlemon[battler].hp) {
                    ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_FULL_RESTORE;
                    result = TRUE;
                }
            } else if (GetItemVar(ctx, item, ITEM_PARAM_HP_RECOVERY)) {
                u8 hpRestore = GetItemVar(ctx, item, ITEM_PARAM_HP_RECOVERY_POINT);

                // Use an HP restore item if the battler is at less than 1/4 HP or if the full HP restore
                // value of the item would be used.
                if (hpRestore) {
                    if (ctx->battlemon[battler].hp
                        && (ctx->battlemon[battler].hp < (s32)(ctx->battlemon[battler].maxhp / 4)
                            || (ctx->battlemon[battler].maxhp - ctx->battlemon[battler].hp) > hpRestore)) {
                        ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_RECOVER_HP;
                        result = TRUE;
                    }
                }
            } else if (GetItemVar(ctx, item, ITEM_PARAM_SLEEP_RECOVERY)) {
                if (ctx->battlemon[battler].condition & STATUS_SLEEP) {
                    ctx->trainerAIData.usedItemCondition[battler >> 1] |= No2Bit(5);
                    ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_RECOVER_STATUS;
                    result = TRUE;
                }
            } else if (GetItemVar(ctx, item, ITEM_PARAM_POISON_RECOVERY)) {
                if ((ctx->battlemon[battler].condition & STATUS_POISON)
                    || (ctx->battlemon[battler].condition & STATUS_BAD_POISON)) {
                    ctx->trainerAIData.usedItemCondition[battler >> 1] |= No2Bit(4);
                    ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_RECOVER_STATUS;
                    result = TRUE;
                }
            } else if (GetItemVar(ctx, item, ITEM_PARAM_BURN_RECOVERY)) {
                if (ctx->battlemon[battler].condition & STATUS_BURN) {
                    ctx->trainerAIData.usedItemCondition[battler >> 1] |= No2Bit(3);
                    ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_RECOVER_STATUS;
                    result = TRUE;
                }
            } else if (GetItemVar(ctx, item, ITEM_PARAM_FREEZE_RECOVERY)) {
                if (ctx->battlemon[battler].condition & STATUS_FREEZE) {
                    ctx->trainerAIData.usedItemCondition[battler >> 1] |= No2Bit(2);
                    ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_RECOVER_STATUS;
                    result = TRUE;
                }
            } else if (GetItemVar(ctx, item, ITEM_PARAM_PARALYZE_RECOVERY)) {
                if (ctx->battlemon[battler].condition & STATUS_PARALYSIS) {
                    ctx->trainerAIData.usedItemCondition[battler >> 1] |= No2Bit(1);
                    ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_RECOVER_STATUS;
                    result = TRUE;
                }
            } else if (GetItemVar(ctx, item, ITEM_PARAM_CONFUSION_RECOVERY)) {
                if (ctx->battlemon[battler].condition2 & STATUS2_CONFUSION) {
                    ctx->trainerAIData.usedItemCondition[battler >> 1] |= No2Bit(0);
                    ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_RECOVER_STATUS;
                    result = TRUE;
                }
                // Don't try to use any of these until after the first turn that a mon is in play.
            } else if ((ctx->battlemon[battler].moveeffect.fakeOutCount - ctx->total_turn) >= 0) {
                if (GetItemVar(ctx, item, ITEM_PARAM_ATTACK_UP)) {
                    ctx->trainerAIData.usedItemCondition[battler >> 1] = STAT_ATTACK;
                    ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_STAT_BOOSTER;
                    result = TRUE;
                } else if (GetItemVar(ctx, item, ITEM_PARAM_DEFENSE_UP)) {
                    ctx->trainerAIData.usedItemCondition[battler >> 1] = STAT_DEFENSE;
                    ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_STAT_BOOSTER;
                    result = TRUE;
                } else if (GetItemVar(ctx, item, ITEM_PARAM_SP_ATTACK_UP)) {
                    ctx->trainerAIData.usedItemCondition[battler >> 1] = STAT_SPECIAL_ATTACK;
                    ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_STAT_BOOSTER;
                    result = TRUE;
                } else if (GetItemVar(ctx, item, ITEM_PARAM_SP_DEFENSE_UP)) {
                    ctx->trainerAIData.usedItemCondition[battler >> 1] = STAT_SPECIAL_DEFENSE;
                    ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_STAT_BOOSTER;
                    result = TRUE;
                } else if (GetItemVar(ctx, item, ITEM_PARAM_SPEED_UP)) {
                    ctx->trainerAIData.usedItemCondition[battler >> 1] = STAT_SPEED;
                    ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_STAT_BOOSTER;
                    result = TRUE;
                } else if (GetItemVar(ctx, item, ITEM_PARAM_ACCURACY_UP)) {
                    ctx->trainerAIData.usedItemCondition[battler >> 1] = STAT_ACCURACY;
                    ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_STAT_BOOSTER;
                    result = TRUE;
                } else if (GetItemVar(ctx, item, ITEM_PARAM_CRITICAL_UP)
                    && (ctx->side_condition[1] & SIDE_CONDITION_MIST) == FALSE) {
                    ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_GUARD_SPEC;
                    result = TRUE;
                }
            } else {
                // Unrecognized item type
                ctx->trainerAIData.usedItemType[battler >> 1] = ITEM_AI_CATEGORY_MAX;
            }

            if (result == TRUE) {
                ctx->trainerAIData.usedItem[battler >> 1] = item;
                ctx->trainerAIData.trainerItems[battler >> 1][itemSlot] = 0;
            }
        }
    }
    return result;
}

/**
 * @brief Check if Perish Song is active on a battler and the battler should
 * faint at the end of the turn. If so, treat the next switch as post-KO switch
 * AI.
 *
 * @param ctx
 * @param battler   The AI's battler.
 * @return TRUE if the AI has a switch to make, FALSE otherwise.
 */
BOOL AI_PerishSongKO(struct BattleStruct *ctx, int battler)
{
    if ((ctx->battlemon[battler].effect_of_moves & MOVE_EFFECT_FLAG_PERISH_SONG)
        && ctx->battlemon[battler].moveeffect.perishSongTurns == 1) { // Bugfix: Checks the perish count on the correct turn.
        ctx->aiSwitchedPartySlot[battler] = 6;
        return TRUE;
    }

    return FALSE;
}

/**
 * @brief Check if an AI's battler cannot damage the opponent's Pokemon due to
 * Wonder Guard. If so, check for any living party member that can deal damage
 * to that Pokemon, and switch to that mon 66% of the time.
 *
 * This routine does NOT apply to double-battles. (Thanks to Lhea for the Pokeplat code structure!)
 *
 * @param battleSystem
 * @param ctx
 * @param battler   The AI's battler.
 * @return TRUE if the AI has a switch to make, FALSE otherwise.
 */
BOOL AI_CannotDamageWonderGuard(struct BattleSystem *battleSystem, struct BattleStruct *ctx, int battler)
{
    u32 effectiveness;

    if (BattleTypeGet(battleSystem) & (BATTLE_TYPE_DOUBLES | BATTLE_TYPE_MULTI | BATTLE_TYPE_TAG)) {
        return FALSE;
    }

    if (ctx->battlemon[BATTLER_OPPONENT(battler)].ability == ABILITY_WONDER_GUARD) {
        // Check if we have a super-effective move against the opponent.
        for (int moveSlot = 0; moveSlot < GetBattlerLearnedMoveCount(battleSystem, ctx, battler); moveSlot++) {
            u16 move = ctx->battlemon[battler].move[moveSlot];
            if (move) {
                effectiveness = 0;
                BattleSystem_ApplyTypeChart(ctx,
                    move,
                    ctx->moveTbl[move].type, // TrainerAI_MoveType?
                    ctx->battlemon[battler].ability,
                    ctx->battlemon[BATTLER_OPPONENT(battler)].ability,
                    BattleItemDataGet(ctx, ctx->battlemon[BATTLER_OPPONENT(battler)].item, 1),
                    ctx->battlemon[BATTLER_OPPONENT(battler)].type1,
                    ctx->battlemon[BATTLER_OPPONENT(battler)].type2,
                    ctx->battlemon[BATTLER_OPPONENT(battler)].type3,
                    &effectiveness);

                if (effectiveness & MOVE_STATUS_SUPER_EFFECTIVE) {
                    return FALSE;
                }
            }
        }

        // If we don't, check if any of our party members have a super-effective move.
        for (int partySlot = 0; partySlot < Battle_GetClientPartySize(battleSystem, battler); partySlot++) {
            struct PartyPokemon *mon = Battle_GetClientPartyMon(battleSystem, battler, partySlot);

            if (GetMonData(mon, MON_DATA_HP, 0) != 0
                && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0) != SPECIES_NONE
                && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0) != SPECIES_EGG
                && partySlot != ctx->sel_mons_no[battler]) {
                for (int moveSlot = 0; moveSlot < CLIENT_MAX; moveSlot++) {
                    u16 move = GetMonData(mon, MON_DATA_MOVE1 + moveSlot, NULL);
                    if (move) {
                        effectiveness = 0;

                        BattleSystem_ApplyTypeChart(ctx,
                            move,
                            ctx->moveTbl[move].type, // Move_CalcVariableDamageType?
                            GetMonData(mon, MON_DATA_ABILITY, 0),
                            ctx->battlemon[BATTLER_OPPONENT(battler)].ability,
                            BattleItemDataGet(ctx, ctx->battlemon[BATTLER_OPPONENT(battler)].item, 1),
                            ctx->battlemon[BATTLER_OPPONENT(battler)].type1,
                            ctx->battlemon[BATTLER_OPPONENT(battler)].type2,
                            ctx->battlemon[BATTLER_OPPONENT(battler)].type3,
                            &effectiveness);

                        // If this party member has a super-effective move, switch 2/3 of the time
                        if ((effectiveness & MOVE_STATUS_SUPER_EFFECTIVE) && BattleRand(battleSystem) % 3 < 2) {
                            ctx->aiSwitchedPartySlot[battler] = partySlot;
                            return TRUE;
                        }
                    }
                }
            }
        }
    }

    return FALSE;
}

/**
 * @brief Check if an AI's battler only has moves which do not deal damage to either
 * of the opponent's Pokemon.
 *
 * @param battleSystem
 * @param ctx
 * @param battler   The AI's battler.
 * @return TRUE if the AI has a switch to make, FALSE otherwise.
 */
BOOL AI_OnlyIneffectiveMoves(struct BattleSystem *battleSystem, struct BattleStruct *ctx, int battler)
{
    u8 defender1, defender2;
    int battleType = BattleTypeGet(battleSystem);
    // "PLAYER" consts here refer to the AI's perspective.
    if (battleType & (BATTLE_TYPE_DOUBLES)) {
        defender1 = BATTLER_PLAYER;
        defender2 = BATTLER_PLAYER2;
    } else {
        defender1 = BATTLER_PLAYER;
        defender2 = BATTLER_PLAYER;
    }

    // Check all of this mon's attacking moves for immunities. If any of our moves can deal damage to either of the opponents' battlers, do not switch.
    int numAttackingMoves = 0;
    for (int moveSlot = 0; moveSlot < GetBattlerLearnedMoveCount(battleSystem, ctx, battler); moveSlot++) {
        u16 move = ctx->battlemon[battler].move[moveSlot];
        int type = ctx->moveTbl[move].type; // TrainerAI_MoveType?

        if (move && ctx->moveTbl[move].power) {
            numAttackingMoves++;

            u32 effectiveness = 0;
            if (ctx->battlemon[defender1].hp) {
                BattleSystem_ApplyTypeChart(ctx, move, type, ctx->battlemon[battler].ability, ctx->battlemon[defender1].ability, BattleItemDataGet(ctx, ctx->battlemon[defender1].item, 1), ctx->battlemon[defender1].type1, ctx->battlemon[defender1].type2, ctx->battlemon[defender1].type3, &effectiveness);
            }

            if ((effectiveness & MOVE_STATUS_NO_EFFECT) == FALSE) {
                return FALSE;
            }

            effectiveness = 0;
            if (ctx->battlemon[defender2].hp) {
                BattleSystem_ApplyTypeChart(ctx, move, type, ctx->battlemon[battler].ability, ctx->battlemon[defender2].ability, BattleItemDataGet(ctx, ctx->battlemon[defender2].item, 1), ctx->battlemon[defender2].type1, ctx->battlemon[defender2].type2, ctx->battlemon[defender1].type3, &effectiveness);
            }

            if ((effectiveness & MOVE_STATUS_NO_EFFECT) == FALSE) {
                return FALSE;
            }
        }
    }

    // If we have more than 1 attacking move, do not switch.
    if (numAttackingMoves < 2) {
        return FALSE;
    }

    u8 aiSlot1 = battler;
    u8 aiSlot2 = battleType & (BATTLE_TYPE_MULTI | BATTLE_TYPE_TAG) ? aiSlot1 : BATTLER_ALLY(battler);

    int partySize = Battle_GetClientPartySize(battleSystem, battler);

    // For each of the AI's active party Pokemon on the bench, check if any of them have a
    // damaging move which is super-effective against either of the player's active Pokemon
    // on the battlefield. If any such Pokemon on the bench exists, switch to it 66% of
    // the time.
    for (int partySlot = 0; partySlot < partySize; partySlot++) {
        struct PartyPokemon *mon = Battle_GetClientPartyMon(battleSystem, battler, partySlot);

        if (GetMonData(mon, MON_DATA_HP, 0) != 0
            && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0) != SPECIES_NONE
            && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0) != SPECIES_EGG
            && partySlot != ctx->sel_mons_no[aiSlot1]
            && partySlot != ctx->sel_mons_no[aiSlot2]
            && partySlot != ctx->aiSwitchedPartySlot[aiSlot1]
            && partySlot != ctx->aiSwitchedPartySlot[aiSlot2]) {
            for (int moveSlot = 0; moveSlot < CLIENT_MAX; moveSlot++) {
                u16 move = GetMonData(mon, MON_DATA_MOVE1 + moveSlot, NULL);
                int type = ctx->moveTbl[move].type;

                if (move && ctx->moveTbl[move].power) {

                    u32 effectiveness = 0;
                    if (ctx->battlemon[defender1].hp) {
                        BattleSystem_ApplyTypeChart(ctx,
                            move,
                            type,
                            GetMonData(mon, MON_DATA_ABILITY, NULL),
                            ctx->battlemon[defender1].ability,
                            BattleItemDataGet(ctx, ctx->battlemon[defender1].item, 1),
                            ctx->battlemon[defender1].type1,
                            ctx->battlemon[defender1].type2,
                            ctx->battlemon[defender1].type3,
                            &effectiveness);
                    }
                    if ((effectiveness & MOVE_STATUS_SUPER_EFFECTIVE) && BattleRand(battleSystem) % 3 < 2) {
                        ctx->aiSwitchedPartySlot[battler] = partySlot;
                        return TRUE;
                    }

                    effectiveness = 0;
                    if (ctx->battlemon[defender2].hp) {
                        BattleSystem_ApplyTypeChart(ctx,
                            move,
                            type,
                            GetMonData(mon, MON_DATA_ABILITY, NULL),
                            ctx->battlemon[defender2].ability,
                            BattleItemDataGet(ctx, ctx->battlemon[defender2].item, 1),
                            ctx->battlemon[defender2].type1,
                            ctx->battlemon[defender2].type2,
                            ctx->battlemon[defender2].type3,
                            &effectiveness);
                    }
                    if ((effectiveness & MOVE_STATUS_SUPER_EFFECTIVE) && BattleRand(battleSystem) % 3 < 2) {
                        ctx->aiSwitchedPartySlot[battler] = partySlot;
                        return TRUE;
                    }
                }
            }
        }
    }

    // For each of the AI's active party Pokemon on the bench, check if any of them have a
    // damaging move which is normally-effective against either of the player's active
    // Pokemon on the battlefield. If any such Pokemon on the bench exists, switch to it
    // 50% of the time.
    for (int partySlot = 0; partySlot < partySize; partySlot++) {
        struct PartyPokemon *mon = Battle_GetClientPartyMon(battleSystem, battler, partySlot);

        if (GetMonData(mon, MON_DATA_HP, 0) != 0
            && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0) != SPECIES_NONE
            && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0) != SPECIES_EGG
            && partySlot != ctx->sel_mons_no[aiSlot1]
            && partySlot != ctx->sel_mons_no[aiSlot2]
            && partySlot != ctx->aiSwitchedPartySlot[aiSlot1]
            && partySlot != ctx->aiSwitchedPartySlot[aiSlot2]) {
            for (int moveSlot = 0; moveSlot < 4; moveSlot++) {
                u16 move = GetMonData(mon, MON_DATA_MOVE1 + moveSlot, NULL);
                int type = ctx->moveTbl[move].type;

                if (move && ctx->moveTbl[move].power) {
                    u32 effectiveness = 0;
                    if (ctx->battlemon[defender1].hp) {
                        BattleSystem_ApplyTypeChart(ctx,
                            move,
                            type,
                            GetMonData(mon, MON_DATA_ABILITY, NULL),
                            ctx->battlemon[defender1].ability,
                            BattleItemDataGet(ctx, ctx->battlemon[defender1].item, 1),
                            ctx->battlemon[defender1].type1,
                            ctx->battlemon[defender1].type2,
                            ctx->battlemon[defender1].type3,
                            &effectiveness);
                    }

                    if ((effectiveness == 0) && BattleRand(battleSystem) % 2 < 1) {
                        ctx->aiSwitchedPartySlot[battler] = partySlot;
                        return TRUE;
                    }

                    effectiveness = 0;
                    if (ctx->battlemon[defender2].hp) {
                        BattleSystem_ApplyTypeChart(ctx,
                            move,
                            type,
                            GetMonData(mon, MON_DATA_ABILITY, NULL),
                            ctx->battlemon[defender2].ability,
                            BattleItemDataGet(ctx, ctx->battlemon[defender2].item, 1),
                            ctx->battlemon[defender2].type1,
                            ctx->battlemon[defender2].type2,
                            ctx->battlemon[defender2].type3,
                            &effectiveness);
                    }

                    if (effectiveness == 0 && BattleRand(battleSystem) % 2 < 1) {
                        ctx->aiSwitchedPartySlot[battler] = partySlot;
                        return TRUE;
                    }
                }
            }
        }
    }
    return FALSE;
}

// Helper function to account for the increase in complexity below.
static BOOL AbilityAbsorbsMove(int ability, int move, int adjustedType)
{
    switch (adjustedType) {
    case TYPE_FIRE:
        if (ability == ABILITY_FLASH_FIRE
            || ability == ABILITY_WELL_BAKED_BODY
            || ability == ABILITY_THERMAL_EXCHANGE) {
            return TRUE;
        }
        break;
    case TYPE_WATER:
        if (ability == ABILITY_WATER_ABSORB
            || ability == ABILITY_STORM_DRAIN
            || ability == ABILITY_DRY_SKIN) {
            return TRUE;
        }
        break;
    case TYPE_ELECTRIC:
        if (ability == ABILITY_VOLT_ABSORB
            || ability == ABILITY_MOTOR_DRIVE
            || ability == ABILITY_LIGHTNING_ROD) {
            return TRUE;
        }
        break;
    case TYPE_GRASS:
        if (ability == ABILITY_SAP_SIPPER) {
            return TRUE;
        }
        break;
    case TYPE_GROUND:
        if (ability == ABILITY_EARTH_EATER) {
            return TRUE;
        }
        break;
    default:
        if (IsMoveWindMove(move)
            && ability == ABILITY_WIND_RIDER) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

/**
 * @brief Check if the AI's party has a Pokemon on the bench which has an "absorbing"
 * ability for the move which was last used on it.
 *
 * This routine will skip its checks roughly 33% of the time if the AI's battler has
 * a super-effective move. It will also skip its checks if the AI's active battler
 * is the one with the absorbing ability.
 *
 * @param battleSystem
 * @param ctx
 * @param battler   The AI's battler.
 * @return BOOL
 */
BOOL AI_HasAbsorbAbilityInParty(struct BattleSystem *battleSystem, struct BattleStruct *ctx, int battler)
{
    // If we have a super-effective move against either opponent, do not switch ~33% of the time.
    if (AI_HasSuperEffectiveMove(battleSystem, ctx, battler, TRUE) && BattleRand(battleSystem) % 3 != 0) {
        return FALSE;
    }

    // If we have not been hit by a move by this battler, do not switch.
    if (ctx->waza_no_hit[battler] == MOVE_NONE) {
        return FALSE;
    }

    // If the last move that hit us does not deal damage, do not switch.
    if (ctx->moveTbl[ctx->waza_no_hit[battler]].power == 0) {
        return FALSE;
    }

    // TODO: Pass adjusted move type to prevent issues with moves like Secret Power or abilities like Normalize.
    if (MoldBreakerAbilityCheckInternal(battler, BATTLER_OPPONENT(battler), ctx->battlemon[battler].ability, ctx->battlemon[BATTLER_OPPONENT(battler)].ability, ctx->waza_no_hit[battler], ctx->moveTbl[ctx->waza_no_hit[battler]].split, ctx->battlemon[battler].ability)
        && AbilityAbsorbsMove(ctx->battlemon[battler].ability, ctx->waza_no_hit[battler], ctx->moveTbl[ctx->waza_no_hit[battler]].type)) {
        return FALSE;
    }

    // The idea with this logic is that we double-check our own slot twice if multi battle, but for regular double battles with 1 trainer on either side, we need to check both slots.
    u8 aiSlot1 = battler;
    u8 aiSlot2 = BattleTypeGet(battleSystem) & (BATTLE_TYPE_MULTI | BATTLE_TYPE_TAG) ? aiSlot1 : BATTLER_ALLY(battler);

    // Check each Pokemon on the bench for one which has an ability that absorbs the last move that was used.
    for (int partySlot = 0; partySlot < Battle_GetClientPartySize(battleSystem, battler); partySlot++) {
        struct PartyPokemon *mon = Battle_GetClientPartyMon(battleSystem, battler, partySlot);

        if (GetMonData(mon, MON_DATA_HP, 0) != 0
            && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0) != SPECIES_NONE
            && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0) != SPECIES_EGG
            && partySlot != ctx->sel_mons_no[aiSlot1]
            && partySlot != ctx->sel_mons_no[aiSlot2]
            && partySlot != ctx->aiSwitchedPartySlot[aiSlot1]
            && partySlot != ctx->aiSwitchedPartySlot[aiSlot2]) {
            // Switch to a matching Pokemon 50% of the time.
            int ability = GetMonData(mon, MON_DATA_ABILITY, NULL);
            if (MoldBreakerAbilityCheckInternal(battler, BATTLER_OPPONENT(battler), ability, ctx->battlemon[BATTLER_OPPONENT(battler)].ability, ctx->waza_no_hit[battler], ctx->moveTbl[ctx->waza_no_hit[battler]].split, ability)
                && AbilityAbsorbsMove(ability, ctx->waza_no_hit[battler], ctx->moveTbl[ctx->waza_no_hit[battler]].type)
                && (BattleRand(battleSystem) & 1)) {
                ctx->aiSwitchedPartySlot[battler] = partySlot;
                return TRUE;
            }
        }
    }

    return FALSE;
}

/**
 * @brief Check if the AI's battler is asleep and has Natural Cure + an eligible switch.
 *
 * @param battleSystem
 * @param ctx
 * @param battler   The AI's battler.
 * @return TRUE if the AI should switch, FALSE otherwise.
 */
BOOL AI_IsAsleepWithNaturalCure(struct BattleSystem *battleSystem, struct BattleStruct *ctx, int battler)
{
    // Don't switch if we aren't asleep, don't have Natural Cure, or are below 50% HP.
    if ((ctx->battlemon[battler].condition & STATUS_SLEEP) == FALSE
        || ctx->battlemon[battler].ability != ABILITY_NATURAL_CURE
        || ctx->battlemon[battler].hp < (s32)(ctx->battlemon[battler].maxhp / 2)) {
        return FALSE;
    }

    // Check for the move that last hit you; i.e., don't switch on your first turn.
    // Switch 50% of the time, and use post-KO switch logic.
    if (ctx->waza_no_hit[battler] == MOVE_NONE && (BattleRand(battleSystem) & 1)) {
        ctx->aiSwitchedPartySlot[battler] = 6;
        return TRUE;
    }

    // If the last move that hit you is a status move, switch 50% of the time, following
    // post-KO switch logic.
    if (ctx->moveTbl[ctx->waza_no_hit[battler]].split == SPLIT_STATUS && (BattleRand(battleSystem) & 1)) {
        ctx->aiSwitchedPartySlot[battler] = 6;
        return TRUE;
    }

    // If we have a party member with an immunity to the last move that also has a super-effective
    // move, switch 50% of the time.
    if (AI_HasPartyMemberWithSuperEffectiveMove(battleSystem, ctx, battler, MOVE_STATUS_NO_EFFECT, 1)) {
        return TRUE;
    }

    // If we have a party member with a resistance to the last move that also has a super-effective
    // move, switch 50% of the time.
    if (AI_HasPartyMemberWithSuperEffectiveMove(battleSystem, ctx, battler, MOVE_STATUS_NOT_VERY_EFFECTIVE, 1)) {
        return TRUE;
    }

    // Randomly switch 50% of the time, following post-KO switch logic.
    if (BattleRand(battleSystem) & 1) {
        ctx->aiSwitchedPartySlot[battler] = 6;
        return TRUE;
    }

    return FALSE;
}

/**
 * @brief Check if an AI's battler has a super-effective move against either of the
 * opponent's Pokemon.
 *
 * @param battleSystem
 * @param ctx
 * @param battler The AI's battler.
 * @param memorizedTypeChart    If TRUE, will always return TRUE if the AI's battler has a super-
 *                              effective move. If FALSE, returns TRUE 90% of the time for either
 *                              target against which the battler has a super-effective move.
 * @return TRUE if the AI's battler has a super-effective move.
 */
BOOL AI_HasSuperEffectiveMove(struct BattleSystem *battleSystem, struct BattleStruct *ctx, int battler, BOOL memorizedTypeChart)
{
    // Look at the slot directly across from us on the opposite side. i.e.,
    // AI slot 1 looks at player slot 1, AI slot 2 looks at player slot 2.
    u8 defender = BATTLER_OPPONENT(battler);

    // Check if the player's battler is weak to any of our moves.
    for (int moveSlot = 0; moveSlot < 4; moveSlot++) {
        u16 move = ctx->battlemon[battler].move[moveSlot];

        if (move) {
            u32 effectiveness = 0;

            BattleSystem_ApplyTypeChart(ctx,
                move,
                ctx->moveTbl[move].type, // TrainerAI_MoveType?
                ctx->battlemon[battler].ability,
                ctx->battlemon[defender].ability,
                BattleItemDataGet(ctx, ctx->battlemon[defender].item, 1),
                ctx->battlemon[defender].type1,
                ctx->battlemon[defender].type2,
                ctx->battlemon[defender].type3,
                &effectiveness);

            // If the defending mon is weak to our move, return TRUE 90-100% of the time.
            if ((effectiveness & MOVE_STATUS_SUPER_EFFECTIVE)
                && (memorizedTypeChart || BattleRand(battleSystem) % 10 != 0)) {
                return TRUE;
            }
        }
    }

    // Check the defender's partner the same way as above.
    if ((BattleTypeGet(battleSystem) & BATTLE_TYPE_DOUBLES) == FALSE) {
        return FALSE;
    }
    defender = BATTLER_ALLY(defender);

    for (int moveSlot = 0; moveSlot < 4; moveSlot++) {
        u16 move = ctx->battlemon[battler].move[moveSlot];
        if (move) {
            u32 effectiveness = 0;

            BattleSystem_ApplyTypeChart(ctx,
                move,
                ctx->moveTbl[move].type,
                ctx->battlemon[battler].ability,
                ctx->battlemon[defender].ability,
                BattleItemDataGet(ctx, ctx->battlemon[defender].item, 1),
                ctx->battlemon[defender].type1,
                ctx->battlemon[defender].type2,
                ctx->battlemon[defender].type3,
                &effectiveness);

            // If the defending mon is weak to our move, return TRUE 90-100% of the time.
            if ((effectiveness & MOVE_STATUS_SUPER_EFFECTIVE)
                && (memorizedTypeChart || BattleRand(battleSystem) % 10 != 0)) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

/**
 * @brief Check if the AI's current battler is heavily stat-boosted (that is,
 * if the sum of its total positive stat stage changes is greater than or
 * equal to 4.)
 *
 * @param battleSystem
 * @param ctx
 * @param battler   The AI's current battler.
 * @return          TRUE if the AI has a high number of positive stat stages;
 *                  FALSE otherwise.
 */
BOOL AI_IsHeavilyStatBoosted(struct BattleSystem *battleSystem UNUSED, struct BattleStruct *ctx, int battler)
{
    u8 numBoosts = 0;

    for (int stat = STAT_HP; stat < STAT_MAX; stat++) {
        if (ctx->battlemon[battler].states[stat] > 6) {
            numBoosts += ctx->battlemon[battler].states[stat] - 6;

            if (numBoosts >= 4) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

/**
 * @brief Check if the AI has a party member with a super-effective move, constrained
 * to mons with a certain effectiveness matchup against the move that last hit us.
 *
 * @param battleSystem
 * @param ctx
 * @param battler               The AI's battler.
 * @param checkEffectiveness    The desired effectiveness mask against the last move.
 * @param rand                  Random odds to switch, if conditions are met.
 * @return TRUE if the AI should switch, FALSE if not.
 */
BOOL AI_HasPartyMemberWithSuperEffectiveMove(struct BattleSystem *battleSystem, struct BattleStruct *ctx, int battler, u32 checkEffectiveness, u8 rand)
{
    if (ctx->waza_no_hit[battler] == MOVE_NONE || ctx->waza_no_hit_client[battler] == BATTLER_NONE) {
        return FALSE;
    }

    // If the last move that hit us is a status move, do not switch.
    if (ctx->moveTbl[ctx->waza_no_hit[battler]].split == SPLIT_STATUS) {
        return FALSE;
    }

    u8 aiSlot1 = battler;
    u8 aiSlot2 = BattleTypeGet(battleSystem) & (BATTLE_TYPE_MULTI | BATTLE_TYPE_TAG) ? aiSlot1 : BATTLER_ALLY(battler);

    for (int partySlot = 0; partySlot < Battle_GetClientPartySize(battleSystem, battler); partySlot++) {
        struct PartyPokemon *mon = Battle_GetClientPartyMon(battleSystem, battler, partySlot);

        if (GetMonData(mon, MON_DATA_HP, 0) != 0
            && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0) != SPECIES_NONE
            && GetMonData(mon, MON_DATA_SPECIES_OR_EGG, 0) != SPECIES_EGG
            && partySlot != ctx->sel_mons_no[aiSlot1]
            && partySlot != ctx->sel_mons_no[aiSlot2]
            && partySlot != ctx->aiSwitchedPartySlot[aiSlot1]
            && partySlot != ctx->aiSwitchedPartySlot[aiSlot2]) {
            u32 effectiveness = 0;

            BattleSystem_ApplyTypeChart(ctx,
                ctx->waza_no_hit[battler],
                ctx->moveTbl[ctx->waza_no_hit[battler]].type,
                GetMonData(mon, MON_DATA_ABILITY, 0),
                ctx->battlemon[ctx->waza_no_hit_client[battler]].ability,
                BattleItemDataGet(ctx, GetMonData(mon, MON_DATA_HELD_ITEM, 0), 1),
                GetMonData(mon, MON_DATA_TYPE_1, 0),
                GetMonData(mon, MON_DATA_TYPE_2, 0),
                ctx->battlemon[ctx->waza_no_hit_client[battler]].type3,
                &effectiveness);

            if (effectiveness & checkEffectiveness) {
                for (int j = 0; j < CLIENT_MAX; j++) {
                    u16 move = GetMonData(mon, MON_DATA_MOVE1 + j, NULL);

                    if (move) {
                        effectiveness = 0;

                        BattleSystem_ApplyTypeChart(ctx,
                            move,
                            ctx->moveTbl[move].type,
                            GetMonData(mon, MON_DATA_ABILITY, 0),
                            ctx->battlemon[ctx->waza_no_hit_client[battler]].ability,
                            BattleItemDataGet(ctx, GetMonData(mon, MON_DATA_HELD_ITEM, 0), 1),
                            GetMonData(mon, MON_DATA_TYPE_1, 0),
                            GetMonData(mon, MON_DATA_TYPE_2, 0),
                            ctx->battlemon[ctx->waza_no_hit_client[battler]].type3,
                            &effectiveness);

                        if ((effectiveness & MOVE_STATUS_SUPER_EFFECTIVE)
                            && BattleRand(battleSystem) % rand == 0) {
                            ctx->aiSwitchedPartySlot[battler] = partySlot;
                            return TRUE;
                        }
                    }
                }
            }
        }
    }
    return FALSE;
}

int TypeMatchupMultiplier(u8 attackingType, u8 defendingType1, u8 defendingType2, u8 defendingType3)
{
    int i = 0;
    int mul = 40;

    // TODO: Add field consts for TypeEffectivenessTable.
    while (TypeEffectivenessTable[i][0] != TYPE_ENDTABLE) {
        if (TypeEffectivenessTable[i][0] == attackingType) {
            if (TypeEffectivenessTable[i][1] == defendingType1
                || TypeEffectivenessTable[i][1] == defendingType2
                || TypeEffectivenessTable[i][1] == defendingType3) {
                mul = mul * TypeEffectivenessTable[i][2] / 10;
            }
        }
        i++;
    }

    return mul;
}
