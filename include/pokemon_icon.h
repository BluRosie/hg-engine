#ifndef HG_ENGINE_POKEMON_ICON_H
#define HG_ENGINE_POKEMON_ICON_H

#include "types.h"

#include "struct_decls.h"

#define ICON_EGG         494
#define ICON_MANAPHY_EGG 495

/**
 *  @brief grab index in ARC_POKEICON from original species, egg status, and form number
 *
 *  @param species base species index
 *  @param isEgg TRUE if pokémon is an egg; FALSE otherwise
 *  @param form form number
 *  @return icon index in ARC_POKEICON
 */
u32 LONG_CALL PokeIconSpriteIndex(u32 species, u32 isEgg, u32 form);

/**
 *  @brief grab mon icon palette number, 0-2
 *
 *  @param species species index
 *  @param form form number
 *  @param isEgg TRUE if pokémon is in an egg
 *  @return palette number 0-2
 */
u8 LONG_CALL PokeIconPaletteIndex(u32 species, u32 form, u32 isEgg);

/**
 *  @brief grab form if necessary for icons from BoxPokemon structure
 *
 *  @param boxMon BoxPokemon structure to grab form for icon
 *  @return form if applicable; 0 otherwise
 */
u16 LONG_CALL BoxPokemon_IconFormOffset(const struct BoxPokemon *boxMon);

/**
 *  @brief finds the icon palette table index for the species and form combo
 *
 *  @param species species index
 *  @param form form number
 *  @param isEgg TRUE if is egg
 *  @return index for palette number for the icon to load
 */
u32 LONG_CALL PokeIconPaletteTableIndex(u32 species, u32 form, u32 isEgg);

u32 LONG_CALL PokeIconPalettesFileIndex(void);
u32 LONG_CALL PokeIcon32KCellsFileIndex(void);
u32 LONG_CALL PokeIcon32KAnimationFileIndex(void);

#endif // HG_ENGINE_POKEMON_ICON_H
