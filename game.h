#ifndef GAME_H /* this here pevents this hedar from being included twice */

#define GAME_H /*marks GAME_H asdefined */

#define BOARD_SIZE 10 /*the grid is 10 by 10*/
#define NUM_TYPES 18
#define TYPE_EFFECTS_COUNT 19 /*this initilaze 19 becouse of 18 types and one more for synthetic "none" type*/
#define NAME_LENG 64 
/*defin makes doing updates easiar with initializing sizes*/
#define POKEMON_TYPES_COUNT 2 /*a pokemon can have 2 types one of the 2 can be none or empty*/
#define POKEMON_MOVES_COUNT 4 /*each of these pokemons have 4 moves to play*/
#define TEAM_SIZE 6 /*one player can play with 6 pokemons*/
#define SUMM_LENGTH 200 /*a fixed size for arrayof vchars to store the game/round log*/

typedef struct /*this struct stores the ovarall damge coused by the attack */
{
    char atkName[NAME_LENG];
    char defName[NAME_LENG];
    double multiplier; /*dmge multiplier and its double becouse types.txt uses decimal with normal numbers*/

    /* data */
}Typeffect;

typedef struct /*this one right here stores a type name and the effectiveness it has over every defencse type */ 
{
 char name[NAME_LENG];
 Typeffect effects[TYPE_EFFECTS_COUNT];   /*effectiveness entries /records for all 19 target types  */
}Type;

/*this is here becouse there is 2 types of moves normal and uniqe*/
typedef enum {
    MOVE_PHYSICAL, /*th range of this will be 2 it will use attack vs defence */ 
    MOVE_SPECIAL  /*this has a range of 4 and uses spatt and spdef*/
} Moves;

typedef struct /*this represent a single move loaded from move.txt*/
{ 
    char name[NAME_LENG]; /*move name*/
    Type type; /*element type of the move*/
    Moves category; /*wether its special or not*/
    double power; /* Base power value from moves.txt */
    int range; /* Max Manhattan distance (set during initializeMoves) */
} Move;

    

typedef struct /*cordinants on the table*/
{
    int x;
    int y;

}Position;

typedef struct /*stands for a pokemon kind with uniq stats*/
{
    char name[NAME_LENG]; /*pokmemons name*/
    Type types[POKEMON_TYPES_COUNT]; /*primary type [0] and secondary type [1] and none if -*/
    int maxHp;
    int currentHp;
    int attack;
    int defense;
    int spAtk;
    int spDef;
    int speed;
    Move moves[POKEMON_MOVES_COUNT]; /*4 umique moves assigned randomly*/
}Pokemon;

typedef struct /*this struct represent one of 2 players their 6 pokemons an index for the active pokemon and a board cell*/
{
    char name[NAME_LENG]; /*player name */
    Pokemon Pokemons[TEAM_SIZE]; /*array for 6 pokemons*/
    int currentIndex; /*index for the active pokemon initalized as 1*/
    Position position; /*the x,y cordinates*/
    /* data */
}Player;

typedef struct /*stores one round at a time*/
{
    int roundNumber;
    char summary[SUMM_LENGTH];
    
}RoundLog;




