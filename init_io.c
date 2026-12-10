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