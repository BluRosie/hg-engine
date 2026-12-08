#include "types.h"

#include "daycare.h"

#include "constants/file.h"
#include "constants/generated/learnsets.h"

#include "pokemon.h"

u8 LONG_CALL LoadEggMoves(struct PartyPokemon *pokemon, u16 *dest)
{
    u16 species = PokeOtherFormMonsNoGet(GetMonData(pokemon, MON_DATA_SPECIES, NULL), GetMonData(pokemon, MON_DATA_FORM, NULL));
    ReadFromNarcMemberByIdPair(dest, ARC_EGG_MOVES, 0, species * MAX_EGG_MOVES * sizeof(u16), MAX_EGG_MOVES * sizeof(u16));

    u8 count = 0;
    while (count < MAX_EGG_MOVES && dest[count] != 0xFFFF) {
        count++;
    }

    return count;
}
