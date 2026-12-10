#include <stdio.h>              /* FILE, fopen, fgets, perror */
#include <stdlib.h>             /* malloc, realloc, free, exit */
#include <string.h>             /* strcmp, strcpy, strcspn */
#include "game.h"               /* Shared structs, constants, and prototypes */

#define LINE_BUF_LEN 256        /* Generous line buffer for reading text files */

/* Helper: finds an existing type index in types[0..count-1], or returns -1 */
static int findTypeIndex(const Type types[], int count, const char *name) {
    for (int i = 0; i < count; i++) {
        if (strcmp(types[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

/* Helper: ensures a type exists in types[] up to *typeCount (max NUM_TYPES) */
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
/* Loads type matchups from types.txt and initializes the synthetic "None" type */
void initializeTypes(Type types[NUM_TYPES], Type *noneType) {
    FILE *fp = fopen("types.txt", "r");
    if (fp == NULL) {
        perror("Failed to open types.txt");
        exit(EXIT_FAILURE);
    }

    int typeCount = 0;
    int currentAtkIdx = -1;
    char line[LINE_BUF_LEN];

    /* Zero out types array so any unused fields start clean */
    memset(types, 0, sizeof(Type) * NUM_TYPES);

    while (fgets(line, sizeof(line), fp) != NULL) {
        char col1[NAME_LENG];
        char col2[NAME_LENG];
        double mult = 0.0;

        /* Match "DefendingType Multiplier" lines first */
        if (sscanf(line, "%63s %63s %lf", col1, col2, &mult) == 2 && currentAtkIdx != -1) {
            int defIdx = getOrAddTypeIndex(types, &typeCount, col1);
            if (defIdx != -1) {
                strcpy(types[currentAtkIdx].effects[defIdx].atkName, types[currentAtkIdx].name);
                strcpy(types[currentAtkIdx].effects[defIdx].defName, types[defIdx].name);
                types[currentAtkIdx].effects[defIdx].multiplier = mult;
            }
            continue;
        }

        /* Otherwise check for a single-word attacking type header line */
        char extra[NAME_LENG];
        if (sscanf(line, "%63s %63s", col1, extra) == 1) {
            currentAtkIdx = getOrAddTypeIndex(types, &typeCount, col1);
        }
    }

    fclose(fp);

    /* Set up the synthetic "None" type (index 18 in effects arrays) */
    memset(noneType, 0, sizeof(*noneType));
    strcpy(noneType->name, "None");
    for (int j = 0; j < TYPE_EFFECTS_COUNT; j++) {
        noneType->effects[j].multiplier = 1.0;
    }

    /* Populate slot 18 ("None") on every loaded type with neutral 1.0 multiplier */
    for (int i = 0; i < typeCount; i++) {
        strcpy(types[i].effects[TYPE_EFFECTS_COUNT - 1].atkName, types[i].name);
        strcpy(types[i].effects[TYPE_EFFECTS_COUNT - 1].defName, "None");
        types[i].effects[TYPE_EFFECTS_COUNT - 1].multiplier = 1.0;
    }
}
/* Helper: counts non-blank lines in a file so we know how many structs to malloc */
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

/* Helper: resolves a type name to a Type struct (uses *noneType if "-" or "None") */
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

/* Dynamically allocates moves array and loads move definitions from moves.txt */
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