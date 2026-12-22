#include "config.h"
#include "debug.h"
#include "types.h"

#include "pokemon.h"

#include "constants/ability.h"
#include "constants/cries.h"
#include "constants/file.h"
#include "constants/game.h"
#include "constants/gba_chars.h"
#include "constants/generated/learnsets.h"
#include "constants/hold_item_effects.h"
#include "constants/item.h"
#include "constants/moves.h"
#include "constants/sndseq.h"
#include "constants/species.h"
#include "constants/weather_numbers.h"

#include "bag.h"
#include "battle.h"
#include "overlay.h"
#include "party_menu.h"
#include "rtc.h"
#include "save.h"
#include "script.h"
#include "sound.h"

extern u32 word_to_store_form_at;
struct OVERWORLD_TAG *LONG_CALL ObjectEvent_GetGraphicsInfo(u32 spriteId);
// [preevo] = {species, form}, [postevo] = {species, form},
u16 ALIGN4 gEvolutionSceneOverride[2][2];

char __attribute__((section(".init"))) sHeaderString[] = "hg-engine rocks!";
// #include "../data/IconPaletteTable.c"

/**
 *  @brief set up the indices for the new form system pictures.  if necessary, loop through the form table, searching for the new form index to load sprites from
 *         this function does not account for existing forms already covered by otherpoke.narc
 *
 *  @param picdata MON_PIC structure to store values in
 *  @param mons_no species of pokémon
 *  @param dir direction of the pokémon
 *  @param col shininess of the pokémon
 *  @param form_no form number of the pokémon
 *  @return FALSE if there is no need to look through the form table or a matching entry is not found; TRUE otherwise
 */
BOOL LONG_CALL GetOtherFormPic(MON_PIC *picdata, u16 mons_no, u8 dir, u8 col, u8 form_no)
{
    u32 ret = FALSE;

    word_to_store_form_at = form_no;

    if (form_no != 0) {
        u16 newSpecies;
        ReadFromNarcMemberByIdPair(&newSpecies, ARC_CODE_ADDONS, CODE_ADDON_FORM_DATA, sizeof(u16) * (32 * mons_no + form_no - 1), sizeof(u16));
        newSpecies &= ~(NEEDS_REVERSION);
        if (newSpecies != 0) {
            picdata->arc_no = ARC_MON_PIC;
            picdata->index_chr = (newSpecies) * 6 + dir;
            picdata->index_pal = (newSpecies) * 6 + 4 + col;
            ret = TRUE;
        }
    }
    return ret;
}

void SetPartyPokemonParamsForEvoCutscene(struct PartyPokemon *mon, u16 *targetSpecies, BOOL clearEvoStructure)
{
    u32 form = 0;
    if (gEvolutionSceneOverride[0][0] == *targetSpecies) {
        form = gEvolutionSceneOverride[0][1];
    } else if (gEvolutionSceneOverride[1][0] == *targetSpecies) {
        form = gEvolutionSceneOverride[1][1];
    }
    SetMonData(mon, MON_DATA_SPECIES, targetSpecies);
    if (form) {
        SetMonData(mon, MON_DATA_FORM, &form);
    }
    if (clearEvoStructure) {
        memset(gEvolutionSceneOverride, 0, sizeof(gEvolutionSceneOverride));
    }
}

/**
 *  @brief pass species and form to get new species for personal narc, parsing through form table if necessary
 *
 *  @param mons_no base species
 *  @param form_no form number
 *  @return adjusted species for personal narc
 */
int LONG_CALL PokeOtherFormMonsNoGet(int mons_no, int form_no)
{
    if (form_no != 0) {
        u16 newSpecies;
        ReadFromNarcMemberByIdPair(&newSpecies, ARC_CODE_ADDONS, CODE_ADDON_FORM_DATA, sizeof(u16) * (32 * mons_no + form_no - 1), sizeof(u16));
        newSpecies &= ~(NEEDS_REVERSION);
        if (newSpecies != 0) {
            mons_no = newSpecies;
        }
    }
    return mons_no;
}

/**
 *  @brief pass species and form to get new species
 *
 *  @param mons_no species
 *  @param form_no form number
 *  @return adjusted species given base species and form number
 */
u16 LONG_CALL GetSpeciesBasedOnForm(int mons_no, int form_no)
{
    if (form_no != 0) {
        u16 newSpecies;
        ReadFromNarcMemberByIdPair(&newSpecies, ARC_CODE_ADDONS, CODE_ADDON_FORM_DATA, sizeof(u16) * (32 * mons_no + form_no - 1), sizeof(u16));
        newSpecies &= ~(NEEDS_REVERSION);
        if (newSpecies != 0) {
            mons_no = newSpecies;
        }
    }
    return mons_no;
}

/**
 *  @brief pass adjusted species and return base species
 *
 *  @param mons_no species that has already been adjusted by form number by GetSpeciesBasedOnForm
 *  @return base species
 */
u16 LONG_CALL GetBaseSpeciesFromAdjustedForm(u32 mons_no)
{
    if (mons_no > SPECIES_MAX_MON_NUM) {
        ReadFromNarcMemberByIdPair(&mons_no, ARC_CODE_ADDONS, CODE_ADDON_FORM_SPECIES_MAPPING, sizeof(u16) * (mons_no - SPECIES_MEGA_START), sizeof(u16));
    }
    return mons_no;
}

/**
 *  @brief pass adjusted species and return form of the base species it applies to
 *
 *  @param mons_no species that has already been adjusted by form number by GetSpeciesBasedOnForm
 *  @return form of adjusted species
 */
u16 LONG_CALL GetFormFromAdjustedForm(u32 mons_no)
{
    u32 ret = 0;
    if (mons_no > SPECIES_MAX_MON_NUM) {
        u16 oldSpecies = GetBaseSpeciesFromAdjustedForm(mons_no);
        u16 formTable[32]; // right on stack so do not have to free this
        ReadFromNarcMemberByIdPair(formTable, ARC_CODE_ADDONS, CODE_ADDON_FORM_DATA, sizeof(u16) * (oldSpecies * 32), sizeof(u16) * 32);
        for (ret = 0; ret < 32; ret++) {
            if ((formTable[ret] & ~NEEDS_REVERSION) == mons_no || !formTable[ret]) {
                break;
            }
        }
        ret++; // offset by 1 because form 0 isn't listed in the file
    }
    return ret;
}

void LONG_CALL GetMonSpriteCharAndPlttNarcIdsEx(MON_PIC *picdata, u16 species, u8 gender, u8 whichFacing, u8 shiny, u8 form, u32 personality)
{
    if (species == SPECIES_EGG || species == SPECIES_BAD_EGG) {
        // manaphy egg is "bad egg" or form 1 for egg
        species = (species == SPECIES_EGG && form == 1) ? SPECIES_BAD_EGG : SPECIES_EGG;
        gender = MON_MALE;
        whichFacing = MON_PIC_FACING_FRONT;
        shiny = FALSE;
    } else {
        species = PokeOtherFormMonsNoGet(species, form);
    }

    word_to_store_form_at = form;

    picdata->arc_no = ARC_MON_PIC;
    picdata->index_chr = species * 6 + whichFacing + (gender == MON_FEMALE ? 0 : 1);
    picdata->index_pal = species * 6 + 4 + shiny;
    picdata->strike_mons = SPECIES_NONE;
    picdata->form_no = FALSE;
    picdata->personal_rnd = 0;
    if (species == SPECIES_SPINDA && whichFacing == MON_PIC_FACING_FRONT) {
        picdata->strike_mons = SPECIES_SPINDA;
        picdata->form_no = FALSE;
        picdata->personal_rnd = personality;
    }
}

u8 LONG_CALL GetMonPicHeightBySpeciesGenderForm(u16 species, u8 gender, u8 whichFacing, u8 form, u32 pid)
{
    u8 ret;
    (void)pid;
    // Checking whether we need to update species number or not (pre-sanitized form mon)
    if (word_to_store_form_at == 0 && form > 0) {
        species = PokeOtherFormMonsNoGet(species, form);
    }

    ReadWholeNarcMemberByIdPair(&ret, ARC_MON_PIC_HEIGHT, species * 4 + whichFacing + (gender != MON_FEMALE ? 1 : 0));
    return ret;
}

/**
 *  @brief grab pokémon overworld number
 *
 *  @param species base species
 *  @return pokémon overworld number
 */
u16 LONG_CALL GetPokemonOwNum(u16 species)
{
    // new handling just nabs species.  this doesn't generalize 1:1 with a141 access,
    // but i don't think it needs to for the parts that don't generalize.
    return species;
}

/**
 *  @brief grab the hidden ability for a species that already includes the form
 *
 *  @param species pokémon species
 *  @param form form number
 *  @return hidden ability of specific pokémon
 */
u16 GetMonHiddenAbilityAlreadySanitized(u16 species)
{
#ifdef HIDDEN_ABILITIES
    u16 ability = 0;
    ReadFromNarcMemberByIdPair(&ability, ARC_CODE_ADDONS, CODE_ADDON_HIDDEN_ABILITY_LIST, sizeof(u16) * species, sizeof(u16));
    return ability;
#else
    return 0;
#endif // HIDDEN_ABILITIES
}

/**
 *  @brief grab the hidden ability for a species and form
 *
 *  @param species pokémon species
 *  @param form form number
 *  @return hidden ability of specific pokémon
 */
u16 LONG_CALL GetMonHiddenAbility(u16 species, u32 form)
{
#ifdef HIDDEN_ABILITIES
    species = PokeOtherFormMonsNoGet(species, form);
    return GetMonHiddenAbilityAlreadySanitized(species);
#else
    return 0;
#endif // HIDDEN_ABILITIES
}

/**
 *  @brief set a box mon's ability--modified to account for hidden ability+ability capsule flags--should only be used in scripted wild encounters/givepokemon contexts
 *
 *  @param boxmon struct BoxPokemon whose ability to set when being generated
 */
