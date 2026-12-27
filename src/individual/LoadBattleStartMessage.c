#include "types.h"

#include "constants/ability.h"
#include "constants/battle_message_constants.h"

#include "battle.h"
#include "pokemon.h"

/**
 *  @brief create the send out message
 *
 *  @param bw battle work structure
 *  @param cp client param structure
 *  @param esomp encounter send out message param
 *  @param mp message param to construct
 */
void LoadBattleStartMessage(struct BattleSystem *bsys, struct CLIENT_PARAM *cp, struct ENCOUNT_SEND_OUT_MESSAGE_PARAM *esomp, BattleMessage *mp)
{
    u32 fight_type;
    int client1 = 0;
    int client2 = 0;

    fight_type = BattleTypeGet(bsys);

    if (cp->client_type & 1) {
        if (fight_type & BATTLE_TYPE_DOUBLES) {
            client1 = cp->client_no;
            client2 = BattleWorkPartnerClientNoGet(bsys, cp->client_no);
        } else {
            client1 = cp->client_no;
            client2 = client1;
        }

        {
            struct Party *party;
            u32 ability = 0;

            party = BattleWorkPokePartyGet(bsys, client1);

            ability = GetMonData(Party_GetMonByIndex(party, esomp->sel_mons_no[client1]), MON_DATA_ABILITY, NULL);
            if (ability == ABILITY_ILLUSION
                && ((DoesSideHave2Battlers(bsys, cp->client_no))
                    || (BattleTypeGet(bsys) & (BATTLE_TYPE_MULTI | BATTLE_TYPE_DOUBLES) && party->count > 2)
                    || (BattleTypeGet(bsys) & (BATTLE_TYPE_MULTI | BATTLE_TYPE_DOUBLES)) == 0)
                && (gIllusionStruct.illusionPos[SanitizeClientForTeamAccess(bsys, cp->client_no)] == 6 || gIllusionStruct.illusionPos[SanitizeClientForTeamAccess(bsys, cp->client_no)] == esomp->sel_mons_no[client1])) {
                gIllusionStruct.illusionPos[SanitizeClientForTeamAccess(bsys, cp->client_no)] = esomp->sel_mons_no[client1];
                esomp->sel_mons_no[client1] = Party_GetIllusionImitatedIndex(party, esomp->sel_mons_no[client1]);
            }
        }

        if (client1 != client2) {
            struct Party *party;
            u32 ability = 0;

            party = BattleWorkPokePartyGet(bsys, client2);

            ability = GetMonData(Party_GetMonByIndex(party, esomp->sel_mons_no[client2]), MON_DATA_ABILITY, NULL);
            if (ability == ABILITY_ILLUSION
                && ((DoesSideHave2Battlers(bsys, cp->client_no))
                    || (BattleTypeGet(bsys) & (BATTLE_TYPE_MULTI | BATTLE_TYPE_DOUBLES) && party->count > 2)
                    || (BattleTypeGet(bsys) & (BATTLE_TYPE_MULTI | BATTLE_TYPE_DOUBLES)) == 0)
                && (gIllusionStruct.illusionPos[SanitizeClientForTeamAccess(bsys, cp->client_no)] == 6 || gIllusionStruct.illusionPos[SanitizeClientForTeamAccess(bsys, cp->client_no)] == esomp->sel_mons_no[client2])) {
                gIllusionStruct.illusionPos[SanitizeClientForTeamAccess(bsys, cp->client_no)] = esomp->sel_mons_no[client2];
                esomp->sel_mons_no[client2] = Party_GetIllusionImitatedIndex(party, esomp->sel_mons_no[client2]);
            }
        }

        if (fight_type & BATTLE_TYPE_LINK) {
            if (fight_type & BATTLE_TYPE_FRONTIER) {
                mp->id = BATTLE_MSG_DOUBLE_TOWER_BATTLE_SEND_OUT;
                mp->tag = TAG_TRCLASS_TRNAME_NICKNAME_TRCLASS_TRNAME_NICKNAME;
                mp->param[0] = client1;
                mp->param[1] = client1;
                mp->param[2] = client1 | (esomp->sel_mons_no[client1] << 8);
                mp->param[3] = client2;
                mp->param[4] = client2;
                mp->param[5] = client2 | (esomp->sel_mons_no[client2] << 8);
            } else if (fight_type & BATTLE_TYPE_MULTI) {
                mp->id = BATTLE_MSG_MULTI_BATTLE_SEND_OUT_MESSAGE;
                mp->tag = TAG_TRNAME_NICKNAME_TRNAME_NICKNAME;
                mp->param[0] = client1;
                mp->param[1] = client1 | (esomp->sel_mons_no[client1] << 8);
                mp->param[2] = client2;
                mp->param[3] = client2 | (esomp->sel_mons_no[client2] << 8);
            } else if (fight_type & BATTLE_TYPE_DOUBLES) {
                mp->id = BATTLE_MSG_DOUBLE_BATTLE_SEND_OUT_WIRELESS;
                mp->tag = TAG_TRNAME_NICKNAME_NICKNAME;
                mp->param[0] = client1;
                mp->param[1] = client1 | (esomp->sel_mons_no[client1] << 8);
                mp->param[2] = client2 | (esomp->sel_mons_no[client2] << 8);
            } else {
                mp->id = BATTLE_MSG_SWITCH_IN_TITLELESS;
                mp->tag = TAG_TRNAME_NICKNAME;
                mp->param[0] = client1;
                mp->param[1] = client1 | (esomp->sel_mons_no[client1] << 8);
            }
        } else {
            if ((fight_type & BATTLE_TYPE_TAG)
                || (fight_type & BATTLE_TYPE_MULTI)) {
                mp->id = BATTLE_MSG_DOUBLE_TOWER_BATTLE_SEND_OUT;
                mp->tag = TAG_TRCLASS_TRNAME_NICKNAME_TRCLASS_TRNAME_NICKNAME;
                mp->param[0] = client1;
                mp->param[1] = client1;
                mp->param[2] = client1 | (esomp->sel_mons_no[client1] << 8);
                mp->param[3] = client2;
                mp->param[4] = client2;
                mp->param[5] = client2 | (esomp->sel_mons_no[client2] << 8);
            } else if (fight_type & BATTLE_TYPE_DOUBLES) {
                mp->id = BATTLE_MSG_ENEMY_SEND_OUT_DOUBLES;
                mp->tag = TAG_TRCLASS_TRNAME_NICKNAME_NICKNAME;
                mp->param[0] = client1;
                mp->param[1] = client1;
                mp->param[2] = client1 | (esomp->sel_mons_no[client1] << 8);
                mp->param[3] = client2 | (esomp->sel_mons_no[client2] << 8);
            } else {
                mp->id = BATTLE_MSG_SWITCH_IN_ENEMY_MSG;
                mp->tag = TAG_TRCLASS_TRNAME_NICKNAME;
                mp->param[0] = client1;
                mp->param[1] = client1;
                mp->param[2] = client1 | (esomp->sel_mons_no[client1] << 8);
            }
        }
    } else {
        if (fight_type & BATTLE_TYPE_LINK) {
            u8 sio_id = BattleWorkCommIDGet(bsys);

            if (fight_type & BATTLE_TYPE_MULTI) {
                switch (BattleWorkCommStandNoGet(bsys, sio_id)) {
                case 0:
                case 3:
                    client1 = BattleWorkClientNoGet(bsys, 4);
                    client2 = BattleWorkClientNoGet(bsys, 2);
                    break;
                case 1:
                case 2:
                    client1 = BattleWorkClientNoGet(bsys, 2);
                    client2 = BattleWorkClientNoGet(bsys, 4);
                    break;
                }
            } else if (fight_type & BATTLE_TYPE_DOUBLES) {
                client1 = BattleWorkClientNoGet(bsys, 2);
                client2 = BattleWorkClientNoGet(bsys, 4);
            } else {
                client1 = BattleWorkClientNoGet(bsys, 0);
                client2 = client1;
            }
        } else if (fight_type & BATTLE_TYPE_MULTI) {
            client1 = BattleWorkPartnerClientNoGet(bsys, cp->client_no);
            client2 = cp->client_no;
        } else if (fight_type & BATTLE_TYPE_DOUBLES) {
            client1 = BattleWorkClientNoGet(bsys, 2);
            client2 = BattleWorkClientNoGet(bsys, 4);
        } else {
            client1 = cp->client_no;
            client2 = client1;
        }

        {
            struct Party *party;
            u32 ability = 0;

            party = BattleWorkPokePartyGet(bsys, client1);

            ability = GetMonData(Party_GetMonByIndex(party, esomp->sel_mons_no[client1]), MON_DATA_ABILITY, NULL);
            if (ability == ABILITY_ILLUSION
                && ((DoesSideHave2Battlers(bsys, cp->client_no))
                    || (BattleTypeGet(bsys) & (BATTLE_TYPE_MULTI | BATTLE_TYPE_DOUBLES) && party->count > 2)
                    || (BattleTypeGet(bsys) & (BATTLE_TYPE_MULTI | BATTLE_TYPE_DOUBLES)) == 0)
                && (gIllusionStruct.illusionPos[SanitizeClientForTeamAccess(bsys, cp->client_no)] == 6 || gIllusionStruct.illusionPos[SanitizeClientForTeamAccess(bsys, cp->client_no)] == esomp->sel_mons_no[client1])) {
                gIllusionStruct.illusionPos[SanitizeClientForTeamAccess(bsys, cp->client_no)] = esomp->sel_mons_no[client1];
                esomp->sel_mons_no[client1] = Party_GetIllusionImitatedIndex(party, esomp->sel_mons_no[client1]);
            }
        }

        if (client1 != client2) {
            struct Party *party;
            u32 ability = 0;

            party = BattleWorkPokePartyGet(bsys, client2);

            ability = GetMonData(Party_GetMonByIndex(party, esomp->sel_mons_no[client2]), MON_DATA_ABILITY, NULL);
            if (ability == ABILITY_ILLUSION
                && ((DoesSideHave2Battlers(bsys, cp->client_no))
                    || (BattleTypeGet(bsys) & (BATTLE_TYPE_MULTI | BATTLE_TYPE_DOUBLES) && party->count > 2)
                    || (BattleTypeGet(bsys) & (BATTLE_TYPE_MULTI | BATTLE_TYPE_DOUBLES)) == 0)
                && (gIllusionStruct.illusionPos[SanitizeClientForTeamAccess(bsys, cp->client_no)] == 6 || gIllusionStruct.illusionPos[SanitizeClientForTeamAccess(bsys, cp->client_no)] == esomp->sel_mons_no[client2])) {
                gIllusionStruct.illusionPos[SanitizeClientForTeamAccess(bsys, cp->client_no)] = esomp->sel_mons_no[client2];
                esomp->sel_mons_no[client2] = Party_GetIllusionImitatedIndex(party, esomp->sel_mons_no[client2]);
            }
        }

        if (fight_type & BATTLE_TYPE_LINK) {
            if (fight_type & BATTLE_TYPE_MULTI) {
                mp->id = BATTLE_MSG_MULTI_BATTLE_PLAYER_SEND_OUT_MESSAGE;
                mp->tag = TAG_TRNAME_NICKNAME_NICKNAME;
                mp->param[0] = client1;
                mp->param[1] = client1 | (esomp->sel_mons_no[client1] << 8);
                mp->param[2] = client2 | (esomp->sel_mons_no[client2] << 8);
            } else if (fight_type & BATTLE_TYPE_DOUBLES) {
                mp->id = BATTLE_MSG_SEND_OUT_DOUBLES;
                mp->tag = TAG_NICKNAME_NICKNAME;
                mp->param[0] = client1 | (esomp->sel_mons_no[client1] << 8);
                mp->param[1] = client2 | (esomp->sel_mons_no[client2] << 8);
            } else {
                mp->id = BATTLE_MSG_SEND_IN_MON_0;
                mp->tag = TAG_NICKNAME;
                mp->param[0] = client1 | (esomp->sel_mons_no[client1] << 8);
            }
        } else {
            if (fight_type & BATTLE_TYPE_MULTI) {
                mp->id = BATTLE_MSG_MULTI_BATTLE_PLAYER_SIDE_SEND_OUT;
                mp->tag = TAG_TRCLASS_TRNAME_NICKNAME_NICKNAME;
                mp->param[0] = client1;
                mp->param[1] = client1;
                mp->param[2] = client1 | (esomp->sel_mons_no[client1] << 8);
                mp->param[3] = client2 | (esomp->sel_mons_no[client2] << 8);
            } else if (fight_type & BATTLE_TYPE_DOUBLES) {
                mp->id = BATTLE_MSG_SEND_OUT_DOUBLES;
                mp->tag = TAG_NICKNAME_NICKNAME;
                mp->param[0] = client1 | (esomp->sel_mons_no[client1] << 8);
                mp->param[1] = client2 | (esomp->sel_mons_no[client2] << 8);
            } else {
                mp->id = BATTLE_MSG_SEND_IN_MON_0;
                mp->tag = TAG_NICKNAME;
                mp->param[0] = client1 | (esomp->sel_mons_no[client1] << 8);
            }
        }
    }
}
