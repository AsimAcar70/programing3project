#ifndef GAME_H /* this here pevents this hedar from being included twice */
#define GAME_H /*marks GAME_H asdefined */

#define BOARD_SIZE 10 /*the grid is 10 by 10*/
#define NUM_TYPES 18
#define TYPE_EFFECTS_COUNT 19 /*this initilaze 19 becouse of 18 types and one more for synthetic "none" type*/
#define NAME_LENG 64 
/*defin makes doing updates easiar with initializing sizes*/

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