void LONG_CALL SetBoxMonAbility(struct BoxPokemon *boxmon) // actually takes boxmon struct as parameter, but that doesn't need to be properly defined yet
{
    BOOL fastMode;
    int mons_no, form;
    u32 ability1, ability2, hiddenability;
    u32 pid;
    u32 has_hidden_ability, ability_swapped;

    fastMode = BoxMonSetFastModeOn(boxmon);

#ifdef DEBUG_HIDDEN_ABILITIES
    SET_BOX_MON_HIDDEN_ABILITY_BIT(boxmon)
#endif // DEBUG_HIDDEN_ABILITIES

    mons_no = GetBoxMonData(boxmon, MON_DATA_SPECIES, NULL);
    pid = GetBoxMonData(boxmon, MON_DATA_PERSONALITY, NULL);
    form = GetBoxMonData(boxmon, MON_DATA_FORM, NULL);
    ability1 = PokeFormNoPersonalParaGet(mons_no, form, PERSONAL_ABILITY_1);
    ability2 = PokeFormNoPersonalParaGet(mons_no, form, PERSONAL_ABILITY_2);

    if (CheckScriptFlag(HIDDEN_ABILITIES_FLAG) == 1) {
        SET_BOX_MON_HIDDEN_ABILITY_BIT(boxmon)
        has_hidden_ability = 1;
        // need to clear this script flag because this function is used for in-battle form change ability resets as well, which shouldn't happen normally
        ClearScriptFlag(HIDDEN_ABILITIES_FLAG);
    } else {
        has_hidden_ability = GET_BOX_MON_HIDDEN_ABILITY_BIT(boxmon); // dummy_p2_1 & hidden ability mask
    }
    ability_swapped = GET_BOX_MON_SWAP_ABILITY_SLOT_BIT(boxmon);
    mons_no = PokeOtherFormMonsNoGet(mons_no, form);
    hiddenability = GetMonHiddenAbilityAlreadySanitized(mons_no);

    if (has_hidden_ability && hiddenability != 0) {
        SetBoxMonData(boxmon, MON_DATA_ABILITY, (u8 *)&hiddenability);
    } else if (ability2 != 0) {
        u32 ability_to_set;
        if (pid & 1) {
            if (ability_swapped) {
                ability_to_set = ability1;
            } else {
                ability_to_set = ability2;
            }
        } else {
            if (ability_swapped) {
                ability_to_set = ability2;
            } else {
                ability_to_set = ability1;
            }
        }
        SetBoxMonData(boxmon, MON_DATA_ABILITY, (u8 *)&ability_to_set);
    } else {
        SetBoxMonData(boxmon, MON_DATA_ABILITY, (u8 *)&ability1);
    }

    BoxMonSetFastModeOff(boxmon, fastMode);
}


// this is rather english-focused.
// other languages can do whatever they want
u16 sGBACharToDSChars[][2] = {
    {GBA_CHAR_EOS, 0xFFFF},
    {GBA_CHAR_SPACE, 0/*0x01DE*/},
    {GBA_CHAR_E_ACUTE, 0x0168}, // for flabébé
    {GBA_CHAR_e_GRAVE, 0x0188},

    // in order of the Others select screen
    {GBA_CHAR_COMMA, 0x01AD},
    {GBA_CHAR_PERIOD, 0x01AE},
    {GBA_CHAR_COLON, 0x01C4},
    {GBA_CHAR_SEMICOLON, 0x01C5},
    {GBA_CHAR_EXCL_MARK, 0x01AB},
    {GBA_CHAR_QUESTION_MARK, 0x01AC},
    {GBA_CHAR_MALE, 0x01BB},
    {GBA_CHAR_FEMALE, 0x01BC},

    {GBA_CHAR_DBL_QUOTE_LEFT, 0x00EA},
    {GBA_CHAR_DBL_QUOTE_RIGHT, 0x00EB},
    {GBA_CHAR_SGL_QUOTE_LEFT, 0x01B2},
    {GBA_CHAR_SGL_QUOTE_RIGHT, 0x01B3},
    {GBA_CHAR_LEFT_PAREN, 0x01B9},
    {GBA_CHAR_RIGHT_PAREN, 0x01BA},

    {GBA_CHAR_ELLIPSIS, 0x01AF},
    {GBA_CHAR_BULLET, 0x01B0},
    {GBA_CHAR_TILDE, 0x01C3},
    {GBA_CHAR_AT_SIGN, 0x01D0},
    {GBA_CHAR_POUND, 0x01C0},
    {GBA_CHAR_PERCENT, 0x01D2},
    {GBA_CHAR_PLUS, 0x01BD},
    {GBA_CHAR_HYPHEN, 0x01BE},
    {GBA_CHAR_ASTERISK, 0x01BF},
    {GBA_CHAR_SLASH, 0x01B1},
    {GBA_CHAR_EQUALS, 0x01C1},

    {GBA_CHAR_TARGET, 0x01CB},
    {GBA_CHAR_CIRCLE, 0x01CC},
    {GBA_CHAR_SQUARE, 0x01CD},
    {GBA_CHAR_BLACK_TRIANGLE, 0x01CE},
    {GBA_CHAR_RHOMBUS, 0x01CF},
    {GBA_CHAR_SUIT_SPADE, 0x01C6},
    {GBA_CHAR_SUIT_HEART, 0x01C8},
    {GBA_CHAR_SUIT_DIAMOND, 0x01C9},
    {GBA_CHAR_SUIT_CLUB, 0x01C7},
    {GBA_CHAR_STAR, 0x01CA},
    {GBA_CHAR_MUSIC_NOTE, 0x01D1},

    {GBA_CHAR_SUN, 0x01D3},
    {GBA_CHAR_TREBLE_CLEF, 0x01D4},
    {GBA_CHAR_UMBRELLA, 0x01D5},
    {GBA_CHAR_SNOWMAN, 0x01D6},
    {GBA_CHAR_SMILEY, 0x01D7},
    {GBA_CHAR_LAUGHING, 0x01D8},
    {GBA_CHAR_ANGUISH, 0x01D9},
    {GBA_CHAR_ANGRY, 0x01DA},
    {GBA_CHAR_SNORING, 0x01DD},
    {GBA_CHAR_UP_ARROW, 0x01DB},
    {GBA_CHAR_DOWN_ARROW, 0x01DC},

    // technically not possible but whatever
    {GBA_CHAR_CURRENCY, 0x0112},
    {GBA_CHAR_MULT_SIGN, 0x0176},
    {GBA_CHAR_BLACK_TRIANGLE, 0x011F},
    {GBA_CHAR_A_DIAERESIS, 0x0163},
    {GBA_CHAR_O_DIAERESIS, 0x0175},
    {GBA_CHAR_U_DIAERESIS, 0x017B},
    {GBA_CHAR_a_DIAERESIS, 0x0183},
    {GBA_CHAR_o_DIAERESIS, 0x0195},
    {GBA_CHAR_u_DIAERESIS, 0x019B},
};

// 0-9A-Za-z
#define NDS_CHAR_0 0x0121 // '0'
#define NDS_CHAR_9 0x012A // '9'
#define NDS_CHAR_A 0x012B // 'A'
#define NDS_CHAR_Z 0x0144 // 'Z'
#define NDS_CHAR_a 0x0145 // 'a'
#define NDS_CHAR_z 0x015E // 'z'

// idek if this is shorter than the table approach but it feels like it is
static u16 ConvertNdsCharToGba(u16 nds) {
    u32 i, ret = 0;
    if (nds >= NDS_CHAR_0 && nds <= NDS_CHAR_9) {
        ret = nds - NDS_CHAR_0 + GBA_CHAR_0;
    } else if (nds >= NDS_CHAR_A && nds <= NDS_CHAR_Z) {
        ret = nds - NDS_CHAR_A + GBA_CHAR_A;
    } else if (nds >= NDS_CHAR_a && nds <= NDS_CHAR_z) {
        ret = nds - NDS_CHAR_a + GBA_CHAR_a;
    } else {
        for (i = 0; i < NELEMS(sGBACharToDSChars); i++) {
            if (sGBACharToDSChars[i][1] == nds) {
                ret = sGBACharToDSChars[i][0];
                break;
            }
        }
    }
    return ret;
}

static u16 ConvertGbaCharToNds(u16 gba) {
    u32 i, ret = 0;
    if (gba >= GBA_CHAR_0 && gba <= GBA_CHAR_9) {
        ret = gba - GBA_CHAR_0 + NDS_CHAR_0;
    } else if (gba >= GBA_CHAR_A && gba <= GBA_CHAR_Z) {
        ret = gba - GBA_CHAR_A + NDS_CHAR_A;
    } else if (gba >= GBA_CHAR_a && gba <= GBA_CHAR_z) {
        ret = gba - GBA_CHAR_a + NDS_CHAR_a;
    } else {
        for (i = 0; i < NELEMS(sGBACharToDSChars); i++) {
            if (sGBACharToDSChars[i][0] == gba) {
                ret = sGBACharToDSChars[i][1];
                break;
            }
        }
    }
    return ret;
}


struct BoxMonSubstructs {
    PokemonDataBlockA *blockA;
    PokemonDataBlockB *blockB;
    PokemonDataBlockC *blockC;
    PokemonDataBlockD *blockD;
};

/**
 *  @brief edited fields in SetBoxMonData.  can add new fields here and edit existing ones
 *
 *  @param blocks unencrypted data blocks from BoxPokemon structure
 *  @param field MON_DATA_* constant to set
 *  @param data pointer to set data from
 *  @return signal to the hook that it shouldn't return to vanilla handling
 */
