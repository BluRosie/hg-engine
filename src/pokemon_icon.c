#include "types.h"

#include "pokemon_icon.h"

#include "constants/file.h"
#include "constants/species.h"

#include "pokemon.h"

static inline u32 IconTilesIndex(u32 icon)
{
    return icon + 7;
}

/**
 *  @brief hooked to account for expanded form table
 */
u32 LONG_CALL PokeIconSpriteIndex(u32 species, u32 isEgg, u32 form)
{
    if (isEgg == TRUE) {
        if (species == SPECIES_MANAPHY) {
            return IconTilesIndex(ICON_MANAPHY_EGG);
        }

        return IconTilesIndex(ICON_EGG);
    }

    if (form != 0) {
        u16 newSpecies;
        ReadFromNarcMemberByIdPair(&newSpecies, ARC_CODE_ADDONS, CODE_ADDON_FORM_DATA, sizeof(u16) * (32 * species + form - 1), sizeof(u16));
        newSpecies &= ~(NEEDS_REVERSION);
        if (newSpecies != 0) {
            species = newSpecies;
        }
    }

    return IconTilesIndex(species);
}

u32 LONG_CALL PokeIconPaletteTableIndex(u32 species, u32 form, u32 isEgg)
{
    if (isEgg) {
        if (species == SPECIES_MANAPHY) {
            species = ICON_MANAPHY_EGG;
        } else {
            species = ICON_EGG;
        }
    } else if (form != 0) {
        u16 newSpecies;
        ReadFromNarcMemberByIdPair(&newSpecies, ARC_CODE_ADDONS, CODE_ADDON_FORM_DATA, sizeof(u16) * (32 * species + form - 1), sizeof(u16));
        newSpecies &= ~(NEEDS_REVERSION);
        if (newSpecies != 0) {
            species = newSpecies;
        }
    }

    return species;
}

/**
 *  @brief hooked to account for expanded icon palette table
 */
u8 LONG_CALL PokeIconPaletteIndex(u32 species, u32 form, u32 isEgg)
{
    u8 palette;
    ReadFromNarcMemberByIdPair(&palette, ARC_CODE_ADDONS, CODE_ADDON_ICON_PALETTES, PokeIconPaletteTableIndex(species, form, isEgg), sizeof(u8));
    return palette;
}

/**
 *  @brief hooked to account for expanded form table
 */
u16 LONG_CALL BoxPokemon_IconFormOffset(const struct BoxPokemon *boxMon)
{
    u32 speciesOrEgg = GetBoxMonData((struct BoxPokemon *)boxMon, MON_DATA_SPECIES_OR_EGG, NULL);

    u16 newSpecies;
    ReadFromNarcMemberByIdPair(&newSpecies, ARC_CODE_ADDONS, CODE_ADDON_FORM_DATA, sizeof(u16) * (32 * speciesOrEgg), sizeof(u16));
    newSpecies &= ~(NEEDS_REVERSION);
    if (newSpecies != 0) {
        return GetBoxMonData((struct BoxPokemon *)boxMon, MON_DATA_FORM, NULL);
    }

    return 0;
}
