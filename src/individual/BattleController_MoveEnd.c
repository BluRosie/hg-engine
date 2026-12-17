#include "config.h"
#include "debug.h"
#include "types.h"

#include "constants/ability.h"
#include "constants/battle_message_constants.h"
#include "constants/battle_script_constants.h"
#include "constants/file.h"
#include "constants/hold_item_effects.h"
#include "constants/item.h"
#include "constants/move_effects.h"
#include "constants/moves.h"
#include "constants/species.h"

#include "battle.h"
#include "overlay.h"
#include "pokemon.h"
#include "test_battle.h"

/**
 * Platinum version as reference
 * BattleController_MoveEnd
 * https://github.com/pret/pokeplatinum/blob/447c17a0f12b4a7656dded8aaa6e41ae9694cd09/src/battle/battle_controller.c#L3965
 */
void LONG_CALL BattleController_MoveEndInternal(struct BattleSystem *bsys, struct BattleStruct *ctx)
{
    // debug_printf("In BattleController_MoveEnd\n");
    int script;
    ctx->moveInProgress = FALSE;
    u32 battleType = BattleTypeGet(bsys);

    if ((ctx->waza_status_flag & WAZA_STATUS_FLAG_NO_OUT) == 0) {
        ctx->lastSuccessfulMove = ctx->current_move_index;
    }

    if (ctx->pursuitContext.isActive == TRUE) {
        ctx->pursuitContext.isActive = FALSE;
        ctx->attack_client = ctx->pursuitContext.originalAttacker;
        ctx->defence_client = ctx->pursuitContext.originalDefender;
        if (ctx->current_move_index == MOVE_PURSUIT
            && ctx->battlemon[ctx->reshuffle_client].hp) {
            LoadBattleSubSeqScript(ctx, ARC_BATTLE_SUB_SEQ, BATTLE_SUBSCRIPT_CLEAR_AFTER_PURSUIT);
            ctx->next_server_seq_no = CONTROLLER_COMMAND_BEFORE_TURN;
            ctx->server_seq_no = CONTROLLER_COMMAND_RUN_SCRIPT;
            return;
        }
    }

    if (ctx->magicBounceContext.bounceCounter < ctx->magicBounceContext.bounceMaxCounter) {
        ctx->defence_client = ctx->magicBounceContext.bounceClients[ctx->magicBounceContext.bounceCounter];
        LoadBattleSubSeqScript(ctx, ARC_BATTLE_SUB_SEQ, BATTLE_SUBSCRIPT_MAGIC_COAT);
        ctx->next_server_seq_no = CONTROLLER_COMMAND_23;
        ctx->server_seq_no = CONTROLLER_COMMAND_RUN_SCRIPT;
        return;
    } else if (ctx->magicBounceContext.bounceMaxCounter) {
        ctx->magicBounceContext.isActive = FALSE;
        ctx->attack_client = ctx->magicBounceContext.originalAttacker;
        ctx->defence_client = ctx->magicBounceContext.originalDefender;
        ctx->magicBounceContext.bounceCounter = 0;
        ctx->magicBounceContext.bounceMaxCounter = 0;
    }

    if (!(battleType & (BATTLE_TYPE_SAFARI | BATTLE_TYPE_PAL_PARK))) {
        if (ov12_0224DD18(ctx, ctx->server_seq_no, ctx->server_seq_no) == TRUE) {
            return;
        }
        if (ov12_0224D7EC(bsys, ctx) == TRUE) {
            return;
        }

        if (ctx->moveConditionsFlags[ctx->attack_client].wideOpen
            && ctx->current_move_index != MOVE_GLAIVE_RUSH
            && !ctx->futureSightHitTurn) {
            ctx->moveConditionsFlags[ctx->attack_client].wideOpen = FALSE;
        }

        if ((ctx->battlemon[ctx->attack_client].condition2 & STATUS2_RAGE) && (ctx->current_move_index != MOVE_RAGE)) {
            ctx->battlemon[ctx->attack_client].condition2 &= ~(STATUS2_RAGE);
        }

        // If the user's next move is not Electric-type, Charge no longer wears off, and instead remains active for the next move that is.
        // However, if the user attempted to use an Electric-type move,
        // Charge will still wear off even if a condition prevented the move from being used, such as being asleep or flinching.
        // TODO: Refactor this
        int move_type = GetAdjustedMoveType(ctx, ctx->attack_client, ctx->current_move_index);
        if (ctx->battlemon[ctx->attack_client].moveeffect.isCharged && move_type == TYPE_ELECTRIC && !ctx->oneTurnFlag[ctx->attack_client].chargeProcessedFlag) {
            if (--ctx->battlemon[ctx->attack_client].moveeffect.isCharged == 0) {
                ctx->battlemon[ctx->attack_client].effect_of_moves &= ~MOVE_EFFECT_FLAG_CHARGE;
            }
            ctx->oneTurnFlag[ctx->attack_client].chargeProcessedFlag = 1;
        }

        // Reset Focus Punch flag
        ctx->oneTurnFlag[ctx->attack_client].pendingFocusPunchFlag = FALSE;

        script = SwitchInAbilityCheck(bsys, ctx);
        if (script) {
            LoadBattleSubSeqScript(ctx, 1, script);
            ctx->next_server_seq_no = ctx->server_seq_no;
            ctx->server_seq_no = CONTROLLER_COMMAND_RUN_SCRIPT;
            return;
        }
        if (ov12_0224E130(bsys, ctx) == TRUE) {
            return;
        }
        ov12_0224DC0C(bsys, ctx);
    }

    ctx->oneTurnFlag[ctx->attack_client].chargeProcessedFlag = 0;
    ctx->oneTurnFlag[ctx->attack_client].rampageProcessedFlag = 0;
    // debug_printf("locked into move: %d\n", (ctx->battlemon[ctx->attack_client].condition2 & STATUS2_LOCKED_INTO_MOVE));
    // debug_printf("BATTLE_STATUS_CHARGE_MOVE_HIT %d\n", ctx->server_status_flag & BATTLE_STATUS_CHARGE_MOVE_HIT);

    // Handle Razor Wind. Why? Beats me
    if (ctx->server_status_flag & BATTLE_STATUS_CHARGE_MOVE_HIT || (ctx->moveStatusFlagForSpreadMoves[ctx->attack_client] & MOVE_STATUS_FLAG_FAILURE_ANY)) {
        ctx->battlemon[ctx->attack_client].condition2 &= ~STATUS2_LOCKED_INTO_MOVE;
    }

    if ((ctx->server_status_flag & BATTLE_STATUS_CHARGE_TURN)
        || ((ctx->server_status_flag2 & BATTLE_STATUS2_DISPLAY_ATTACK_MESSAGE)
            && (ctx->waza_status_flag & WAZA_STATUS_FLAG_NO_OUT) == 0)) {
        if (ctx->server_status_flag & BATTLE_STATUS_CHARGE_MOVE_HIT) {
            ctx->moveNumberMetronome[ctx->attack_client] = ctx->current_move_index;
        } else if (ctx->moveNumberMetronome[ctx->attack_client] == ctx->current_move_index) {
            if (ctx->battlemon[ctx->attack_client].moveeffect.metronomeTurns < 5) {
                ctx->battlemon[ctx->attack_client].moveeffect.metronomeTurns++;
            }
        } else {
            ctx->battlemon[ctx->attack_client].moveeffect.metronomeTurns = 1;
        }
        ctx->moveNumberMetronome[ctx->attack_client] = ctx->current_move_index;
    } else {
        ctx->battlemon[ctx->attack_client].moveeffect.metronomeTurns = 0;
        ctx->moveNumberMetronome[ctx->attack_client] = MOVE_NONE;
    }

    // TODO: confirm failure due to sleep, truant etc
    {
        int usedMoveEffect = ctx->moveTbl[ctx->current_move_index].effect;
        if (usedMoveEffect != MOVE_EFFECT_PROTECT
            && usedMoveEffect != MOVE_EFFECT_PROTECT_USER_SIDE
            && usedMoveEffect != MOVE_EFFECT_SURVIVE_WITH_1_HP) {
            ctx->protectSuccessTurns[ctx->attack_client] = 0;
        }
    }

    int client_set_max = BattleWorkClientSetMaxGet(bsys);

    for (int i = 0; i < client_set_max; i++) {
        ctx->moveStatusFlagForSpreadMoves[i] = 0;
        ctx->moveStatusFlagForSpreadMoves2[i] = 0;
        ctx->damageForSpreadMoves[i] = 0;
        ctx->store_damage[i] = 0;
    }
    ctx->clientLoopForSpreadMoves = 0;
    ctx->movePerformanceSubstep = 0;
    ctx->clientLoopForAbility = 0;

    if (ctx->boostedAccuracy) {
        ctx->battlemon[ctx->attack_client].moveeffect.boostedAccuracy = 0;
    }
    ctx->boostedAccuracy = FALSE;
    ctx->gemBoostingMove = FALSE;
    ctx->futureSightHitTurn = FALSE;
    ctx->futureSightNoAttacker = FALSE;
    ctx->futureSightSTAB = 0;
    ctx->currentMoveSwitchStatus = CURRENT_MOVE_NO_SWITCH;
    ctx->pickpocketBattler = 0;
    ctx->moveConditionsFlags[ctx->attack_client].mindBlownOrSteelBeam = FALSE;
    ctx->moveConditionsFlags[ctx->attack_client].fickleBeamBoosted = FALSE;
    ctx->battlemon[ctx->attack_client].moveeffect.meFirstFlag = 0;
    ctx->recoilDamage = 0;

    ctx->moveContext.hitFoesCount = 0;
    ctx->moveContext.hitSubstituteCount = 0;
    ctx->moveContext.isAllyHit = FALSE;
    ctx->moveContext.currentMoveCalcDone = FALSE;

    ctx->pursuitContext.isActive = FALSE;

    ctx->magicBounceContext.isActive = FALSE;
    ctx->magicBounceContext.bounceCounter = 0;
    ctx->magicBounceContext.bounceMaxCounter = 0;

    ctx->playerActions[ctx->executionOrder[ctx->executionIndex]][0] = CONTROLLER_COMMAND_40;

    if (ctx->oneSelfFlag[ctx->attack_client].trickRoomFlag) {
        SortExecutionOrderBySpeed(bsys, ctx);
        SortMonsBySpeed(bsys, ctx);
        ctx->executionIndex = 0;
    } else {
        ctx->executionIndex++;
    }

    int savedFccSeqNo = ctx->fcc_seq_no;
    BattleStructureInit(ctx);
    ctx->fcc_seq_no = savedFccSeqNo;

    ctx->server_seq_no = CONTROLLER_COMMAND_8;

#ifdef DEBUG_BATTLE_SCENARIOS
    // struct TestBattleScenario *scenario = TestBattle_GetCurrentScenario();
    // debug_printf("test get player party first mon species %d\n", scenario->playerParty[0].species);
    // for (int i = 0; i < 4; i++) {
    //     debug_printf("[MoveEnd_HP] Battler %d: HP=%d/%d\n", i, ctx->battlemon[i].hp, ctx->battlemon[i].maxhp);
    // }
#endif

    // debug_printf("End of BattleController_MoveEnd\n");
}