BOOL SetBoxMonData_EditedCases(struct BoxMonSubstructs *blocks, u32 field, void *data)
{
    u32 ret = FALSE;
    PokemonDataBlockA *blockA = blocks->blockA;
    PokemonDataBlockB *blockB UNUSED = blocks->blockB;
    PokemonDataBlockC *blockC UNUSED = blocks->blockC;
    PokemonDataBlockD *blockD = blocks->blockD;
    switch (field) {
    case MON_DATA_ABILITY: {
        u16 ability = *((u16 *)data);
        blockA->ability = ability & 0xFF;
        blockA->abilityMSB = (ability >> 8) & 0x01;
#ifdef DEBUG_BOXMONDATA_EDITED_CASES
        debug_printf("[SetBoxMonData] Ability to set %d, LSB %d, MSb %d\n", ability, blockA->ability, blockA->abilityMSB);
#endif
        ret = TRUE;
        break;
    }
    case MON_DATA_EXPERIENCE: {
        u32 experience = *((u32 *)data);
        blockA->exp = experience;
#ifdef DEBUG_BOXMONDATA_EDITED_CASES
        debug_printf("[SetBoxMonData] Experience to set %d\n", blockA->exp);
#endif
        ret = TRUE;
        break;
    }
    case MON_DATA_MET_LEVEL: {
        u8 metLevel = *((u8 *)data);
        blockD->metLevel = metLevel;
#ifdef DEBUG_BOXMONDATA_EDITED_CASES
        debug_printf("[SetBoxMonData] metLevel to set %d\n", blockD->metLevel);
#endif
        ret = TRUE;
        break;
    }
    case MON_DATA_SPECIES_NAME:
    case MON_DATA_NICKNAME_RAW_BYTES:
    case MON_DATA_NICKNAME_FLAT_COMPARE:
    case MON_DATA_NICKNAME_STRING_AND_FLAG:
    case MON_DATA_NICKNAME_STRING:
    case MON_DATA_NICKNAME: {
        // we'll see how this goes naturally
        u16 nameBuf[POKEMON_NAME_LENGTH_EXTENDED];
        u16 *src16;
        u8 *dest8 = (u8 *)(&blockC->nickname[0]);
        String *srcString = NULL;
        if (field == MON_DATA_NICKNAME || field == MON_DATA_NICKNAME_FLAT_COMPARE) {
            src16 = (u16 *)data;
        } else if (field == MON_DATA_SPECIES_NAME || field == MON_DATA_NICKNAME_RAW_BYTES) { // fallback:  if setting raw bytes, just set species name
            GetSpeciesNameIntoArray(blockA->species, HEAPID_DEFAULT, nameBuf);
            src16 = &nameBuf[0];
        } else {
            srcString = (String *)data;
            src16 = (u16 *)(&srcString->data[0]);
        }
        dest8[0] = POKEMON_NAME_EXTENDED_LENGTH_CONTROL_CHAR;
        for (ret = 0; ret < POKEMON_NAME_LENGTH_EXTENDED-1; ret++) {
            BOOL storedEos = FALSE;
            if (storedEos) {
                dest8[ret + 1] = 0x00;
                debug_printf("Storing post-EOS 00...\n");
            } else {
                dest8[ret + 1] = ConvertNdsCharToGba(src16[ret]);
                debug_printf("Storing character %d as %d converted...\n", src16[ret], dest8[ret + 1]);
                if (dest8[ret + 1] == GBA_CHAR_EOS) {
                    storedEos = TRUE;
                }
            }
        }
        // dest8[ret + 1] = GBA_CHAR_EOS;
        ret = TRUE;
        break;
    }
    }
    return ret;
}


/**
 *  @brief edited fields in GetBoxMonData.  can add new fields here and edit existing ones
 *
 *  @param blocks unencrypted data blocks from BoxPokemon structure
 *  @param field MON_DATA_* constant to retrieve
 *  @param data pointer to return data in (if necessary as a structure)
 *  @param retBool pointer to signal to the hook that it shouldn't return to vanilla handling
 *  @return result of GetBoxMonData if one of these fields applies and return data is containable in variable
 */
u32 GetBoxMonData_EditedCases(struct BoxMonSubstructs *blocks, u32 field, void *data, BOOL *retBool)
{
    u32 ret = 0;

    PokemonDataBlockA *blockA = blocks->blockA;
    PokemonDataBlockB *blockB = blocks->blockB;
    PokemonDataBlockC *blockC UNUSED = blocks->blockC;
    PokemonDataBlockD *blockD = blocks->blockD;

    *retBool = FALSE;
    switch (field) {
    case MON_DATA_ABILITY: {
#ifdef DEBUG_BOXMONDATA_EDITED_CASES
        debug_printf("Ability returned: %d\n", (blockA->abilityMSB << 8) | (blockA->ability));
#endif
        ret = (blockA->abilityMSB << 8) | (blockA->ability);
        *retBool = TRUE;
        break;
    }
    case MON_DATA_EXPERIENCE: {
        ret = blockA->exp;
        *retBool = TRUE;
#ifdef DEBUG_BOXMONDATA_EDITED_CASES
        debug_printf("Experience returned: %d\n", ret);
#endif
        break;
    }
    case MON_DATA_MET_LEVEL:
        ret = blockD->metLevel;
        *retBool = TRUE;
#ifdef DEBUG_BOXMONDATA_EDITED_CASES
        debug_printf("Met level returned: %d\n", ret);
#endif
        break;
    case MON_DATA_LEVEL:
        ret = CalcLevelBySpeciesAndExp(blockA->species, blockA->exp);
        *retBool = TRUE;
#ifdef DEBUG_BOXMONDATA_EDITED_CASES
        debug_printf("Current level returned: %d\n", ret);
#endif
        break;
    case MON_DATA_NICKNAME_FLAT_COMPARE:
    case MON_DATA_NICKNAME_STRING_AND_FLAG:
    case MON_DATA_NICKNAME_STRING:
    case MON_DATA_NICKNAME: {
        /* if (boxMon->checksumFailed) {
            GetSpeciesNameIntoArray(SPECIES_MANAPHY_EGG, HEAP_ID_DEFAULT, dest);
        } else { */
        u16 *dest16;
        String *destString = NULL;
        u8 *src8 = (u8 *)(&blockC->nickname[0]);
        if (field == MON_DATA_NICKNAME || field == MON_DATA_NICKNAME_FLAT_COMPARE) {
            dest16 = (u16 *)data;
        } else {
            destString = (String *)data;
            dest16 = destString->data;
        }

        if (src8[0] == POKEMON_NAME_EXTENDED_LENGTH_CONTROL_CHAR) {
            // convert from stored gba encoded name
            u8 *src = &src8[1];
            debug_printf("GBA encoded name.\n");
            for (ret = 0; ret < POKEMON_NAME_LENGTH_EXTENDED; ret++) {
                dest16[ret] = ConvertGbaCharToNds(src[ret]);
                debug_printf("  Returned character %d converts to %d\n", src[ret], dest16[ret]);
                if (src[ret] == GBA_CHAR_EOS) {
                    break;
                }
            }
        } else {
            debug_printf("Normally encoded name.\n");
            for (ret = 0; ret < POKEMON_NAME_LENGTH; ret++) {
                debug_printf("  Returned character %d original encoding.\n", blockC->nickname[ret]);
                dest16[ret] = blockC->nickname[ret];
                if (blockC->nickname[ret] == 0xFFFF) {
                    break;
                }
            }
        }

        // dest16[ret] = 0xFFFF;
        if (destString != NULL) {
            destString->size = ret; // maybe +1 for terminator?
        }
        if (field == MON_DATA_NICKNAME_STRING_AND_FLAG) {
            ret = blockB->isNicknamed;
        }
        *retBool = TRUE;
        break;
    }
    case MON_DATA_NICKNAME_RAW_BYTES: {
        // just copy the nickname bytes directly to the target buffer, return length of name
        u8 *src8 = (u8 *)(&blockC->nickname[0]);
        u8 *dest8 = (u8 *)data;
        for (ret = 0; ret <= POKEMON_NAME_LENGTH_EXTENDED; ret++) {
            dest8[ret] = src8[ret];
            if (dest8[ret] == GBA_CHAR_EOS) {
                break;
            }
        }
        *retBool = TRUE;
        break;
    }
    }
#ifdef DEBUG_BOXMONDATA_EDITED_CASES
    // debug_printf("Modified GetBoxMonData called...\n    blocks %08X,\n    field %d,\n    data %08X,\n    retBool %08X\n", blocks, field, data, retBool);
#endif
    return ret;
}

/**
 *  @brief edited fields in AddBoxMonData.  can add new fields here and edit existing ones
 *
 *  @param blocks unencrypted data blocks from BoxPokemon structure
 *  @param field MON_DATA_* constant to retrieve
 *  @param data value to return data in (if necessary as a structure)
 *  @return signal to the hook that it shouldn't return to vanilla handling
 */
BOOL AddBoxMonData_EditedCases(struct BoxMonSubstructs *blocks, u32 field, int data)
{
#ifdef DEBUG_BOXMONDATA_EDITED_CASES
    debug_printf("Modified AddBoxMonData called... field=%d data=%d\n", field, data);
#endif
    BOOL ret = FALSE;

    PokemonDataBlockA *blockA = blocks->blockA;
    PokemonDataBlockB *blockB UNUSED = blocks->blockB;
    PokemonDataBlockC *blockC UNUSED = blocks->blockC;
    PokemonDataBlockD *blockD UNUSED = blocks->blockD;

    switch (field) {
    case MON_DATA_EXPERIENCE: {
        u32 experience = (u32)data;
        if (blockA->exp + experience > PokeLevelExpGet(blockA->species, 100)) {
            blockA->exp = PokeLevelExpGet(blockA->species, 100);
        } else {
            blockA->exp += experience;
        }
        ret = TRUE;
#ifdef DEBUG_BOXMONDATA_EDITED_CASES
        debug_printf("[AddBoxMonData] Experience to add %d, new experience %d\n", experience, blockA->exp);
#endif
        break;
    }

    case MON_DATA_ABILITY: {
        u16 ability = (u16)data;
        blockA->ability = ability & 0xFF;
        blockA->abilityMSB = (ability >> 8) & 0x01;
        ret = TRUE;
#ifdef DEBUG_BOXMONDATA_EDITED_CASES
        debug_printf("[AddBoxMonData] Ability to set %d, LSB %d, MSb %d\n", ability, blockA->ability, blockA->abilityMSB);
#endif
        break;
    }
    }

    return ret;
}

/**
 *  @brief get species base experience, modified for form.  base experience is no longer in personal
 *
 *  @param species species index
 *  @param form form number
 *  @return base experience
 */
u32 LONG_CALL GetSpeciesBaseExp(u32 species, u32 form)
{
    u16 baseExp;
    species = PokeOtherFormMonsNoGet(species, form); // for whatever reason alternate formes can have different base experiences
    ReadFromNarcMemberByIdPair(&baseExp, ARC_CODE_ADDONS, CODE_ADDON_BASE_EXPERIENCE_LIST, sizeof(u16) * species, sizeof(u16));
    return baseExp;
}

