#ifndef HG_ENGINE_DAYCARE_H
#define HG_ENGINE_DAYCARE_H

#include "types.h"

#include "struct_decls.h"

/**
 *  @brief load egg moves from ARC_EGG_MOVES to dest and return the number of egg moves.
 *
 *  @param pokemon PartyPokemon to grab egg moves for
 *  @param dest destination for the array of egg moves
 *  @return number of egg moves in dest
 */
u8 LONG_CALL LoadEggMoves(struct PartyPokemon *pokemon, u16 *dest);

#endif // HG_ENGINE_DAYCARE_H
