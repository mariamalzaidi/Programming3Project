#include <stdio.h>
#include <string.h>
#include "pokemon.h"

int calculateDistance(Position a, Position b)
{
    int dx = a.x - b.x;
    int dy = a.y - b.y;

    if (dx < 0) {
        dx = -dx;
    }
    if (dy < 0) {
        dy = -dy;
    }
    return dx + dy;
}

void printBoard(Player *player1, Player *player2)
{
    int x, y;

    printf("\n  ");
    for (x = 0; x < BOARD_SIZE; x++) {
        printf("%d ", x);
    }
    printf("\n");
    for (y = 0; y < BOARD_SIZE; y++) {
        printf("%d ", y);
        for (x = 0; x < BOARD_SIZE; x++) {
            if (player1->position.x == x && player1->position.y == y) {
                printf("1 ");
            } else if (player2->position.x == x && player2->position.y == y) {
                printf("2 ");
            } else {
                printf(". ");
            }
        }
        printf("\n");
    }
    printf("\n1: %s HP %d/%d (%d,%d)\n", CURRENT(player1).name, CURRENT(player1).currentHP,
           CURRENT(player1).maxHP, player1->position.x, player1->position.y);
    printf("2: %s HP %d/%d (%d,%d)\n", CURRENT(player2).name, CURRENT(player2).currentHP,
           CURRENT(player2).maxHP, player2->position.x, player2->position.y);
    printf("Distance: %d\n", calculateDistance(player1->position, player2->position));
}

/* adds a piece of text to the round summary (never exceeds SUMMARY_LEN) */
void addEvent(char *summary, const char *text)
{
    size_t len = strlen(summary);
    size_t i = 0;

    if (len > 0) {
        const char *sep = " | ";
        while (sep[i] != '\0' && len < SUMMARY_LEN - 1) {
            summary[len] = sep[i];
            len++;
            i++;
        }
        i = 0;
    }
    while (text[i] != '\0' && len < SUMMARY_LEN - 1) {
        summary[len] = text[i];
        len++;
        i++;
    }
    summary[len] = '\0';
}

static float getMultiplier(const Type *attackType, const Type *defenderType)
{
    int i;
    for (i = 0; i < EFFECT_COUNT; i++) {
        if (strcmp(attackType->effects[i].defName, defenderType->name) == 0) {
            return attackType->effects[i].multiplier;
        }
    }
    return 1.0f;
}

static void singleAttack(Pokemon *attacker, Player *atkPlayer, Player *defPlayer, Move *move, char *summary)
{
    Pokemon *defender = &CURRENT(defPlayer);
    char text[256];
    int distance = calculateDistance(atkPlayer->position, defPlayer->position);
    int i, damage;
    double atkStat, defStat, effect, stab, result;

    if (distance > move->range) {
        printf("%s is out of range! (distance %d, range %d)\n", move->name, distance, move->range);
        sprintf(text, "%s used %s but it was out of range", attacker->name, move->name);
        addEvent(summary, text);
        return;
    }

    if (move->category == PHYSICAL) {
        atkStat = attacker->attack;
        defStat = defender->defense;
    } else {
        atkStat = attacker->spAtk;
        defStat = defender->spDef;
    }

    effect = (double)getMultiplier(&move->type, &defender->types[0])
           * (double)getMultiplier(&move->type, &defender->types[1]);

    if (strcmp(move->type.name, attacker->types[0].name) == 0 ||
        strcmp(move->type.name, attacker->types[1].name) == 0) {
        stab = 1.5;
    } else {
        stab = 1.0;
    }

    result = (double)move->power * atkStat / defStat * effect * stab;
    damage = (int)result;
    if (result > 0 && damage < 1) {
        damage = 1;
    }

    defender->currentHP -= damage;
    if (defender->currentHP < 0) {
        defender->currentHP = 0;
    }

    printf("%s used %s! %s took %d damage (HP %d/%d).\n", attacker->name, move->name,
           defender->name, damage, defender->currentHP, defender->maxHP);
    if (effect == 0) {
        printf("It has no effect...\n");
    } else if (effect > 1) {
        printf("It's super effective!\n");
    } else if (effect < 1) {
        printf("It's not very effective...\n");
    }

    sprintf(text, "%s used %s (%d damage)", attacker->name, move->name, damage);
    addEvent(summary, text);

    if (defender->currentHP == 0) {
        printf("%s fainted!\n", defender->name);
        sprintf(text, "%s fainted", defender->name);
        addEvent(summary, text);
        for (i = 1; i <= TEAM_SIZE; i++) {
            if (defPlayer->Pokemons[i - 1].currentHP > 0) {
                defPlayer->currentIndex = i;
                printf("%s sent out %s!\n", defPlayer->name, defPlayer->Pokemons[i - 1].name);
                break;
            }
        }
    }
}

void applyDamage(Player *player1, Player *player2, Move *move1, Move *move2, char *summary)
{
    Pokemon *att1 = &CURRENT(player1);
    Pokemon *att2 = &CURRENT(player2);

    if (att1->speed >= att2->speed) {
        if (move1 != NULL) {
            singleAttack(att1, player1, player2, move1, summary);
        }
        if (move2 != NULL && att2->currentHP > 0) {
            singleAttack(att2, player2, player1, move2, summary);
        }
    } else {
        if (move2 != NULL) {
            singleAttack(att2, player2, player1, move2, summary);
        }
        if (move1 != NULL && att1->currentHP > 0) {
            singleAttack(att1, player1, player2, move1, summary);
        }
    }
}