/**
 *  @brief get genesect type from held item
 *
 *  @param item held item
 *  @return type from held item
 */
u32 LONG_CALL GetGenesectType(u16 item) // this may just go unused
{
    switch (item) {
    case ITEM_DOUSE_DRIVE:
        return TYPE_WATER;
    case ITEM_SHOCK_DRIVE:
        return TYPE_ELECTRIC;
    case ITEM_BURN_DRIVE:
        return TYPE_FIRE;
    case ITEM_CHILL_DRIVE:
        return TYPE_ICE;
    }
    return TYPE_NORMAL;
}

/**
 *  @brief get genesect form from held item
 *
 *  @param item held item
 *  @return form from held item
 */
u32 LONG_CALL GetGenesectForme(u16 item)
{
    switch (item) {
    case ITEM_DOUSE_DRIVE:
        return 1;
    case ITEM_SHOCK_DRIVE:
        return 2;
    case ITEM_BURN_DRIVE:
        return 3;
    case ITEM_CHILL_DRIVE:
        return 4;
    }
    return 0;
}

/**
 *  @brief handle form change for arceus and genesect in the box when changing held item
 *
 *  @param bp struct BoxPokemon whose form to update
 */
void LONG_CALL ArceusBoxPokemonFormeChange(struct BoxPokemon *bp)
{
    u32 species = GetBoxMonData(bp, MON_DATA_SPECIES, NULL);
    u32 ability = GetBoxMonData(bp, MON_DATA_ABILITY, NULL);
    u32 item = GetBoxMonData(bp, MON_DATA_HELD_ITEM, NULL);
    u32 form = 0;

    if (species == SPECIES_ARCEUS
        && ability == ABILITY_MULTITYPE) {
        u32 held_effect = GetItemData(item, ITEM_PARAM_HOLD_EFFECT, 0); // heap id 0 gang
        form = GetArceusType(held_effect);
        SetBoxMonData(bp, MON_DATA_FORM, &form);
    }

    if (species == SPECIES_GENESECT) {
        form = GetGenesectForme(item);
        SetBoxMonData(bp, MON_DATA_FORM, &form);
    }
}

/**
 *  @brief extension of ArceusBoxPokemonFormeChange to account for giratina as well
 *
 *  @see ArceusBoxPokemonFormeChange
 *  @param bp struct BoxPokemon whose form to update
 *  @return TRUE if form needs updating; FALSE otherwise
 */
BOOL LONG_CALL HandleBoxPokemonFormeChanges(struct BoxPokemon *bp)
{
    u32 species = GetBoxMonData(bp, MON_DATA_SPECIES, NULL);

    if (species == SPECIES_ARCEUS || species == SPECIES_GENESECT) {
        u32 form_no = GetBoxMonData(bp, MON_DATA_FORM, NULL);

        ArceusBoxPokemonFormeChange(bp);

        if (GetBoxMonData(bp, MON_DATA_FORM, NULL) != form_no) {
            return TRUE;
        }
    } else if (species == SPECIES_GIRATINA) {
        u32 form_no = GetBoxMonData(bp, MON_DATA_FORM, NULL);

        GiratinaBoxPokemonFormChange(bp);

        if (GetBoxMonData(bp, MON_DATA_FORM, NULL) != form_no) {
            return TRUE;
        }
    }

    return FALSE;
}

u32 ALIGN4 partyMenuSignal = 0;

void LoadIconChangeAnim(struct IconFormChangeData *work, struct PartyPokemon *mon)
{
    work->species = GetMonData(mon, MON_DATA_SPECIES, NULL);
    if (partyMenuSignal == 0) {
        switch (work->species) {
        case SPECIES_GIRATINA:
            work->duration = 65; // duration of animation in frames
            work->fileId = 0; // SPA 0 loaded from narc a206
            GiratinaBoxPokemonFormChange(&mon->box);
            break;
        case SPECIES_SHAYMIN:
            work->duration = 35;
            work->fileId = 1;
            break;
        }
    }
}

void _EmitParticles(struct IconFormChangeData *partyMenu)
{
    // still load the open SPA so that the task can unload it later
    LoadOpenSPAToEmitter(partyMenu->particleSystem, OpenSPAFileInHeap(ARC_ICON_FORM_CHANGE_SPA, partyMenu->fileId, HEAP_ID_PARTY_MENU), 0xA, 1);

    if (partyMenuSignal == 0) {
        switch (partyMenu->species) {
        case SPECIES_GIRATINA:
            QueueEmitterWithCallback(partyMenu->particleSystem, 0, particleEmitCallback, partyMenu);
            QueueEmitterWithCallback(partyMenu->particleSystem, 1, particleEmitCallback, partyMenu);
            QueueEmitterWithCallback(partyMenu->particleSystem, 2, particleEmitCallback, partyMenu);
            PlaySE(SEQ_SE_PL_W467109);
            break;
        case SPECIES_SHAYMIN:
            QueueEmitterWithCallback(partyMenu->particleSystem, 0, particleEmitCallback, partyMenu);
            QueueEmitterWithCallback(partyMenu->particleSystem, 1, particleEmitCallback, partyMenu);
            PlaySE(SEQ_SE_PL_W363);
            break;
        }
    }
}

/**
 *  @brief modify PokeListProc_End to increase party size so that when Reshiram/Zekrom are added back from DNA Splicers there are no crashes
 *
 *  @param proc work structure
 *  @param seq step in PokeListProc_End sequence
 */
u32 LONG_CALL PokeListProc_End_Extend(void *proc, int *seq) // finally add to pokecount so that icons are fine
{
    struct PartyMenu *wk = PROC_GetWork(proc);

    if (partyMenuSignal == 1) {
        partyMenuSignal = 0;
        wk->args->party->count++;
    }

    return PokeListProc_End(proc, seq);
}

/**
 *  @brief change a PartyPokemon to form, recalculating stats and ability
 *
 *  @param pp PartyPokemon whose form to change
 *  @param form form number
 */
void LONG_CALL ChangePartyPokemonToForm(struct PartyPokemon *pp, u32 form)
{
    if (form != GetMonData(pp, MON_DATA_FORM, NULL)) {
        SetMonData(pp, MON_DATA_FORM, &form);
        RecalcPartyPokemonStats(pp);
        ResetPartyPokemonAbility(pp);
    }
}

/**
 *  @brief swap out oldMove with newMove in a PartyPokemon's learnset (if it exists)
 *
 *  @param pp PartyPokemon whose move to swap
 *  @param oldMove move to be replaced
 *  @param newMove move that will be written
 */
void LONG_CALL SwapPartyPokemonMove(struct PartyPokemon *pp, u32 oldMove, u32 newMove)
{
    for (u32 i = 0; i < 4; i++) {
        if (GetMonData(pp, MON_DATA_MOVE1 + i, NULL) == oldMove) {
            SetMonData(pp, MON_DATA_MOVE1 + i, &newMove);
            u32 maxPP = GetMonData(pp, MON_DATA_MOVE1MAXPP + i, NULL);
            if (GetMonData(pp, MON_DATA_MOVE1PP + i, NULL) > maxPP) {
                SetMonData(pp, MON_DATA_MOVE1PP + i, &maxPP);
            }
            break;
        }
    }
}

/**
 *  @brief combine ChangePartyPokemonToForm and SwapPartyPokemonMove
 *
 *  @see ChangePartyPokemonToForm
 *  @see SwapPartyPokemonMove
 */
void LONG_CALL ChangePartyPokemonToFormSwapMove(struct PartyPokemon *pp, u32 form, u32 oldMove, u32 newMove)
{
    if (form != GetMonData(pp, MON_DATA_FORM, NULL)) {
        ChangePartyPokemonToForm(pp, form);
        SwapPartyPokemonMove(pp, oldMove, newMove);
    }
}

/**
 *  @brief grab current season from the RTC settings
 *
 *  @return current season
 */
u32 LONG_CALL GrabCurrentSeason(void)
{
    struct RTCDate date;
    GF_RTC_CopyDate(&date);

    return ((u8)(date.month - 1)) % 4;
}

/**
 *  @brief update passive forms (gender and deerling seasons)
 *
 *  @param pp PartyPokemon whose form to update (if applicable)
 */
void LONG_CALL UpdatePassiveForms(struct PartyPokemon *pp)
{
    u32 species = GetMonData(pp, MON_DATA_SPECIES, NULL);
    u32 pid = GetMonData(pp, MON_DATA_PERSONALITY, NULL);
    u32 form = 0;
    BOOL shouldUpdate = TRUE;

    switch (species) {
#ifdef IMPLEMENT_DYNAMIC_WILD_SPECIES_FORMS
    case SPECIES_DEERLING:
    case SPECIES_SAWSBUCK:
        form = GrabCurrentSeason(); // update to the current season
        break;
#endif
    case SPECIES_UNFEZANT:
    case SPECIES_FRILLISH:
    case SPECIES_JELLICENT:
#ifdef IMPLEMENT_DYNAMIC_WILD_SPECIES_FORMS
    case SPECIES_MEOWSTIC:
    case SPECIES_INDEEDEE:
    case SPECIES_OINKOLOGNE:
    case SPECIES_BASCULEGION:
#endif
        form = gf_rand() & 1; // 1/2 male
        break;
#ifdef IMPLEMENT_DYNAMIC_WILD_SPECIES_FORMS
    case SPECIES_PYROAR:
        form = (gf_rand() % 8 != 0); // 1/8 male
        break;
#endif
    case SPECIES_DUNSPARCE: // TODO: move to evolution function
#ifdef IMPLEMENT_DYNAMIC_WILD_SPECIES_FORMS
    case SPECIES_DUDUNSPARCE: // This is not the case for wild Dudunsparce (including those encountered in Tera Raid Battles), as these will always be in Two-Segment Form regardless of their encryption constant value.
#endif
    case SPECIES_TANDEMAUS: // TODO: move to evolution function
#ifdef IMPLEMENT_DYNAMIC_WILD_SPECIES_FORMS
    case SPECIES_MAUSHOLD:
#endif
        form = (pid % 100 == 0); // 1/100 three seg / family of three
        break;
#ifdef IMPLEMENT_DYNAMIC_WILD_SPECIES_FORMS
    case SPECIES_FLABEBE:
    case SPECIES_FLOETTE:
    case SPECIES_FLORGES:
        form = gf_rand() % 5; // allow any color to show up
        break;
    case SPECIES_PUMPKABOO:
    case SPECIES_GOURGEIST:
        form = gf_rand() % 4; // allow any size to show up
        break;
    case SPECIES_MINIOR:
        form = gf_rand() % 7; // allow any color to show up
        break;
    case SPECIES_SINISTEA:
    case SPECIES_POLTEAGEIST:
    case SPECIES_SINISTCHA:
    case SPECIES_POLTCHAGEIST:
        form = (gf_rand() % 20 == 0); // 5% authentic / masterpiece
        break;
    case SPECIES_TATSUGIRI:
        form = gf_rand() % 3; // equal chance for all forms
        break;
#endif
    default:
        shouldUpdate = FALSE;
    }

    if (shouldUpdate) {
        SetMonData(pp, MON_DATA_FORM, &form);
        RecalcPartyPokemonStats(pp);
        ResetPartyPokemonAbility(pp);
    }
}

