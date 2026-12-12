#include <stdio.h>              /* FILE, fopen, fgets, perror */
#include <stdlib.h>             /* malloc, realloc, free, exit */
#include <string.h>             /* strcmp, strcpy, strcspn */
#include "game.h"               /* Shared structs, constants, and prototypes */

#define LINE_BUF_LEN 256        /* line buffer for reading text files */

/* this finds an existing type index in types[0..count-1], or returns -1 */
static int findTypeIndex(const Type types[], int count, const char *name) {
    for (int i = 0; i < count; i++) {
        if (strcmp(types[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

/* this here ensures a type exists in types[] up to *typeCount (max NUM_TYPES) */
static int getOrAddTypeIndex(Type types[NUM_TYPES], int *typeCount, const char *name) {
    int idx = findTypeIndex(types, *typeCount, name);
    if (idx != -1) {
        return idx;
    }
    if (*typeCount >= NUM_TYPES) {
        return -1;
    }
    idx = *typeCount;
    strcpy(types[idx].name, name);
    /* Default all 19 effect slots to neutral 1.0 before filling specific entries */
    for (int j = 0; j < TYPE_EFFECTS_COUNT; j++) {
        types[idx].effects[j].multiplier = 1.0;
    }
    (*typeCount)++;
    return idx;
}
/*as for this it Loads type matchups from types.txt and initializes the synthetic "None" type */
void initializeTypes(Type types[NUM_TYPES], Type *noneType) {
    FILE *fp = fopen("types.txt", "r");
    if (fp == NULL) {
        perror("Failed to open types.txt");
        exit(EXIT_FAILURE);
    }

    int typeCount = 0;
    int currentAtkIdx = -1;
    char line[LINE_BUF_LEN];

    /* Zero out types array so any unused fields can start clean */
    memset(types, 0, sizeof(Type) * NUM_TYPES);

    while (fgets(line, sizeof(line), fp) != NULL) {
        char col1[NAME_LENG];
        char col2[NAME_LENG];
        double mult = 0.0;

        /*thos is a Match "DefendingType Multiplier" lines first */
        if (sscanf(line, "%63s %63s %lf", col1, col2, &mult) == 2 && currentAtkIdx != -1) {
            int defIdx = getOrAddTypeIndex(types, &typeCount, col1);
            if (defIdx != -1) {
                strcpy(types[currentAtkIdx].effects[defIdx].atkName, types[currentAtkIdx].name);
                strcpy(types[currentAtkIdx].effects[defIdx].defName, types[defIdx].name);
                types[currentAtkIdx].effects[defIdx].multiplier = mult;
            }
            continue;
        }

        /* otherwise check for a single-word attacking type header line */
        char extra[NAME_LENG];
        if (sscanf(line, "%63s %63s", col1, extra) == 1) {
            currentAtkIdx = getOrAddTypeIndex(types, &typeCount, col1);
        }
    }

    fclose(fp);

    /*this sets up the synthetic "None" type (index 18 in effects arrays) */
    memset(noneType, 0, sizeof(*noneType));
    strcpy(noneType->name, "None");
    for (int j = 0; j < TYPE_EFFECTS_COUNT; j++) {
        noneType->effects[j].multiplier = 1.0;
    }

    /*in here we populate slot 18 ("None") on every loaded type with neutral 1.0 multiplier */
    for (int i = 0; i < typeCount; i++) {
        strcpy(types[i].effects[TYPE_EFFECTS_COUNT - 1].atkName, types[i].name);
        strcpy(types[i].effects[TYPE_EFFECTS_COUNT - 1].defName, "None");
        types[i].effects[TYPE_EFFECTS_COUNT - 1].multiplier = 1.0;
    }
}
/* explaining: counts non-blank lines in a file so we know how many structs to malloc */
static int countNonEmptyLines(const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        perror("Failed to open file for line count");
        exit(EXIT_FAILURE);
    }

    int count = 0;
    char line[LINE_BUF_LEN];
    while (fgets(line, sizeof(line), fp) != NULL) {
        /* Count a line if it contains at least one non-whitespace character */
        int hasText = 0;
        for (int i = 0; line[i] != '\0'; i++) {
            if (line[i] != ' ' && line[i] != '\t' && line[i] != '\r' && line[i] != '\n') {
                hasText = 1;
                break;
            }
        }
        if (hasText) {
            count++;
        }
    }

    fclose(fp);
    return count;
}

/*it resolves a type name to a Type struct (uses *noneType if "-" or "None") */
static Type resolveType(const char *typeName, const Type types[NUM_TYPES], const Type *noneType) {
    if (strcmp(typeName, "-") == 0 || strcmp(typeName, "None") == 0) {
        return *noneType;
    }
    int idx = findTypeIndex(types, NUM_TYPES, typeName);
    if (idx != -1) {
        return types[idx];
    }
    return *noneType;
}

/*this is a Dynamically allocates moves array and loads move definitions from moves.txt */
void initializeMoves(Move **moves, int *moveCount,
                     const Type types[NUM_TYPES], const Type *noneType) {
    *moves = NULL;
    *moveCount = 0;

    int capacity = countNonEmptyLines("moves.txt");
    if (capacity <= 0) {
        return;
    }

    *moves = (Move *)malloc(sizeof(Move) * (size_t)capacity);
    if (*moves == NULL) {
        perror("Failed to allocate memory for moves");
        exit(EXIT_FAILURE);
    }

    FILE *fp = fopen("moves.txt", "r");
    if (fp == NULL) {
        perror("Failed to open moves.txt");
        free(*moves);
        *moves = NULL;
        exit(EXIT_FAILURE);
    }

    int loaded = 0;
    char line[LINE_BUF_LEN];

    while (loaded < capacity && fgets(line, sizeof(line), fp) != NULL) {
        /* Strip trailing newline/CR so fields parse cleanly */
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }

        char moveName[NAME_LENG];
        char typeName[NAME_LENG];
        char categoryStr[NAME_LENG];
        double power = 0.0;

        /* Expects: MoveName TypeName Category Power (e.g., Thunderbolt Electric Special 90.0) */
        if (sscanf(line, "%63s %63s %63s %lf", moveName, typeName, categoryStr, &power) == 4) {
            Move *m = &(*moves)[loaded];
            strcpy(m->name, moveName);
            m->type = resolveType(typeName, types, noneType);
            m->power = power;

            if (strcmp(categoryStr, "Physical") == 0 || strcmp(categoryStr, "physical") == 0) {
                m->category = MOVE_PHYSICAL;
                m->range = 2;
            } else {
                m->category = MOVE_SPECIAL;
                m->range = 4;
            }
            loaded++;
        }
    }

    fclose(fp);
    *moveCount = loaded;
}
/* fills out[0..k-1] with k distinct random integers in [0, max - 1] */
static void pickUniqueIndices(int *out, int k, int max) {
    if (max <= 0 || k <= 0) {
        return;
    }
    if (k > max) {
        k = max;
    }

    int count = 0;
    while (count < k) {
        int candidate = rand() % max;
        int duplicate = 0;

        for (int i = 0; i < count; i++) {
            if (out[i] == candidate) {
                duplicate = 1;
                break;
            }
        }

        if (!duplicate) {
            out[count] = candidate;
            count++;
        }
    }
}

/*this will Dynamically allocate pokemons array, loads stats/types, and assigns 4 random moves each */
void initializePokemons(Pokemon **pokemons, int *pokemonCount,
                        const Move *moves, int moveCount,
                        const Type types[NUM_TYPES], const Type *noneType) {
    *pokemons = NULL;
    *pokemonCount = 0;

    int capacity = countNonEmptyLines("pokemon.txt");
    if (capacity <= 0) {
        return;
    }

    *pokemons = (Pokemon *)malloc(sizeof(Pokemon) * (size_t)capacity);
    if (*pokemons == NULL) {
        perror("Failed to allocate memory for pokemons");
        exit(EXIT_FAILURE);
    }

    FILE *fp = fopen("pokemon.txt", "r");
    if (fp == NULL) {
        perror("Failed to open pokemon.txt");
        free(*pokemons);
        *pokemons = NULL;
        exit(EXIT_FAILURE);
    }

    int loaded = 0;
    char line[LINE_BUF_LEN];

    while (loaded < capacity && fgets(line, sizeof(line), fp) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') {
            continue;
        }

        char pokeName[NAME_LENG];
        char type1Name[NAME_LENG];
        char type2Name[NAME_LENG];
        int hp = 0;
        int atk = 0;
        int def = 0;
        int spAtk = 0;
        int spDef = 0;
        int spd = 0;

        /* Expects Name Type1 Type2 HP Attack Defense SpAtk SpDef Speed */
        int parsed = sscanf(line, "%63s %63s %63s %d %d %d %d %d %d",
                            pokeName, type1Name, type2Name,
                            &hp, &atk, &def, &spAtk, &spDef, &spd);

        if (parsed == 9) {
            Pokemon *p = &(*pokemons)[loaded];
            memset(p, 0, sizeof(*p));

            strcpy(p->name, pokeName);
            p->types[0] = resolveType(type1Name, types, noneType);
            p->types[1] = resolveType(type2Name, types, noneType);

            p->maxHp = hp;
            p->currentHp = hp;
            p->attack = atk;
            p->defense = def;
            p->spAtk = spAtk;
            p->spDef = spDef;
            p->speed = spd;

            /* Assign up to 4 distinct moves from the loaded moves array */
            int moveIndices[POKEMON_MOVES_COUNT] = {0};
            pickUniqueIndices(moveIndices, POKEMON_MOVES_COUNT, moveCount);
            for (int m = 0; m < POKEMON_MOVES_COUNT && m < moveCount; m++) {
                p->moves[m] = moves[moveIndices[m]];
            }

            loaded++;
        }
    }

    fclose(fp);
    *pokemonCount = loaded;
}
static void promptPlayerName(const char *prompt, char outName[NAME_LENG]) {
    printf("%s", prompt);
    if (fgets(outName, NAME_LENG, stdin) == NULL) {
        strcpy(outName, "Trainer");
        return;
    }
    outName[strcspn(outName, "\r\n")] = '\0';
    if (outName[0] == '\0') {
        strcpy(outName, "Trainer");
    }
}

/*this assigns teame siye of 6  unique Pokémon from pool to one player */
static void dealTeam(Player *p1, Player *p2, const Pokemon *pool, int poolCount) {
    int indices[TEAM_SIZE * 2] = {0};
    pickUniqueIndices(indices, TEAM_SIZE * 2, poolCount);

    for (int i = 0; i < TEAM_SIZE && i < poolCount; i++) {
        p1->Pokemons[i] = pool[indices[i]];
        p1->Pokemons[i].currentHp = p1->Pokemons[i].maxHp;
    }
    for (int i = 0; i < TEAM_SIZE && (i + TEAM_SIZE) < poolCount; i++) {
        p2->Pokemons[i] = pool[indices[i + TEAM_SIZE]];
        p2->Pokemons[i].currentHp = p2->Pokemons[i].maxHp;
    }
}

/*this here is the impportant function it  loads types moves Pokémon and initializes both players */
void initialize(Type types[NUM_TYPES], Move **moves, int *moveCount,
                Pokemon **pokemons, int *pokemonCount,
                Player *player1, Player *player2) {
    Type noneType;

    initializeTypes(types, &noneType);
    initializeMoves(moves, moveCount, types, &noneType);
    initializePokemons(pokemons, pokemonCount, *moves, *moveCount, types, &noneType);

    promptPlayerName("Enter Player 1 name: ", player1->name);
    promptPlayerName("Enter Player 2 name: ", player2->name);

    
    dealTeam(player1 , player2, *pokemons, *pokemonCount);
    player1->currentIndex = 1;
    player2->currentIndex = 1;
    /*player 1 sttart at 0,0 player 2 strats at 9,9*/
    player1->position.x = 0;
    player1->position.y = 4;

    player2->position.x = BOARD_SIZE - 1;
    player2->position.y = 4;
}
/*this Frees all dynamically allocated arrays safely */
void freeMemory(Move *moves, Pokemon *pokemons, RoundLog *logs) {
    free(moves);
    free(pokemons);
    free(logs);
}