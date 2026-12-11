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