/**
 *  @brief run through a party and update all of the deerling forms if present
 *
 *  @param party Party to run through to check for deerling
 */
BOOL LONG_CALL Party_UpdateDeerlingSeasonForm(struct Party *party)
{
    u32 ret = FALSE;

#ifdef IMPLEMENT_SEASONS
    for (int i = 0; i < party->count; i++) {
        struct PartyPokemon *pp = Party_GetMonByIndex(party, i);
        u32 species = GetMonData(pp, MON_DATA_SPECIES, NULL);
        u32 newForm = GrabCurrentSeason();
        if (newForm != GetMonData(pp, MON_DATA_FORM, NULL) && (species == SPECIES_DEERLING || species == SPECIES_SAWSBUCK)) {
            SetMonData(pp, MON_DATA_FORM, &newForm);
            ret = TRUE;
        }
    }
#endif

    return ret;
}

/**
 *  @brief function that attempts to reset shaymin from sky form when the RTC passes min_max
 *         expanded to allow for deerling forms to update when season changes
 *
 *  @param party party to run through and reset shaymin in/update deerling form
 *  @param min_max
 *  @param time
 *  @return TRUE if form change for shaymin is happening; FALSE otherwise
 */
BOOL LONG_CALL Party_TryResetShaymin(struct Party *party, int min_max, const struct RTCTime *time)
{
    u32 ret = FALSE;
    // new:  deerling handling
    ret = Party_UpdateDeerlingSeasonForm(party);

    // shaymin handling from pokeheartgold
    int hour, minute;
    if (time->hour >= 20 || time->hour < 4) {
        hour = time->hour;
        if (hour < 4) {
            hour += 24;
        }
        minute = time->minute + 60 * (hour - 20);
        if (minute < min_max + 1) {
            Party_ResetAllShayminToLandForme(party);
            ret = TRUE;
        } /* else {
             return FALSE;
         }*/
    } else {
        hour = time->hour;
        minute = time->minute + 60 * (hour - 4);
        if (minute < min_max) {
            Party_ResetAllShayminToLandForme(party);
            ret = TRUE;
        } /* else {
             return FALSE;
         }*/
    }

    return ret;
}

void LONG_CALL InheritMoves(struct PartyPokemon *egg, struct BoxPokemon *father, struct BoxPokemon *mother)
{
    u32 ovyId, offset;
    void (*internalFunc)(struct PartyPokemon *, struct BoxPokemon *, struct BoxPokemon *);

    ovyId = OVERLAY_INHERITMOVES;
    offset = 0x023C0400 | 1;

    HandleLoadOverlay(ovyId, 2);
    internalFunc = (void (*)(struct PartyPokemon *, struct BoxPokemon *, struct BoxPokemon *))offset;
    internalFunc(egg, father, mother);
    UnloadOverlayByID(ovyId);
}

/**
 *  @brief check if 2 PartyPokemon are essentially the same PartyPokemon beyond duplication/RNG manipulation
 *         checks species, pid, ot id, raw stats, and iv's
 *
 *  @param pokemon1 first PartyPokemon to compare
 *  @param pokemon2 second PartyPokemon to compare
 *  @return TRUE if the PartyPokemon are identical
 */
u32 LONG_CALL CheckIfMonsAreEqual(struct PartyPokemon *pokemon1, struct PartyPokemon *pokemon2)
{
    if ((int *)pokemon1 == (int *)pokemon2) {
        return TRUE;
    }

    if (GetMonData(pokemon1, MON_DATA_SPECIES, NULL) == GetMonData(pokemon2, MON_DATA_SPECIES, NULL)
        && GetMonData(pokemon1, MON_DATA_PERSONALITY, NULL) == GetMonData(pokemon2, MON_DATA_PERSONALITY, NULL)
        && GetMonData(pokemon1, MON_DATA_OTID, NULL) == GetMonData(pokemon2, MON_DATA_OTID, NULL)) {
        for (int i = MON_DATA_STATUS; i <= MON_DATA_SPECIAL_DEFENSE; i++) // all the raw stats
        {
            if (GetMonData(pokemon1, i, NULL) != GetMonData(pokemon2, i, NULL)) {
                return FALSE;
            }
        }
        for (int i = MON_DATA_MOVE1; i <= MON_DATA_SPDEF_IV; i++) // moves, pp, iv's
        {
            if (GetMonData(pokemon1, i, NULL) != GetMonData(pokemon2, i, NULL)) {
                return FALSE;
            }
        }

        return TRUE;
    }

    return FALSE;
}

/**
 *  @brief get the evolution species for a pokemon.  generalized depending on context
 *         also set form depending on the evolution structure read from armips/data/evodata.s
 *
 *  @param party Party to check through for remoraid and such
 *  @param pokemon PartyPokemon to potentially evolve
 *  @param context EVOCTX_* constant deciding which evolution methods to check
 *  @param usedItem item used on the PartyPokemon, if applicable
 *  @param method_ret pointer to an integer to store the evolution method that was used to evolve
 *  @return the target species to evolve into
 */
u16 LONG_CALL GetMonEvolution(struct Party *party, struct PartyPokemon *pokemon, u8 context, u16 usedItem, int *method_ret)
{
    u32 ovyId, target, offset;
    u16 (*internalFunc)(struct Party *, struct PartyPokemon *, u8, u16, int *);

    if (IsOverlayLoaded(OVERLAY_BATTLE_EXTENSION) || IsOverlayLoaded(OVERLAY_PARTY_HANDLEUSEITEMONMON)) // during battles it needs to be loaded to a separate location.  we have 2 overlays for this
    {
        ovyId = OVERLAY_GETMONEVOLUTION_BATTLE;
        offset = 0x021FBE60 | 1;
    } else {
        ovyId = OVERLAY_GETMONEVOLUTION_SPECIFIC;
        offset = 0x023C0400 | 1;
    }
    HandleLoadOverlay(ovyId, 2);
    // clang-format off
    internalFunc = (u16 (*)(struct Party *, struct PartyPokemon *, u8, u16, int *))(offset);
    // clang-format on
    target = internalFunc(party, pokemon, context, usedItem, method_ret);
    UnloadOverlayByID(ovyId);

    return target;
}

/**
 *  @brief grab the sex given species, pid, and form
 *
 *  @param species species id
 *  @param pid personality id
 *  @param form form number
 *  @return POKEMON_GENDER_* constant describing which gender the pokémon is
 */
u32 LONG_CALL GrabSexFromSpeciesAndForm(u32 species, u32 pid, u32 form)
{
    u32 genderRatio = PokeFormNoPersonalParaGet(species, form, PERSONAL_GENDER_RATIO);
    switch (genderRatio) {
    case 0: // fully male
        return POKEMON_GENDER_MALE;
    case 254: // fully female
        return POKEMON_GENDER_FEMALE;
    case 255: // unknown
        return POKEMON_GENDER_UNKNOWN;
    }

    if (genderRatio > (pid & 0xFF)) {
        return POKEMON_GENDER_FEMALE;
    }

    return POKEMON_GENDER_MALE;
}

/**
 *  @brief get the sex of a BoxPokemon
 *
 *  @param bp BoxPokemon whose sex to get
 *  @return sex of passed BoxPokemon as POKEMON_GENDER_* constant
 */
u32 LONG_CALL GetBoxMonSex(struct BoxPokemon *bp)
{
    u32 species, pid, flag, form;

    flag = BoxMonSetFastModeOn(bp);
    species = GetBoxMonData(bp, MON_DATA_SPECIES, NULL);
    pid = GetBoxMonData(bp, MON_DATA_PERSONALITY, NULL);
    form = GetBoxMonData(bp, MON_DATA_FORM, NULL);
    BoxMonSetFastModeOff(bp, flag);

    return GrabSexFromSpeciesAndForm(species, pid, form);
}

/**
 *  @brief get the pokémon overworld tag from species, form, and gender
 *
 *  @param species species index
 *  @param form form number
 *  @param isFemale TRUE if female; FALSE otherwise
 *  @return .tag entry in gOWTagToFileNum
 */
u16 LONG_CALL get_mon_ow_tag(u16 species, u32 form, u32 isFemale)
{
    u32 ret = MON_OVERWORLD_TAG_START, formFemaleIndex = 0;

    formFemaleIndex = OverworldModelLookupHasFemaleForm(species);

    if (species == SPECIES_PIKACHU && isFemale && form == 0) {
        // pikachu is sooo special because it has female and forms.  the forms are handled by the default handling below
        ret += SPECIES_PIKACHU_OVERWORLD_FEMALE;
    } else if (formFemaleIndex) {
        // if female matters, then we are set to ignore form handling and find the female overworld tag
        if (isFemale && form == 0 && formFemaleIndex & OW_FEMALE_MASK) {
            ret += (formFemaleIndex & (~OW_FEMALE_MASK)); // should be set to directly return female overworld returned from OverworldModelLookupHasFemaleForm
        } else if (form != 0) {
            ret += (formFemaleIndex + form - 1);
        } else {
            ret += species;
        }
    } else {
        ret += GetSpeciesBasedOnForm(species, form);
    }

    if (form != 0 && IsOverlayLoaded(OVERLAY_FIELD) && ObjectEvent_GetGraphicsInfo(ret) == NULL) {
        return get_mon_ow_tag(species, 0, isFemale);
    }

    return ret;
}

