#ifndef CONSTANTS_POKEMON_H
#define CONSTANTS_POKEMON_H

#define TYPE_NONE     255
#define TYPE_NORMAL   0
#define TYPE_FIGHTING 1
#define TYPE_FLYING   2
#define TYPE_POISON   3
#define TYPE_GROUND   4
#define TYPE_ROCK     5
#define TYPE_BUG      6
#define TYPE_GHOST    7
#define TYPE_STEEL    8
#define TYPE_MYSTERY  9
#define TYPE_FAIRY    9
#define TYPE_FIRE     10
#define TYPE_WATER    11
#define TYPE_GRASS    12
#define TYPE_ELECTRIC 13
#define TYPE_PSYCHIC  14
#define TYPE_ICE      15
#define TYPE_DRAGON   16
#define TYPE_DARK     17
#define TYPE_TYPELESS 18
#define TYPE_STELLAR  19

#define NUMBER_OF_MON_TYPES 20

#define BODY_COLOR_RED    0
#define BODY_COLOR_BLUE   1
#define BODY_COLOR_YELLOW 2
#define BODY_COLOR_GREEN  3
#define BODY_COLOR_BLACK  4
#define BODY_COLOR_BROWN  5
#define BODY_COLOR_PURPLE 6
#define BODY_COLOR_GRAY   7
#define BODY_COLOR_WHITE  8
#define BODY_COLOR_PINK   9
#define BODY_COLOR_EGG    10

#define DEX_SEARCH_BODYTYPE_QUADRUPED        0
#define DEX_SEARCH_BODYTYPE_BIPEDAL_TAILLESS 1
#define DEX_SEARCH_BODYTYPE_BIPEDAL_TAIL     2
#define DEX_SEARCH_BODYTYPE_SERPENTINE       3
#define DEX_SEARCH_BODYTYPE_MULTIWING        4
#define DEX_SEARCH_BODYTYPE_BIWING           5
#define DEX_SEARCH_BODYTYPE_INSECTOID        6
#define DEX_SEARCH_BODYTYPE_HEAD_TORSO       7
#define DEX_SEARCH_BODYTYPE_HEAD_ARMS        8
#define DEX_SEARCH_BODYTYPE_HEAD_LEGS        9
#define DEX_SEARCH_BODYTYPE_TENTACLES        10
#define DEX_SEARCH_BODYTYPE_FINS             11
#define DEX_SEARCH_BODYTYPE_HEAD_ONLY        12
#define DEX_SEARCH_BODYTYPE_MULTIBODY        13

#define GROWTH_MEDIUM_FAST 0
#define GROWTH_ERRATIC     1
#define GROWTH_FLUCTUATING 2
#define GROWTH_MEDIUM_SLOW 3
#define GROWTH_FAST        4
#define GROWTH_SLOW        5

#define EGG_GROUP_NONE         0
#define EGG_GROUP_MONSTER      1
#define EGG_GROUP_WATER_1      2
#define EGG_GROUP_BUG          3
#define EGG_GROUP_FLYING       4
#define EGG_GROUP_FIELD        5
#define EGG_GROUP_FAIRY        6
#define EGG_GROUP_GRASS        7
#define EGG_GROUP_HUMAN_LIKE   8
#define EGG_GROUP_WATER_3      9
#define EGG_GROUP_MINERAL      10
#define EGG_GROUP_AMORPHOUS    11
#define EGG_GROUP_WATER_2      12
#define EGG_GROUP_DITTO        13
#define EGG_GROUP_DRAGON       14
#define EGG_GROUP_UNDISCOVERED 15

// natures
#define NATURE_HARDY   (0)
#define NATURE_LONELY  (1)
#define NATURE_BRAVE   (2)
#define NATURE_ADAMANT (3)
#define NATURE_NAUGHTY (4)
#define NATURE_BOLD    (5)
#define NATURE_DOCILE  (6)
#define NATURE_RELAXED (7)
#define NATURE_IMPISH  (8)
#define NATURE_LAX     (9)
#define NATURE_TIMID   (10)
#define NATURE_HASTY   (11)
#define NATURE_SERIOUS (12)
#define NATURE_JOLLY   (13)
#define NATURE_NAIVE   (14)
#define NATURE_MODEST  (15)
#define NATURE_MILD    (16)
#define NATURE_QUIET   (17)
#define NATURE_BASHFUL (18)
#define NATURE_RASH    (19)
#define NATURE_CALM    (20)
#define NATURE_GENTLE  (21)
#define NATURE_SASSY   (22)
#define NATURE_CAREFUL (23)
#define NATURE_QUIRKY  (24)

// start of the overworld tags for mon followers - really high value i should never reach
#define MON_OVERWORLD_TAG_START (2500)
#define OW_FEMALE_MASK          0x8000

#define POKEMON_NAME_LENGTH 11
// total length minus control character - (POKEMON_NAME_LENGTH * 2) - 1 but done this way for bytereplacement
#define POKEMON_NAME_LENGTH_EXTENDED             21
#define POKEMON_NAME_LENGTH_EXTENDED_TERMINATION 22

#endif
