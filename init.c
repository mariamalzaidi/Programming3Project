#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "pokemon.h"

static void fileError(const char *filename)
{
    printf("Error: problem while reading %s\n", filename);
    exit(1);
}

static void memoryError(void)
{
    printf("Error: memory allocation failed\n");
    exit(1);
}

/* counts the non-empty lines of a file */
static int countLines(const char *filename)
{
    FILE *f = fopen(filename, "r");
    char buffer[512];
    int count = 0;

    if (f == NULL) {
        fileError(filename);
    }
    while (fgets(buffer, sizeof(buffer), f) != NULL) {
        if (buffer[0] != '\n' && buffer[0] != '\r' && buffer[0] != '\0') {
            count++;
        }
    }
    fclose(f);
    return count;
}

static Type *findType(Type *types, const char *name)
{
    int i;
    for (i = 0; i < TYPE_COUNT; i++) {
        if (strcmp(types[i].name, name) == 0) {
            return &types[i];
        }
    }
    return NULL;
}

static int contains(const int *array, int size, int value)
{
    int i;
    for (i = 0; i < size; i++) {
        if (array[i] == value) {
            return 1;
        }
    }
    return 0;
}

void initializeTypes(Type *types)
{
    FILE *f = fopen("types.txt", "r");
    int i, j;

    if (f == NULL) {
        fileError("types.txt");
    }
    for (i = 0; i < TYPE_COUNT; i++) {
        if (fscanf(f, "%39s", types[i].name) != 1) {
            fileError("types.txt");
        }
        for (j = 0; j < TYPE_COUNT; j++) {
            strcpy(types[i].effects[j].atkName, types[i].name);
            if (fscanf(f, "%39s %f", types[i].effects[j].defName,
                       &types[i].effects[j].multiplier) != 2) {
                fileError("types.txt");
            }
        }
        /* last element: the "None" defending type, multiplier is always 1 */
        strcpy(types[i].effects[TYPE_COUNT].atkName, types[i].name);
        strcpy(types[i].effects[TYPE_COUNT].defName, "None");
        types[i].effects[TYPE_COUNT].multiplier = 1.0f;
    }
    fclose(f);
}

void initializeMoves(Move **moves, int *moveCount, Type *types)
{
    FILE *f;
    int i;
    char typeName[NAME_LEN];
    char category[NAME_LEN];
    float power;
    Type *t;

    *moveCount = countLines("moves.txt");
    *moves = malloc((size_t)(*moveCount) * sizeof(Move));
    if (*moves == NULL) {
        memoryError();
    }

    f = fopen("moves.txt", "r");
    if (f == NULL) {
        fileError("moves.txt");
    }
    for (i = 0; i < *moveCount; i++) {
        if (fscanf(f, "%39s %39s %39s %f", (*moves)[i].name, typeName, category, &power) != 4) {
            fileError("moves.txt");
        }
        t = findType(types, typeName);
        if (t == NULL) {
            fileError("moves.txt");
        }
        (*moves)[i].type = *t;
        (*moves)[i].power = (int)power;
        if (strcmp(category, "Physical") == 0) {
            (*moves)[i].category = PHYSICAL;
            (*moves)[i].range = 2;
        } else {
            (*moves)[i].category = SPECIAL;
            (*moves)[i].range = 4;
        }
    }
    fclose(f);
}

void initializePokemons(Pokemon **pokemons, int *pokemonCount, Move *moves, int moveCount, Type *types)
{
    FILE *f;
    int i, j, idx;
    int chosen[MOVE_COUNT];
    char type1[NAME_LEN];
    char type2[NAME_LEN];
    Type none;
    Type *t;

    /* build the "None" type: every multiplier is 1 */
    strcpy(none.name, "None");
    for (j = 0; j < TYPE_COUNT; j++) {
        strcpy(none.effects[j].atkName, "None");
        strcpy(none.effects[j].defName, types[j].name);
        none.effects[j].multiplier = 1.0f;
    }
    strcpy(none.effects[TYPE_COUNT].atkName, "None");
    strcpy(none.effects[TYPE_COUNT].defName, "None");
    none.effects[TYPE_COUNT].multiplier = 1.0f;

    *pokemonCount = countLines("pokemon.txt");
    *pokemons = malloc((size_t)(*pokemonCount) * sizeof(Pokemon));
    if (*pokemons == NULL) {
        memoryError();
    }

    f = fopen("pokemon.txt", "r");
    if (f == NULL) {
        fileError("pokemon.txt");
    }
    for (i = 0; i < *pokemonCount; i++) {
        Pokemon *p = &(*pokemons)[i];
        if (fscanf(f, "%39s %39s %39s %d %d %d %d %d %d", p->name, type1, type2,
                   &p->maxHP, &p->attack, &p->defense, &p->spAtk, &p->spDef, &p->speed) != 9) {
            fileError("pokemon.txt");
        }
        p->currentHP = p->maxHP;

        t = findType(types, type1);
        if (t == NULL) {
            fileError("pokemon.txt");
        }
        p->types[0] = *t;

        if (strcmp(type2, "-") == 0) {
            p->types[1] = none;
        } else {
            t = findType(types, type2);
            if (t == NULL) {
                fileError("pokemon.txt");
            }
            p->types[1] = *t;
        }

        /* 4 unique random moves */
        for (j = 0; j < MOVE_COUNT; j++) {
            do {
                idx = rand() % moveCount;
            } while (contains(chosen, j, idx));
            chosen[j] = idx;
            p->moves[j] = moves[idx];
        }
    }
    fclose(f);
}

static void setupPlayer(Player *player, const char *name, Pokemon *pokemons, int pokemonCount, int x, int y)
{
    int chosen[TEAM_SIZE];
    int i, idx;

    strcpy(player->name, name);
    for (i = 0; i < TEAM_SIZE; i++) {
        do {
            idx = rand() % pokemonCount;
        } while (contains(chosen, i, idx));
        chosen[i] = idx;
        player->Pokemons[i] = pokemons[idx];
    }
    player->currentIndex = 1;
    player->position.x = x;
    player->position.y = y;
}

void initialize(Type *types, Move **moves, int *moveCount, Pokemon **pokemons,
                int *pokemonCount, Player *player1, Player *player2)
{
    srand((unsigned int)time(NULL));

    initializeTypes(types);
    initializeMoves(moves, moveCount, types);
    initializePokemons(pokemons, pokemonCount, *moves, *moveCount, types);

    setupPlayer(player1, "Player1", *pokemons, *pokemonCount, 0, 4);
    setupPlayer(player2, "Player2", *pokemons, *pokemonCount, 9, 4);
}

void freeMemory(Move *moves, Pokemon *pokemons)
{
    free(moves);
    free(pokemons);
}