/**
 *  @brief lookup whether or not the species has female overworld form that isn't defined as a completely separate form
 *
 *  @param species species index
 *  @return FALSE if no form or female handling for overworlds; the base index otherwise.  e.g. SPECIES_PICHU would return
 */
u32 LONG_CALL OverworldModelLookupHasFemaleForm(u32 species)
{
    u32 ret = 0;
    ReadFromNarcMemberByIdPair(&ret, ARC_CODE_ADDONS, CODE_ADDON_OVERWORLD_FORM_FEMALE, sizeof(u16) * (species), sizeof(u16));
    return ret;
}

/**
 *  @brief give a PartyPokemon to the player given species, level, form, ability, etc.
 *
 *  @param heapId heap to use for memory here
 *  @param saveData saveData as gotten from SaveBlock2_get()
 *  @param species species index
 *  @param level level of the given PartyPokemon
 *  @param forme form number
 *  @param ability ability index
 *  @param heldItem held item index
 *  @param ball ball id
 *  @param encounterType encounter type
 *  @return TRUE if successful; FALSE otherwise
 */
BOOL LONG_CALL GiveMon(int heapId, void *saveData, int species, int level, int forme, u8 ability, u16 heldItem, int ball, int encounterType)
{
    struct Party *party;
    struct PartyPokemon *pokemon;
    void *profile;
    u32 sp1C;
    BOOL result;

    profile = Sav2_PlayerData_GetProfileAddr(saveData);
    party = SaveData_GetPlayerPartyPtr(saveData);

    pokemon = AllocMonZeroed(heapId);
    ZeroMonData(pokemon);
    CreateMon(pokemon, species, level, 32, FALSE, 0, 0, 0);
    sub_020720FC(pokemon, profile, ITEM_POKE_BALL, ball, encounterType, heapId);
    sp1C = heldItem;
    SetMonData(pokemon, MON_DATA_HELD_ITEM, &sp1C);
    SetMonData(pokemon, MON_DATA_FORM, &forme);

    if (forme != 0) // reinitialize moves for different learnsets
    {
        InitBoxMonMoveset(&pokemon->box);
    }

    RecalcPartyPokemonStats(pokemon); // recalculate stats

    if (CheckScriptFlag(HIDDEN_ABILITIES_FLAG) == 1) {
        SET_MON_HIDDEN_ABILITY_BIT(pokemon)
        // need to clear this script flag because this function is used for in-battle form change ability resets as well, which shouldn't happen normally
        ClearScriptFlag(HIDDEN_ABILITIES_FLAG);
    }

    if (ability != 0) {
        SetMonData(pokemon, MON_DATA_ABILITY, &ability);
    } else {
        ResetPartyPokemonAbility(pokemon); // with the flag set, the hidden ability should be set
    }
    result = PokeParty_Add(party, pokemon);
    if (result) {
        UpdatePokedexWithReceivedSpecies(saveData, pokemon);
    }
    sys_FreeMemoryEz(pokemon);

    return result;
}

extern u32 space_for_setmondata;

/**
 *  @brief create BoxPokemon given the parameters
 *
 *  @param boxmon BoxPokemon to fill out
 *  @param species species index
 *  @param level level the BoxPokemon should be set at
 *  @param pow iv to set flat across the board; else set randomly
 *  @param rndflag if TRUE, use rnd for the personality id
 *  @param rnd if rndflag is TRUE, personality id
 *  @param idflag if TRUE, use id for original trainer id
 *  @param id if idflag is TRUE, original trainer id
 */
void LONG_CALL CreateBoxMonData(struct BoxPokemon *boxmon, int species, int level, int pow, int rndflag, u32 rnd, int idflag, u32 id)
{
    // u16 sum;
    u32 i, j;
    BOOL flag;

    u32 title, language;
    title = VERSION_GOLD;
    language = LANG_ENGLISH;

    BoxMonInit(boxmon);

    flag = BoxMonSetFastModeOn(boxmon);

    if (!rndflag) {
        rnd = (gf_rand() | (gf_rand() << 16));
    }
    SetBoxMonData(boxmon, MON_DATA_PERSONALITY, (u8 *)&rnd);

    if (idflag == ID_NO_SHINY) {
        do {
            id = (gf_rand() | (gf_rand() << 16));
        } while (SHINY_CHECK(id, rnd));
    } else if (idflag != ID_SET) {
        id = 0;
    }

    // this function or AddWildPartyPokemon could both get here first
    // and since both functions will initialize the moveset,
    // we need the form to be set correctly in either case
    if (space_for_setmondata != 0) {
        SetBoxMonData(boxmon, MON_DATA_FORM, (u8 *)&space_for_setmondata);
    }

    SetBoxMonData(boxmon, MON_DATA_OTID, (u8 *)&id);
    SetBoxMonData(boxmon, MON_DATA_GAME_LANGUAGE, (u8 *)&language);
    SetBoxMonData(boxmon, MON_DATA_SPECIES, (u8 *)&species);
    SetBoxMonData(boxmon, MON_DATA_SPECIES_NAME, NULL);

    i = PokeLevelExpGet(species, level);
    SetBoxMonData(boxmon, MON_DATA_EXPERIENCE, (u8 *)&i);

    i = PokePersonalParaGet(species, PERSONAL_BASE_FRIENDSHIP);
    SetBoxMonData(boxmon, MON_DATA_FRIENDSHIP, (u8 *)&i);

    SetBoxMonData(boxmon, MON_DATA_MET_LEVEL, (u8 *)&level);
    SetBoxMonData(boxmon, MON_DATA_GAME_VERSION, (u8 *)&title);
    i = ITEM_POKE_BALL;
    SetBoxMonData(boxmon, MON_DATA_POKEBALL, (u8 *)&i);

    if (pow <= MAX_IVS) {
        SetBoxMonData(boxmon, MON_DATA_HP_IV, (u8 *)&pow);
        SetBoxMonData(boxmon, MON_DATA_ATK_IV, (u8 *)&pow);
        SetBoxMonData(boxmon, MON_DATA_DEF_IV, (u8 *)&pow);
        SetBoxMonData(boxmon, MON_DATA_SPEED_IV, (u8 *)&pow);
        SetBoxMonData(boxmon, MON_DATA_SPATK_IV, (u8 *)&pow);
        SetBoxMonData(boxmon, MON_DATA_SPDEF_IV, (u8 *)&pow);
    } else { // why the fuck is it done like this
        i = gf_rand();
        j = (i & (0x001f << 0)) >> 0;
        SetBoxMonData(boxmon, MON_DATA_HP_IV, (u8 *)&j);
        j = (i & (0x001f << 5)) >> 5;
        SetBoxMonData(boxmon, MON_DATA_ATK_IV, (u8 *)&j);
        j = (i & (0x001f << 10)) >> 10;
        SetBoxMonData(boxmon, MON_DATA_DEF_IV, (u8 *)&j);
        i = gf_rand();
        j = (i & (0x001f << 0)) >> 0;
        SetBoxMonData(boxmon, MON_DATA_SPEED_IV, (u8 *)&j);
        j = (i & (0x001f << 5)) >> 5;
        SetBoxMonData(boxmon, MON_DATA_SPATK_IV, (u8 *)&j);
        j = (i & (0x001f << 10)) >> 10;
        SetBoxMonData(boxmon, MON_DATA_SPDEF_IV, (u8 *)&j);
    }

    i = PokePersonalParaGet(species, PERSONAL_ABILITY_1);
    j = PokePersonalParaGet(species, PERSONAL_ABILITY_2);
    if (j != 0) {
        if (rnd & 1) {
            SetBoxMonData(boxmon, MON_DATA_ABILITY, (u8 *)&j);
        } else {
            SetBoxMonData(boxmon, MON_DATA_ABILITY, (u8 *)&i);
        }
    } else {
        SetBoxMonData(boxmon, MON_DATA_ABILITY, (u8 *)&i);
    }

    i = GetBoxMonGender(boxmon);
    SetBoxMonData(boxmon, MON_DATA_GENDER, (u8 *)&i);
    InitBoxMonMoveset(boxmon);
    BoxMonSetFastModeOff(boxmon, flag);
}

/**
 *  @brief revert a form change at the end of a battle
 *
 *  @param pp PartyPokemon whose form to potentially revert
 *  @param species species index
 *  @param form_no form number
 *  @return TRUE if form was reverted; FALSE otherwise
 */
bool8 LONG_CALL RevertFormChange(struct PartyPokemon *pp, u16 species, u8 form_no)
{
    u32 ret = FALSE;
    int work;

    // use this chance to make bad poisoning normal poison at the end of battle
    work = GetMonData(pp, MON_DATA_STATUS, NULL);
    if (work & STATUS_BAD_POISON) {
        work &= ~(STATUS_BAD_POISON);
        work |= STATUS_POISON;
        SetMonData(pp, MON_DATA_STATUS, &work);
    }
    work = 0; // reset work variable so that the form is fine

    if (form_no != 0) {
        u16 newSpecies;
        ReadFromNarcMemberByIdPair(&newSpecies, ARC_CODE_ADDONS, CODE_ADDON_FORM_DATA, sizeof(u16) * (32 * species + form_no - 1), sizeof(u16));
        ret = ((newSpecies & NEEDS_REVERSION) != 0); // initial return
        newSpecies &= ~(NEEDS_REVERSION);
        // invalid form entry specified or form does not require reversion--return
        if (newSpecies == 0 || ret == FALSE) {
            return FALSE;
        }
        // Form
        ReadFromNarcMemberByIdPair(&work, ARC_CODE_ADDONS, CODE_ADDON_FORM_REVERSION_MAPPING, sizeof(u16) * (newSpecies - SPECIES_MEGA_START), sizeof(u16));

        SetMonData(pp, MON_DATA_FORM, &work);
        correct_zacian_zamazenta_kyurem_moves_for_form(pp, work, 0);
        RecalcPartyPokemonStats(pp);
        ResetPartyPokemonAbility(pp);
        ret = TRUE;
    }
    return ret;
}

