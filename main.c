#include <stdio.h>              /* Provides printf / fprintf for basic placeholders */
#include <stdlib.h>             /* Provides srand, rand, and EXIT_SUCCESS */
#include <time.h>               /* Provides time() to seed rand() once at startup */
#include "game.h"

void initialize(Type types[NUM_TYPES], Move **moves, int *moveCount, Pokemon **pokemons, int *pokemonCount,
                Player *player1, Player *player2) {
    (void)types;
    *moves = NULL;
    *moveCount = 0;
    *pokemons = NULL;
    *pokemonCount = 0;
    (void)player1;
    (void)player2;
}
void game(Player *player1, Player *player2){
    (void)player1;
    (void)player2;
}
void freeMemory(Move *moves, Pokemon *pokemons, RoundLog *logs) {
    free(moves);                /* Safe even if NULL; avoids leaks once allocated */
    free(pokemons);
    free(logs);
}

int main(void) {
    Type types[NUM_TYPES];                  /* Array of 18 Pokémon types */
    Move *moves = NULL;                     /* Dynamically allocated array of moves */
    int moveCount = 0;                      /* Number of loaded moves */
    Pokemon *pokemons = NULL;               /* Dynamically allocated array of Pokémon */
    int pokemonCount = 0;                   /* Number of loaded Pokémon */
    Player player1;                         /* First player */
    Player player2;                         /* Second player */

    srand((unsigned int)time(NULL));        /* Seed random generator once at program start */

    initialize(types, &moves, &moveCount,   /* Populate types, moves, Pokémon, and players */
               &pokemons, &pokemonCount,
               &player1, &player2);
    game(&player1, &player2);               /* Run battle loop until a side has no HP > 0 */
    freeMemory(moves, pokemons, NULL);      /* Release dynamically allocated memory */

    return EXIT_SUCCESS;                    /* Exit cleanly */
}