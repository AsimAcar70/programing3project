#include <math.h>               
#include <stdio.h>              
#include <stdlib.h>             
#include <string.h>             
#include "game.h"/* for structs, constants, and prototypes */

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