#include <math.h>               
#include <stdio.h>              
#include <stdlib.h>             
#include <string.h>             
#include "game.h"/* for structs, constants, and prototypes */
#define LINE_BUF_LEN 256
/*calculate euclidean the distance between 2 board positions*/
int calculateDistance(Position a, Position b) {
    double dx = (double)(a.x - b.x);
    double dy = (double)(a.y - b.y);
    return (int)sqrt(dx * dx + dy * dy);
}
/* Prints the BOARD_SIZE x BOARD_SIZE grid with Player 1 and Player 2 positions */
void printBoard(const Player *player1, const Player *player2) {
    printf("\n=== Battle Board ===\n");
    for (int y = 0; y < BOARD_SIZE; y++) {
        for (int x = 0; x < BOARD_SIZE; x++) {
            int p1Here = (player1->position.x == x && player1->position.y == y);
            int p2Here = (player2->position.x == x && player2->position.y == y);

            char cell = '.';
            if (p1Here && p2Here) {
                cell = 'X';
            } else if (p1Here) {
                cell = '1';
            } else if (p2Here) {
                cell = '2';
            }

            printf("%c ", cell);
        }
        printf("\n");
    }
    printf("Legend: 1 = %s | 2 = %s | X = Both | . = Empty\n\n",
           player1->name, player2->name);
}
/*this here returns the combined effectiveness of moveType against a defenders 2 types*/
static double getTypeMultiplier(Type moveType, const Pokemon *defender) {
    double mult = 1.0;
    for (int i = 0; i < 2; i++) {
        const char *defName = defender->types[i].name;
        if (defName[0] == '\0' || strcmp(defName, "None") == 0) {
            continue;}
        for (int j = 0; j < TYPE_EFFECTS_COUNT; j++) {
            if (strcmp(moveType.effects[j].defName, defName) == 0) {
                mult *= moveType.effects[j].multiplier;
                break;
            }
        }
    }

    return mult;
}

/* Helper: executes one player's attack if within move range and appends to log */
static void executeAttack(Player *attacker, Player *defender, int moveIdx,
                          char *logBuf, size_t logSize) {
    Pokemon *atkPoke = &attacker->Pokemons[attacker->currentIndex];
    Pokemon *defPoke = &defender->Pokemons[defender->currentIndex];

    if (atkPoke->currentHp <= 0 || defPoke->currentHp <= 0) {
        return;
    }

    if (moveIdx < 0 || moveIdx >= POKEMON_MOVES_COUNT) {
        moveIdx = 0;
    }
    Move move = atkPoke->moves[moveIdx];

    int dist = calculateDistance(attacker->position, defender->position);
    char line[LINE_BUF_LEN];

    if (dist > move.range) {
        snprintf(line, sizeof(line), "%s tried %s, but %s is out of range (dist %d > %d).\n",
                 atkPoke->name, move.name, defPoke->name, dist, move.range);
        strncat(logBuf, line, logSize - strlen(logBuf) - 1);
        return;
    }

    int atkStat = (move.category == MOVE_PHYSICAL) ? atkPoke->attack : atkPoke->spAtk;
    int defStat = (move.category == MOVE_PHYSICAL) ? defPoke->defense : defPoke->spDef;
    if (defStat <= 0) {
        defStat = 1;
    }

    double effectiveness = getTypeMultiplier(move.type, defPoke);
    double rawDamage = ((2.0 * move.power * ((double)atkStat / (double)defStat)) / 5.0) + 2.0;
    int finalDamage = (int)(rawDamage * effectiveness);
    if (finalDamage < 1 && move.power > 0.0) {
        finalDamage = 1;
    }

    defPoke->currentHp -= finalDamage;
    if (defPoke->currentHp < 0) {
        defPoke->currentHp = 0;
    }

    snprintf(line, sizeof(line), "%s used %s on %s (%.2gx, -%d HP -> %d/%d).\n",
             atkPoke->name, move.name, defPoke->name, effectiveness,
             finalDamage, defPoke->currentHp, defPoke->maxHp);
    strncat(logBuf, line, logSize - strlen(logBuf) - 1);
}

/* Resolves movement, switching, and move attacks for both players in a round */
void applyDamage(Player *player1, Player *player2,
                 int p1Choice, int p1MoveIdx, Position p1OldPos,
                 int p2Choice, int p2MoveIdx, Position p2OldPos,
                 char *logBuf, size_t logSize) {
    (void)p1OldPos;
    (void)p2OldPos;

    if (logBuf != NULL && logSize > 0) {
        logBuf[0] = '\0';
    }

    /* Choice convention: 1 = Move/Attack, 2 = Move position, 3 = Switch Pokemon */
    int p1Speed = player1->Pokemons[player1->currentIndex].speed;
    int p2Speed = player2->Pokemons[player2->currentIndex].speed;

    Player *first = (p1Speed >= p2Speed) ? player1 : player2;
    Player *second = (p1Speed >= p2Speed) ? player2 : player1;
    int firstChoice = (p1Speed >= p2Speed) ? p1Choice : p2Choice;
    int secondChoice = (p1Speed >= p2Speed) ? p2Choice : p1Choice;
    int firstMove = (p1Speed >= p2Speed) ? p1MoveIdx : p2MoveIdx;
    int secondMove = (p1Speed >= p2Speed) ? p2MoveIdx : p1MoveIdx;

    if (firstChoice == 1 && logBuf != NULL && logSize > 1) {
        executeAttack(first, second, firstMove, logBuf, logSize);
    }
    if (secondChoice == 1 && logBuf != NULL && logSize > 1) {
        executeAttack(second, first, secondMove, logBuf, logSize);
    }
}