u32 gLastPokemonLevelForMoneyCalc;

/**
 *  @brief set the hidden ability specifically for the starter
 *
 *  @param party unused
 *  @param pp PartyPokemon whose hidden ability to set
 */
void set_starter_hidden_ability(struct Party *party UNUSED, struct PartyPokemon *pp)
{
    if (CheckScriptFlag(HIDDEN_ABILITIES_STARTERS_FLAG) == 1) {
        SET_MON_HIDDEN_ABILITY_BIT(pp)
        SetBoxMonAbility((void *)&pp->box);
    }
}

/**
 *  @brief clear a PartyPokemon's moves by setting them to zero
 *
 *  @param pokemon PartyPokemon whose moves to clear
 */
void LONG_CALL ClearMonMoves(struct PartyPokemon *pokemon)
{
    int null = 0;
    for (int i = 0; i < 4; i++) {
        SetMonData(pokemon, MON_DATA_MOVE1 + i, &null);
    }
}

/**
 *  @brief hatch a PartyPokemon--creates a new PartyPokemon and initializes a few characteristics
 *
 *  @param pokemon PartyPokemon that is hatching
 *  @param heapId heap whose memory to use
 */
void sub_0206D328(struct PartyPokemon *pokemon, u32 heapId)
{
    u16 nickname[11 + 1];
    u8 isEgg = 70;
    u8 hasNickname = FALSE;
    u8 pokeball = 4; // poke ball
    u8 metLevel = 0;

    u16 dummy_p2_1 = GetMonData(pokemon, MON_DATA_RESERVED_113, NULL); // hidden ability field

    sub_0206D038(pokemon, heapId); // carries over egg values to a clean mon
    SetMonData(pokemon, MON_DATA_IS_EGG, &isEgg);
    GetSpeciesNameIntoArray(GetMonData(pokemon, MON_DATA_SPECIES, NULL), 0, nickname);
    SetMonData(pokemon, MON_DATA_NICKNAME, nickname);
    SetMonData(pokemon, MON_DATA_HAS_NICKNAME, &hasNickname);
    SetMonData(pokemon, MON_DATA_POKEBALL, &pokeball);
    SetMonData(pokemon, MON_DATA_MET_LEVEL, &metLevel);
    SetMonData(pokemon, MON_DATA_RESERVED_113, &dummy_p2_1);
    RecalcPartyPokemonStats(pokemon);

    ResetPartyPokemonAbility(pokemon);
}

u32 storeShayminForm = 0;

/**
 *  @brief grab the cry index given species and form
 *
 *  @param species species index
 *  @param form form number
 *  @return cry index in sdat
 */
u32 GrabCryNumSpeciesForm(u32 species, u32 form)
{
    u32 newSpecies = 0;

    // manually map all of the limbo slots to bulbasaur's cry
    if (species > SPECIES_ARCEUS && species < SPECIES_VICTINI) {
        species = SPECIES_BULBASAUR;
    }

    // debug_printf("[GrabCryNumSpeciesForm] species = %d, form = %d\n", species, form)

    // battles are fucking stupid and pass in species already adjusted for form.  need to revert to base species and extract form
    if (species > SPECIES_MAX_MON_NUM) {
        // if form-adjusted species is passed in, no need to call it to grab it again
        newSpecies = species;
        form = GetFormFromAdjustedForm(species);
        species = GetBaseSpeciesFromAdjustedForm(species);
    }
    // shaymin has to have some hacks to get this to work proper because of the same battle stuff above
    else if (species == SPECIES_SHAYMIN) {
        register u32 retAddr asm("lr");
        if (retAddr == 0x020069BF) {
            storeShayminForm = form;
        } else if (retAddr == 0x020063E5 || retAddr == 0x02006241) {
            if (!storeShayminForm) {
                return species;
            }
        }
    } else if (form == 0) // can just return species for the cry if it is base form
    {
        return species;
    } else {
        // need to grab form-adjusted species otherwise
        newSpecies = PokeOtherFormMonsNoGet(species, form);
    }

    // handle megas in a way such that it's not added to the already-bad switch
    if (newSpecies >= SPECIES_MEGA_START && newSpecies <= MAX_MEGA_NUM) {
        return newSpecies - SPECIES_MEGA_START + CRY_SPECIES_BASE_VENUSAUR;
    }

    // handle the rest of the species
    switch (species) {
    case SPECIES_SHAYMIN:
        return CRY_SPECIES_SHAYMIN; // form is already nonzero
    case SPECIES_TORNADUS:
        return CRY_SPECIES_BASE_TORNADUS;
    case SPECIES_THUNDURUS:
        return CRY_SPECIES_BASE_THUNDURUS;
    case SPECIES_LANDORUS:
        return CRY_SPECIES_BASE_LANDORUS;
    case SPECIES_ENAMORUS:
        return CRY_SPECIES_BASE_ENAMORUS;
    case SPECIES_KYUREM:
        return CRY_SPECIES_BASE_KYUREM + form - 1;
    case SPECIES_PUMPKABOO:
        if (form == 3) {
            return CRY_SPECIES_BASE_PUMPKABOO;
        }
        break;
    case SPECIES_GOURGEIST:
        if (form == 3) {
            return CRY_SPECIES_BASE_GOURGEIST;
        }
        break;
    case SPECIES_HOOPA:
        return CRY_SPECIES_BASE_HOOPA;
    case SPECIES_ORICORIO:
        return CRY_SPECIES_BASE_ORICORIO + form - 1;
    case SPECIES_LYCANROC:
        return CRY_SPECIES_BASE_LYCANROC + form - 1;
    case SPECIES_WISHIWASHI:
        return CRY_SPECIES_BASE_WISHIWASHI;
    case SPECIES_NECROZMA:
        return CRY_SPECIES_BASE_NECROZMA + form - 1;
    case SPECIES_ZACIAN:
        return CRY_SPECIES_BASE_ZACIAN;
    case SPECIES_ZAMAZENTA:
        return CRY_SPECIES_BASE_ZAMAZENTA;
    case SPECIES_URSHIFU:
        return CRY_SPECIES_BASE_URSHIFU;
    case SPECIES_CALYREX:
        return CRY_SPECIES_BASE_CALYREX + form - 1;
    case SPECIES_MAUSHOLD:
        return CRY_SPECIES_BASE_MAUSHOLD;
    }
    return species;
}

/**
 *  @brief check if a poké ball can be used from the bag in wild double battles
 *         checks if both wild mons are still alive
 *
 *  @param sp global battle structure
 *  @return TRUE if can use the poké ball; FALSE otherwise
 */
u32 CheckCanUseBallOnDoublesFromBag(struct BattleStruct *sp)
{
    if (sp->battlemon[1].hp && sp->battlemon[3].hp) {
        return FALSE;
    }
    return TRUE;
}

/**
 *  @brief grab the nature of a BoxPokemon factoring in the nature mint override field
 *
 *  @param boxMon BoxPokemon whose nature to grab
 *  @return nature of the BoxPokemon factoring in nature override
 */
u8 LONG_CALL GetBoxMonNatureCountMints(struct BoxPokemon *boxMon)
{
    BOOL decry = BoxMonSetFastModeOn(boxMon);
    u32 personality = GetBoxMonData(boxMon, MON_DATA_PERSONALITY, NULL);
    u32 nature_override = GET_BOX_MON_NATURE_OVERRIDE(boxMon);
    BoxMonSetFastModeOff(boxMon, decry);

    if (nature_override != 0) {
        return nature_override - 1;
    }
    // lord forgive me, i know not what i do
    // modulo operator in this world is only signed!  0x80000000 % 25 = 23
    // could just use GetNatureFromPersonality from the rom, but this was a good exercise anyway
    if (personality & 0x80000000) {
        personality = ((((u32)personality & 0x7FFFFFFF) % 25) + 23) % 25;
    } else {
        personality %= 25;
    }

    return personality;
}

/**
 *  @brief grab the encounter slot that should be forced when static/magnet pull proc
 *         needed to fix the crash caused by static and magnet pull
 *
 *  @param inData WildEncounterWork array to parse through for matching type
 *  @param inListNum amount of entries in inData
 *  @param type type to check for
 *  @param outNo encounter slot that is forced
 */
BOOL SetFixedWildEncounter(const WildEncounterWork *inData, const u8 inListNum, const u8 type, u8 *outNo)
{
    u8 same_type[12];
    u32 cnt, i, type1, type2;
    for (i = 0; i < 12; i++) {
        same_type[i] = 0;
    }
    cnt = 0;
    for (i = 0; i < inListNum; i++) {
        u16 newSpecies = PokeOtherFormMonsNoGet(inData[i].species, inData[i].form);
        type1 = PokePersonalParaGet(newSpecies, PERSONAL_TYPE_1);
        type2 = PokePersonalParaGet(newSpecies, PERSONAL_TYPE_2);
        if ((type1 == type) || (type2 == type)) {
            same_type[cnt++] = i;
        }
    }
    if (cnt == 0 || cnt == inListNum) {
        return FALSE;
    }
    *outNo = same_type[gf_rand() % cnt];
    return TRUE;
}

/**
 *  @brief perform shiny check given ot id and pid
 *
 *  @param otid original trainer id
 *  @param pid personality id
 *  @returns TRUE if otid and pid show a shiny pokémon; FALSE otherwise
 */
BOOL LONG_CALL CalcShininessByOtIdAndPersonality(u32 otid, u32 pid)
{
    return SHINY_CHECK(otid, pid);
}

/**
 *  @brief adjust the pid to be shiny such that it keeps substructures in the same order
 *
 *  @param otid original trainer id
 *  @param pid personality id
 *  @returns adjusted pid to be a shiny without corrupting the mon
 */
