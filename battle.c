#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"

#define LINE_BUF_LEN 256

/* appends a formatted message safely to logBuf */
static void appendLog(char *logBuf, size_t logSize, const char *msg) {
    if (logBuf != NULL && logSize > 1) {
        strncat(logBuf, msg, logSize - strlen(logBuf) - 1);
    }
}

/* Returns Manhattan distance |x1 - x2| + |y1 - y2| between two positions */
int calculateDistance(Position a, Position b) {
    return abs(a.x - b.x) + abs(a.y - b.y);
}

/* Prints 10x10 board with row/column indices, active Pokemon info, and distance */
void printBoard(const Player *player1, const Player *player2) {
    printf("\n   0 1 2 3 4 5 6 7 8 9\n");
    for (int y = 0; y < BOARD_SIZE; y++) {
        printf("%d  ", y);
        for (int x = 0; x < BOARD_SIZE; x++) {
            char cell = '.';
            if (player1->position.x == x && player1->position.y == y) cell = '1';
            else if (player2->position.x == x && player2->position.y == y) cell = '2';
            printf("%c ", cell);
        }
        printf("\n");
    }
    const Pokemon *p1 = &player1->Pokemons[player1->currentIndex];
    const Pokemon *p2 = &player2->Pokemons[player2->currentIndex];
    printf("1: %s %d/%d HP (%d,%d)\n", p1->name, p1->currentHp, p1->maxHp,
           player1->position.x, player1->position.y);
    printf("2: %s %d/%d HP (%d,%d)\n", p2->name, p2->currentHp, p2->maxHp,
           player2->position.x, player2->position.y);
    printf("Distance: %d\n\n", calculateDistance(player1->position, player2->position));
}

/* this one looks up single defending type multiplier for moveType */
static double getSingleTypeMult(Type moveType, const char *defName) {
    if (defName[0] == '\0' || strcmp(defName, "None") == 0) return 1.0;
    for (int j = 0; j < TYPE_EFFECTS_COUNT; j++) {
        if (strcmp(moveType.effects[j].defName, defName) == 0) {
            return moveType.effects[j].multiplier;
        }
    }
    return 1.0;
}

/* as for this it switches active Pokemon automatically if current one fainted */
static void ensureActiveAlive(Player *player) {
    int idx = player->currentIndex;
    if (idx < 0 || idx >= TEAM_SIZE || player->Pokemons[idx].currentHp <= 0) {
        for (int i = 0; i < TEAM_SIZE; i++) {
            if (player->Pokemons[i].currentHp > 0) {
                player->currentIndex = i;
                printf("%s sends out %s!\n", player->name, player->Pokemons[i].name);
                return;
            }
        }
    }
}

/* returns 1 if at least one Pokemon on the team has currentHp > 0 */
static int hasAlivePokemon(const Player *player) {
    for (int i = 0; i < TEAM_SIZE; i++) {
        if (player->Pokemons[i].currentHp > 0) return 1;
    }
    return 0;
}

/* you can know from the name this executes one player's attack if within range and appends summary */
static void executeAttack(Player *attacker, Player *defender, int moveIdx,
                          char *logBuf, size_t logSize) {
    Pokemon *atkPoke = &attacker->Pokemons[attacker->currentIndex];
    Pokemon *defPoke = &defender->Pokemons[defender->currentIndex];
    if (atkPoke->currentHp <= 0 || defPoke->currentHp <= 0) return;

    if (moveIdx < 0 || moveIdx >= POKEMON_MOVES_COUNT) moveIdx = 0;
    Move move = atkPoke->moves[moveIdx];
    int dist = calculateDistance(attacker->position, defender->position);
    char line[LINE_BUF_LEN];

    if (dist > move.range) {
        snprintf(line, sizeof(line), "%s is out of range! (distance %d, range %d)\n",
                 move.name, dist, move.range);
        printf("%s", line);
        appendLog(logBuf, logSize, line);
        return;
    }

    int atkStat = (move.category == MOVE_PHYSICAL) ? atkPoke->attack : atkPoke->spAtk;
    int defStat = (move.category == MOVE_PHYSICAL) ? defPoke->defense : defPoke->spDef;
    if (defStat <= 0) defStat = 1;

    double eff1 = getSingleTypeMult(move.type, defPoke->types[0].name);
    double eff2 = getSingleTypeMult(move.type, defPoke->types[1].name);
    double stab = (strcmp(move.type.name, atkPoke->types[0].name) == 0 ||
                   strcmp(move.type.name, atkPoke->types[1].name) == 0) ? 1.5 : 1.0;

    int damage = (int)(move.power * ((double)atkStat / (double)defStat) * eff1 * eff2 * stab);
    if (damage < 1 && move.power > 0.0) damage = 1;

    defPoke->currentHp -= damage;
    if (defPoke->currentHp < 0) defPoke->currentHp = 0;

    snprintf(line, sizeof(line), "%s used %s (%d damage)\n", atkPoke->name, move.name, damage);
    printf("%s", line);
    appendLog(logBuf, logSize, line);

    if (defPoke->currentHp <= 0) {
        ensureActiveAlive(defender);
    }
}

