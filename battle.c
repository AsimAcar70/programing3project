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
/* Helper: prompts player for direction and steps (1-2) and updates position */
static void movePlayer(Player *player, char *logBuf, size_t logSize) {
    int dir = 0;
    int steps = 1;

    printf("%s, choose direction (1=Up, 2=Down, 3=Left, 4=Right): ", player->name);
    if (scanf("%d", &dir) != 1) {
        while (getchar() != '\n') {}
        return;
    }

    printf("Steps (1 or 2): ");
    if (scanf("%d", &steps) != 1) {
        while (getchar() != '\n') {}
        steps = 1;
    }
    if (steps < 1) steps = 1;
    if (steps > 2) steps = 2;

    if (dir == 1) player->position.y -= steps;
    else if (dir == 2) player->position.y += steps;
    else if (dir == 3) player->position.x -= steps;
    else if (dir == 4) player->position.x += steps;

    if (player->position.x < 0) player->position.x = 0;
    if (player->position.x >= BOARD_SIZE) player->position.x = BOARD_SIZE - 1;
    if (player->position.y < 0) player->position.y = 0;
    if (player->position.y >= BOARD_SIZE) player->position.y = BOARD_SIZE - 1;
    
    if (logBuf != NULL && logSize > 1) {
        char line[LINE_BUF_LEN];
        snprintf(line, sizeof(line), "%s moved to (%d, %d).\n",
                 player->name, player->position.x, player->position.y);
        strncat(logBuf, line, logSize - strlen(logBuf) - 1);
    }
}

/* Helper: displays alive team members and switches active Pokemon */
static void switchPokemon(Player *player, char *logBuf, size_t logSize) {
    printf("%s's available Pokemon:\n", player->name);
    for (int i = 0; i < TEAM_SIZE; i++) {
        printf("  %d) %s (HP: %d/%d)\n",
               i + 1, player->Pokemons[i].name,
               player->Pokemons[i].currentHp, player->Pokemons[i].maxHp);
    }

    int pick = 0;
    printf("Select Pokemon (1-%d): ", TEAM_SIZE);
    if (scanf("%d", &pick) != 1) {
        while (getchar() != '\n') {}
        return;
    }
    char line[LINE_BUF_LEN];
    if (pick >= 1 && pick <= TEAM_SIZE && player->Pokemons[pick - 1].currentHp > 0) {
        player->currentIndex = pick-1;
        printf("%s sent out %s!\n", player->name, player->Pokemons[pick - 1].name);
         if (logBuf != NULL && logSize > 1) {
            snprintf(line, sizeof(line), "%s sent out %s.\n",
                     player->name, player->Pokemons[pick - 1].name);
            strncat(logBuf, line, logSize - strlen(logBuf) - 1);
        }  
    } else {
        printf("Invalid or fainted selection; keeping current Pokemon.\n");
        if (logBuf != NULL && logSize > 1) {
            snprintf(line, sizeof(line), "%s kept active Pokemon.\n", player->name);
            strncat(logBuf, line, logSize - strlen(logBuf) - 1);
        }
    }
}

/* Helper: gathers one player's action for the round */
static void promptPlayerTurn(Player *player, int *outChoice, int *outMoveIdx, char *logBuf, size_t logSize) {
    int idx = player->currentIndex;
    if (idx < 0 || idx >= TEAM_SIZE) idx = 0;
    Pokemon *active = &player->Pokemons[idx];

    printf("\n--- %s's Turn | Active: %s (HP: %d/%d) | Pos: (%d, %d) ---\n",
           player->name, active->name, active->currentHp, active->maxHp,
           player->position.x, player->position.y);
    printf("1) Attack   2) Move   3) Switch Pokemon\nChoose action: ");

    int choice = 1;
    if (scanf("%d", &choice) != 1) {
        while (getchar() != '\n') {}
        choice = 1;
    }

    *outChoice = choice;
    *outMoveIdx = 0;

    if (choice == 1) {
        for (int m = 0; m < POKEMON_MOVES_COUNT; m++) {
            printf("  %d) %s (Pow: %.0f, Range: %d)\n",
                   m + 1, active->moves[m].name,
                   active->moves[m].power, active->moves[m].range);
        }
        int movePick = 1;
        printf("Select move (1-%d): ", POKEMON_MOVES_COUNT);
        if (scanf("%d", &movePick) == 1 && movePick >= 1 && movePick <= POKEMON_MOVES_COUNT) {
            *outMoveIdx = movePick - 1;
        }
    } else if (choice == 2) {
        movePlayer(player, logBuf, logSize);
    } else if (choice == 3) {
        switchPokemon(player, logBuf, logSize);
    }
}

/* Executes one full turn for both players and prints battle log */
void roundTurn(int roundNumber, Player *player1, Player *player2,RoundLog *logEntry) {
    Position p1OldPos = player1->position;
    Position p2OldPos = player2->position;
    int p1Choice = 1, p1MoveIdx = 0;
    int p2Choice = 1, p2MoveIdx = 0;
    char logBuf[SUMM_LENGTH] = {0};
    
    printf("\n==================== Round %d ====================\n", roundNumber);
    promptPlayerTurn(player1, &p1Choice, &p1MoveIdx, logBuf, sizeof(logBuf));
    promptPlayerTurn(player2, &p2Choice, &p2MoveIdx, logBuf, sizeof(logBuf));
    
    
    applyDamage(player1, player2,
                p1Choice, p1MoveIdx, p1OldPos,
                p2Choice, p2MoveIdx, p2OldPos,
                logBuf, sizeof(logBuf));

    if (logBuf[0] != '\0') {
        printf("\n=== Round Summary ===\n%s", logBuf);
    }
     if (logEntry != NULL) {
        logEntry->roundNumber = roundNumber;
        snprintf(logEntry->summary, SUMM_LENGTH, "%s", logBuf);
    }
}
/* Helper: returns 1 if at least one Pokemon on the player's team has HP > 0 */
static int hasAlivePokemon(const Player *player) {
    for (int i = 0; i < TEAM_SIZE; i++) {
        if (player->Pokemons[i].currentHp > 0) {
            return 1;
        }
    }
    return 0;
}

/* Helper: switches active Pokemon automatically if the current one faints */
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

/* Runs the main battle loop until one player has no surviving Pokemon */
void game(Player *player1, Player *player2) {
    int roundNum = 1;
    RoundLog currentLog;

    while (hasAlivePokemon(player1) && hasAlivePokemon(player2)) {
        ensureActiveAlive(player1);
        ensureActiveAlive(player2);
        if (!hasAlivePokemon(player1) || !hasAlivePokemon(player2)) {
            break;
        }

        printBoard(player1, player2);
        roundTurn(roundNum, player1, player2, &currentLog);
        roundNum++;
    }

    printf("\n=== Match Over ===\n");
    if (hasAlivePokemon(player1)) {
        printf("Winner: %s!\n", player1->name);
    } else if (hasAlivePokemon(player2)) {
        printf("Winner: %s!\n", player2->name);
    } else {
        printf("Match ended in a draw!\n");
    }
}