u32 LONG_CALL GenerateShinyPIDKeepSubstructuresIntact(u32 otId, u32 pid)
{
    /*
        see: https://github.com/pret/pokeheartgold/blob/4d4037e05713e267b337aeb81abcbdd395c1f3ac/src/pokemon.c#L3955
        substructure order is determined in GetSubstruct at the above link.  it uses the 5 bits occupied by 0x0003E000 to select the order.
        when generating this, i just add the random number at the end to prevent every shiny given out this way from being a square shiny
    */
    u32 shinyValue = SHINY_VALUE(otId, pid);
    if (shinyValue >= SHINY_ODDS) // xoring pid with shinyValue will give shiny but may corrupt substruct order
    {
        if (shinyValue & 0xE000) {
            pid = pid ^ ((shinyValue << 16) & 0xE0000000);
        }
        pid = pid ^ (shinyValue & 0x1FFF);
        // shinyValue is now 0.  any xor must keep the shinyValue below SHINY_ODDS--should be fine to just generate a random number 0-SHINY_ODDS and xor it
        pid = pid ^ (gf_rand() % (SHINY_ODDS));
    }
    return pid;
}

/**
 *  @brief try learning a move upon level up
 *          edited to allow for moves to be learned on evolution at level 0
 *
 *  @param mon PartyPokemon whose level is checked for moves
 *  @param last_i last entry in the level up learnset table that was checked
 *  @param sp0 pointer to a u16 that contains the move constant
 *  @return (u16)-1u if the mon's learnset is full, (u16)-2u if the mon already knows the move, and the move index if the mon had the move successfully added
 */
u32 MonTryLearnMoveOnLevelUp(struct PartyPokemon *mon, int *last_i, u16 *sp0)
{
    BOOL isMonEvolving = FALSE;
    register u32 retAddr asm("lr");
    if (retAddr == 0x020764EB) // right at the end of the massive evolution callback
    {
        isMonEvolving = TRUE;
    }
    u32 ret = 0;
    u32 *levelUpLearnset = sys_AllocMemory(HEAPID_DEFAULT, MAX_LEVELUP_MOVES * sizeof(u32));
    u32 species = (u16)GetMonData(mon, MON_DATA_SPECIES, NULL);
    u32 form = GetMonData(mon, MON_DATA_FORM, NULL);
    u32 level = (u8)GetMonData(mon, MON_DATA_LEVEL, NULL);

    LoadLevelUpLearnset_HandleAlternateForm(species, (int)form, levelUpLearnset);

    if (isMonEvolving && LEVEL_UP_LEARNSET_LEVEL(levelUpLearnset[*last_i]) == 0) { // when evolving, try to learn moves at level 0
        level = 0;
    }

    if (levelUpLearnset[*last_i] == LEVEL_UP_LEARNSET_END) {
        sys_FreeMemoryEz(levelUpLearnset);
        return 0;
    }
    while ((levelUpLearnset[*last_i] & LEVEL_UP_LEARNSET_LEVEL_MASK) != (level << LEVEL_UP_LEARNSET_LEVEL_SHIFT)) {
        (*last_i)++;
        if (levelUpLearnset[*last_i] == LEVEL_UP_LEARNSET_END) {
            sys_FreeMemoryEz(levelUpLearnset);
            return 0;
        }
        if (isMonEvolving) // if a mon is evolving, it is possible that the current level move also corresponds with a move that it learns on evolution.  need to skip the entry if it has already been attempted to learn a move
        {
            u32 currMove = LEVEL_UP_LEARNSET_MOVE(levelUpLearnset[*last_i]);
            for (s32 i = 0; i < *last_i; i++) {
                if (LEVEL_UP_LEARNSET_MOVE(levelUpLearnset[i]) == currMove && LEVEL_UP_LEARNSET_LEVEL(levelUpLearnset[i]) == 0) {
                    (*last_i)++;
                    break;
                }
            }
        }
    }
    if ((levelUpLearnset[*last_i] & LEVEL_UP_LEARNSET_LEVEL_MASK) == (level << LEVEL_UP_LEARNSET_LEVEL_SHIFT)) {
        *sp0 = LEVEL_UP_LEARNSET_MOVE(levelUpLearnset[*last_i]);
        (*last_i)++;
#ifdef BLOCK_LEARNING_UNIMPLEMENTED_MOVES
        if (!IsMoveUnimplemented(*sp0))
#endif
        {
            ret = TryAppendMonMove(mon, *sp0);
        }
    }
    sys_FreeMemoryEz(levelUpLearnset);
    return ret;
}

// https://www.smogon.com/forums/threads/scarlet-violet-battle-mechanics-research.3709545/post-9714380
void LONG_CALL correct_zacian_zamazenta_kyurem_moves_for_form(struct PartyPokemon *param, unsigned int expected_form, int UNUSED *a3)
{
    switch (GetMonData(param, MON_DATA_SPECIES, NULL)) {
    case SPECIES_KYUREM:
        switch (expected_form) {
        case 0:
            SwapPartyPokemonMove(param, MOVE_ICE_BURN, MOVE_GLACIATE);
            SwapPartyPokemonMove(param, MOVE_FREEZE_SHOCK, MOVE_GLACIATE);
            SwapPartyPokemonMove(param, MOVE_FUSION_FLARE, MOVE_SCARY_FACE);
            SwapPartyPokemonMove(param, MOVE_FUSION_BOLT, MOVE_SCARY_FACE);
            break;
        case 1:
            SwapPartyPokemonMove(param, MOVE_GLACIATE, MOVE_ICE_BURN);
            SwapPartyPokemonMove(param, MOVE_SCARY_FACE, MOVE_FUSION_FLARE);
            break;
        case 2:
            SwapPartyPokemonMove(param, MOVE_GLACIATE, MOVE_FREEZE_SHOCK);
            SwapPartyPokemonMove(param, MOVE_SCARY_FACE, MOVE_FUSION_BOLT);
            break;

        default:
            break;
        }
        break;
    case SPECIES_ZACIAN:
        switch (expected_form) {
        case 0:
            SwapPartyPokemonMove(param, MOVE_BEHEMOTH_BLADE, MOVE_IRON_HEAD);
            break;
        case 1:
            SwapPartyPokemonMove(param, MOVE_IRON_HEAD, MOVE_BEHEMOTH_BLADE);
            break;
        default:
            break;
        }
        break;
    case SPECIES_ZAMAZENTA:
        switch (expected_form) {
        case 0:
            SwapPartyPokemonMove(param, MOVE_BEHEMOTH_BASH, MOVE_IRON_HEAD);
            break;
        case 1:
            SwapPartyPokemonMove(param, MOVE_IRON_HEAD, MOVE_BEHEMOTH_BASH);
            break;
        default:
            break;
        }
        break;
    default:
        break;
    }
}

void LONG_CALL ChangeToBattleForm(struct PartyPokemon *pp)
{
    int monsNo = GetMonData(pp, MON_DATA_SPECIES, NULL);
    int formNo = GetMonData(pp, MON_DATA_FORM, NULL);

    RevertFormChange(pp, monsNo, formNo);

    switch (monsNo) {
    case SPECIES_XERNEAS:
        formNo = 1;
        ChangePartyPokemonToForm(pp, formNo);
        break;
    case SPECIES_ZACIAN:
        if (GetMonData(pp, MON_DATA_HELD_ITEM, NULL) == ITEM_RUSTED_SWORD) {
            formNo = 1;
            ChangePartyPokemonToForm(pp, formNo);
            correct_zacian_zamazenta_kyurem_moves_for_form(pp, formNo, 0);
        }
        break;
    case SPECIES_ZAMAZENTA:
        if (GetMonData(pp, MON_DATA_HELD_ITEM, NULL) == ITEM_RUSTED_SHIELD) {
            formNo = 1;
            ChangePartyPokemonToForm(pp, formNo);
            correct_zacian_zamazenta_kyurem_moves_for_form(pp, formNo, 0);
        }
        break;

    default:
        break;
    }
}

/**
 * @brief checks if a given mon can learn a specific TM or HM by index. reads from data/generated/MachineMoveLearnsets.c
 * @see   pret/pokeheartgold GetMonTMHMCompat
 */
BOOL GetMonMachineMoveCompat(struct PartyPokemon *pp, u16 machineMoveIndex)
{
    u32 species = GetMonData(pp, MON_DATA_SPECIES, NULL);
    u16 form = GetMonData(pp, MON_DATA_FORM, NULL);

    if (species > MAX_SPECIES_INCLUDING_FORMS || machineMoveIndex > NUM_MACHINE_MOVES) {
        return FALSE;
    }

    u32 buf[MACHINE_LEARNSETS_BITFIELD_COUNT];
    ReadFromNarcMemberByIdPair(buf, ARC_CODE_ADDONS, CODE_ADDON_MACHINE_LEARNSETS, PokeOtherFormMonsNoGet(species, form) * MACHINE_LEARNSETS_BITFIELD_COUNT * sizeof(u32), MACHINE_LEARNSETS_BITFIELD_COUNT * sizeof(u32));

    return (buf[machineMoveIndex / 32] >> (machineMoveIndex % 32)) & 1;
}

/**
 * @brief loads level up data for a mon. reads from data/generated/LevelupLearnsets.c
 */
void LONG_CALL LoadLevelUpLearnset_HandleAlternateForm(int species, int form, u32 *levelUpLearnset)
{
    ReadFromNarcMemberByIdPair(levelUpLearnset, ARC_LEVELUP_LEARNSETS, 0, PokeOtherFormMonsNoGet(species, form) * MAX_LEVELUP_MOVES * sizeof(u32), MAX_LEVELUP_MOVES * sizeof(u32));

#ifdef BLOCK_LEARNING_UNIMPLEMENTED_MOVES
    // shift moves to skip the unimplemented ones
    int writeIndex = 0;
    for (int readIndex = 0; readIndex < MAX_LEVELUP_MOVES; readIndex++) {
        u32 entry = levelUpLearnset[readIndex];
        u16 move = LEVEL_UP_LEARNSET_MOVE(entry);

        if (move == LEVEL_UP_LEARNSET_END) {
            levelUpLearnset[writeIndex] = entry;
            break;
        }

        // keep the move
        if (!IsMoveUnimplemented(move)) {
            levelUpLearnset[writeIndex] = entry;
            writeIndex++;
        }
    }
#endif
}