/* Resolves attacks in speed order; switching/moving players do not attack */
void applyDamage(Player *player1, Player *player2,
                 int p1Choice, int p1MoveIdx, Position p1OldPos,
                 int p2Choice, int p2MoveIdx, Position p2OldPos,
                 char *summaryOut, size_t summarySize) {
    (void)p1OldPos;
    (void)p2OldPos;

    int p1Speed = player1->Pokemons[player1->currentIndex].speed;
    int p2Speed = player2->Pokemons[player2->currentIndex].speed;
    int p1First = (p1Speed >= p2Speed);

    Player *first = p1First ? player1 : player2;
    Player *second = p1First ? player2 : player1;
    int firstChoice = p1First ? p1Choice : p2Choice;
    int secondChoice = p1First ? p2Choice : p1Choice;
    int firstMove = p1First ? p1MoveIdx : p2MoveIdx;
    int secondMove = p1First ? p2MoveIdx : p1MoveIdx;

    if (firstChoice == 1) executeAttack(first, second, firstMove, summaryOut, summarySize);
    if (secondChoice == 1) executeAttack(second, first, secondMove, summaryOut, summarySize);
}

/* explaniaton: this reads action (1=Attack, 2=Change Pokemon, 3=Move) and follow-up choice */
static void gatherChoice(const Player *player, const Player *opponent,
                         int *choiceOut, int *moveIdxOut, int *switchIdxOut, Position *targetOut) {
    Pokemon active = player->Pokemons[player->currentIndex];
    printf("\n%s (%s, HP %d/%d) - 1: Attack | 2: Change Pokemon | 3: Move\nChoice: ",
           player->name, active.name, active.currentHp, active.maxHp);
    if (scanf("%d", choiceOut) != 1 || *choiceOut < 1 || *choiceOut > 3) {
        while (getchar() != '\n') {}
        *choiceOut = 1;
    }

    *moveIdxOut = 0;
    *switchIdxOut = player->currentIndex;
    *targetOut = player->position;

    if (*choiceOut == 1) {
        for (int m = 0; m < POKEMON_MOVES_COUNT; m++) {
            printf("%d- %s (range %d)\n", m + 1, active.moves[m].name, active.moves[m].range);
        }
        int pick = 1;
        printf("Please select a move: ");
        if (scanf("%d", &pick) == 1 && pick >= 1 && pick <= POKEMON_MOVES_COUNT) {
            *moveIdxOut = pick - 1;
        }
    } else if (*choiceOut == 2) {
        for (int i = 0; i < TEAM_SIZE; i++) {
            if (player->Pokemons[i].currentHp > 0) {
                printf("%d - %s\n", i + 1, player->Pokemons[i].name);
            }
        }
        int pick = player->currentIndex + 1;
        printf("Please select a Pokemon to switch: ");
        if (scanf("%d", &pick) == 1 && pick >= 1 && pick <= TEAM_SIZE &&
            player->Pokemons[pick - 1].currentHp > 0) {
            *switchIdxOut = pick - 1;
        }
    } else if (*choiceOut == 3) {
        while (1) {
            Position cand;
            printf("Please enter target x and y: ");
            if (scanf("%d %d", &cand.x, &cand.y) != 2) {
                while (getchar() != '\n') {}
                continue;
            }
            int dist = calculateDistance(player->position, cand);
            int onOpponent = (cand.x == opponent->position.x && cand.y == opponent->position.y);
            if (cand.x >= 0 && cand.x < BOARD_SIZE && cand.y >= 0 && cand.y < BOARD_SIZE &&
                !onOpponent && dist >= 1 && dist <= 3) {
                *targetOut = cand;
                break;
            }
            printf("Invalid cell! Must be in 0..9, not opponent's cell, distance 1..3.\n");
        }
    }
}

