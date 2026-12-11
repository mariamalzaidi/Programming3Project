#ifndef POKEMON_H
#define POKEMON_H

#define NAME_LEN 40
#define TYPE_COUNT 18
#define EFFECT_COUNT 19      /* 18 types + None */
#define BOARD_SIZE 10
#define TEAM_SIZE 6
#define MOVE_COUNT 4
#define SUMMARY_LEN 200

/* currentIndex is 1-based (1..6), so the current Pokemon is Pokemons[currentIndex - 1] */
#define CURRENT(p) ((p)->Pokemons[(p)->currentIndex - 1])

typedef enum { PHYSICAL, SPECIAL } Category;

typedef struct {
    char atkName[NAME_LEN];
    char defName[NAME_LEN];
    float multiplier;
} TypeEffect;

typedef struct {
    char name[NAME_LEN];
    TypeEffect effects[EFFECT_COUNT];
} Type;

typedef struct {
    char name[NAME_LEN];
    Type type;
    Category category;
    int power;
    int range;
} Move;

typedef struct {
    int x;
    int y;
} Position;

typedef struct {
    char name[NAME_LEN];
    Type types[2];
    int maxHP;
    int currentHP;
    int attack;
    int defense;
    int spAtk;
    int spDef;
    int speed;
    Move moves[MOVE_COUNT];
} Pokemon;

typedef struct {
    char name[NAME_LEN];
    Pokemon Pokemons[TEAM_SIZE];
    int currentIndex;
    Position position;
} Player;

typedef struct {
    int roundNumber;
    char summary[SUMMARY_LEN];
} RoundLog;

/* init.c */
void initializeTypes(Type *types);
void initializeMoves(Move **moves, int *moveCount, Type *types);
void initializePokemons(Pokemon **pokemons, int *pokemonCount, Move *moves, int moveCount, Type *types);
void initialize(Type *types, Move **moves, int *moveCount, Pokemon **pokemons,
                int *pokemonCount, Player *player1, Player *player2);
void freeMemory(Move *moves, Pokemon *pokemons);

/* game.c */
void game(Player *player1, Player *player2);
void playRound(Player *player1, Player *player2, RoundLog *log, int roundNumber);

/* battle.c */
void printBoard(Player *player1, Player *player2);
int calculateDistance(Position a, Position b);
void applyDamage(Player *player1, Player *player2, Move *move1, Move *move2, char *summary);
void addEvent(char *summary, const char *text);

#endif