/* here it applies one player's movement if destination is not currently occupied */
static void applyMove(Player *mover, const Player *other, Position target,
                      char *logBuf, size_t logSize) {
    char line[LINE_BUF_LEN];
    if (target.x == other->position.x && target.y == other->position.y) {
        snprintf(line, sizeof(line), "%s's move was blocked!\n", mover->name);
    } else {
        mover->position = target;
        snprintf(line, sizeof(line), "%s moved to (%d,%d)\n",
                 mover->name, mover->position.x, mover->position.y);
    }
    appendLog(logBuf, logSize, line);
}

/* runs one full round: gathers inputs, switches, moves by speed, then attacks */
void roundTurn(int roundNumber, Player *player1, Player *player2, RoundLog *logEntry) {
    int p1Choice, p1Move, p1Switch;
    int p2Choice, p2Move, p2Switch;
    Position p1Old = player1->position, p2Old = player2->position;
    Position p1Target, p2Target;
    char logBuf[SUMM_LENGTH] = {0};

    printBoard(player1, player2);
    gatherChoice(player1, player2, &p1Choice, &p1Move, &p1Switch, &p1Target);
    gatherChoice(player2, player1, &p2Choice, &p2Move, &p2Switch, &p2Target);

    if (p1Choice == 2) {
        player1->currentIndex = p1Switch;
        char line[LINE_BUF_LEN];
        snprintf(line, sizeof(line), "%s switched to %s\n",
                 player1->name, player1->Pokemons[p1Switch].name);
        appendLog(logBuf, sizeof(logBuf), line);
    }
    if (p2Choice == 2) {
        player2->currentIndex = p2Switch;
        char line[LINE_BUF_LEN];
        snprintf(line, sizeof(line), "%s switched to %s\n",
                 player2->name, player2->Pokemons[p2Switch].name);
        appendLog(logBuf, sizeof(logBuf), line);
    }

    int p1Faster = (player1->Pokemons[player1->currentIndex].speed >=
                    player2->Pokemons[player2->currentIndex].speed);
    if (p1Faster) {
        if (p1Choice == 3) applyMove(player1, player2, p1Target, logBuf, sizeof(logBuf));
        if (p2Choice == 3) applyMove(player2, player1, p2Target, logBuf, sizeof(logBuf));
    } else {
        if (p2Choice == 3) applyMove(player2, player1, p2Target, logBuf, sizeof(logBuf));
        if (p1Choice == 3) applyMove(player1, player2, p1Target, logBuf, sizeof(logBuf));
    }

    applyDamage(player1, player2, p1Choice, p1Move, p1Old, p2Choice, p2Move, p2Old,
                logBuf, sizeof(logBuf));

    if (logEntry != NULL) {
        logEntry->roundNumber = roundNumber;
        snprintf(logEntry->summary, SUMM_LENGTH, "%s", logBuf);
    }
}
/* Main battle loop: grows RoundLog history with realloc each round and frees at end */
void game(Player *player1, Player *player2) {
    int roundNum = 1;
    RoundLog *history = NULL;
    int historyCount = 0;

    while (hasAlivePokemon(player1) && hasAlivePokemon(player2)) {
        ensureActiveAlive(player1);
        ensureActiveAlive(player2);
        if (!hasAlivePokemon(player1) || !hasAlivePokemon(player2)) break;

        RoundLog *grown = (RoundLog *)realloc(history, sizeof(RoundLog) * (size_t)(historyCount + 1));
        if (grown == NULL) {
            perror("Failed to reallocate battle history");
            free(history);
            exit(EXIT_FAILURE);
        }
        history = grown;
        historyCount++;

        roundTurn(roundNum, player1, player2, &history[historyCount - 1]);
        roundNum++;
    }
    printf("\n=== Match Over ===\n");
    printf("Winner: %s!\n", hasAlivePokemon(player1) ? player1->name : player2->name);
    printf("\n=== Battle History ===\n");
    for (int i = 0; i < historyCount; i++) {
        printf("Round %d: %s", history[i].roundNumber, history[i].summary);
    }
    free(history);
}