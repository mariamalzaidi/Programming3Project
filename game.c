#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pokemon.h"

typedef struct {
    int type;          /* 1 = attack, 2 = change Pokemon, 3 = move */
    int moveIndex;     /* 1..4 */
    int switchIndex;   /* 1..6 */
    Position target;
} Action;

static void flushLine(void)
{
    int c;
    do {
        c = getchar();
    } while (c != '\n' && c != EOF);
}

static int readInt(const char *prompt, int min, int max)
{
    int value = 0;
    int result;

    while (1) {
        printf("%s", prompt);
        result = scanf("%d", &value);
        if (result == EOF) {
            printf("\nInput ended. Exiting.\n");
            exit(1);
        }
        flushLine();
        if (result == 1 && value >= min && value <= max) {
            return value;
        }
        printf("Invalid input. Enter a number between %d and %d.\n", min, max);
    }
}

static int hasAlive(const Player *p)
{
    int i;
    for (i = 0; i < TEAM_SIZE; i++) {
        if (p->Pokemons[i].currentHP > 0) {
            return 1;
        }
    }
    return 0;
}

static int hasOtherAlive(const Player *p)
{
    int i;
    for (i = 1; i <= TEAM_SIZE; i++) {
        if (i != p->currentIndex && p->Pokemons[i - 1].currentHP > 0) {
            return 1;
        }
    }
    return 0;
}

static int chooseAction(Player *p)
{
    int choice;

    while (1) {
        printf("\n%s (%s) - choose an action:\n1- Attack\n2- Change Pokemon\n3- Move\n",
               p->name, CURRENT(p).name);
        choice = readInt("Your choice: ", 1, 3);
        if (choice == 2 && !hasOtherAlive(p)) {
            printf("You have no other Pokemon that can fight.\n");
            continue;
        }
        return choice;
    }
}

static int selectMove(Player *p)
{
    int i;
    for (i = 0; i < MOVE_COUNT; i++) {
        printf("%d- %s (range %d)\n", i + 1, CURRENT(p).moves[i].name, CURRENT(p).moves[i].range);
    }
    return readInt("Please select a move: ", 1, MOVE_COUNT);
}

static int selectPokemon(Player *p)
{
    int i, choice;

    for (i = 1; i <= TEAM_SIZE; i++) {
        if (i != p->currentIndex && p->Pokemons[i - 1].currentHP > 0) {
            printf("%d- %s (HP %d/%d)\n", i, p->Pokemons[i - 1].name,
                   p->Pokemons[i - 1].currentHP, p->Pokemons[i - 1].maxHP);
        }
    }
    while (1) {
        choice = readInt("Please select a Pokemon to switch: ", 1, TEAM_SIZE);
        if (choice != p->currentIndex && p->Pokemons[choice - 1].currentHP > 0) {
            return choice;
        }
        printf("You cannot select that Pokemon.\n");
    }
}

static Position selectTarget(const Player *p, Position opponent)
{
    Position t = {0, 0};
    int result, d;

    while (1) {
        printf("Please enter target x and y: ");
        result = scanf("%d %d", &t.x, &t.y);
        if (result == EOF) {
            printf("\nInput ended. Exiting.\n");
            exit(1);
        }
        flushLine();
        if (result == 2 && t.x >= 0 && t.x < BOARD_SIZE && t.y >= 0 && t.y < BOARD_SIZE) {
            d = calculateDistance(p->position, t);
            if (d >= 1 && d <= 3 && !(t.x == opponent.x && t.y == opponent.y)) {
                return t;
            }
        }
        printf("Invalid target. It must be inside the board, not the opponent's cell, distance 1-3.\n");
    }
}

static void getDetails(Player *p, const Player *opponent, Action *a)
{
    a->moveIndex = 0;
    a->switchIndex = 0;
    a->target = p->position;
    printf("\n%s:\n", p->name);
    if (a->type == 1) {
        a->moveIndex = selectMove(p);
    } else if (a->type == 2) {
        a->switchIndex = selectPokemon(p);
    } else {
        a->target = selectTarget(p, opponent->position);
    }
}

static void doMove(Player *mover, const Player *opponent, Position target, char *summary)
{
    char text[256];

    if (target.x == opponent->position.x && target.y == opponent->position.y) {
        sprintf(text, "%s could not move to (%d,%d): cell occupied", CURRENT(mover).name, target.x, target.y);
    } else {
        mover->position = target;
        sprintf(text, "%s moved to (%d,%d)", CURRENT(mover).name, target.x, target.y);
    }
    printf("%s\n", text);
    addEvent(summary, text);
}

void playRound(Player *player1, Player *player2, RoundLog *log, int roundNumber)
{
    Action a1, a2;
    Move *m1 = NULL;
    Move *m2 = NULL;
    char summary[SUMMARY_LEN] = "";
    char text[256];
    int p1First;

    printf("\n========== Round %d ==========\n", roundNumber);
    printBoard(player1, player2);

    a1.type = chooseAction(player1);
    a2.type = chooseAction(player2);
    getDetails(player1, player2, &a1);
    getDetails(player2, player1, &a2);

    printf("\n--- Results ---\n");

    /* 1. change Pokemon */
    if (a1.type == 2) {
        player1->currentIndex = a1.switchIndex;
        sprintf(text, "%s switched to %s", player1->name, CURRENT(player1).name);
        printf("%s\n", text);
        addEvent(summary, text);
    }
    if (a2.type == 2) {
        player2->currentIndex = a2.switchIndex;
        sprintf(text, "%s switched to %s", player2->name, CURRENT(player2).name);
        printf("%s\n", text);
        addEvent(summary, text);
    }

    /* 2. move (faster first) */
    p1First = CURRENT(player1).speed >= CURRENT(player2).speed;
    if (p1First) {
        if (a1.type == 3) {
            doMove(player1, player2, a1.target, summary);
        }
        if (a2.type == 3) {
            doMove(player2, player1, a2.target, summary);
        }
    } else {
        if (a2.type == 3) {
            doMove(player2, player1, a2.target, summary);
        }
        if (a1.type == 3) {
            doMove(player1, player2, a1.target, summary);
        }
    }

    /* 3. attack */
    if (a1.type == 1) {
        m1 = &CURRENT(player1).moves[a1.moveIndex - 1];
    }
    if (a2.type == 1) {
        m2 = &CURRENT(player2).moves[a2.moveIndex - 1];
    }
    applyDamage(player1, player2, m1, m2, summary);

    log->roundNumber = roundNumber;
    strcpy(log->summary, summary);
}

void game(Player *player1, Player *player2)
{
    RoundLog *history = NULL;
    RoundLog *temp;
    int rounds = 0;
    int i;

    while (hasAlive(player1) && hasAlive(player2)) {
        temp = realloc(history, (size_t)(rounds + 1) * sizeof(RoundLog));
        if (temp == NULL) {
            printf("Error: memory allocation failed\n");
            free(history);
            exit(1);
        }
        history = temp;
        playRound(player1, player2, &history[rounds], rounds + 1);
        rounds++;
    }

    printf("\n========== GAME OVER ==========\n");
    if (hasAlive(player1)) {
        printf("Winner: %s\n", player1->name);
    } else {
        printf("Winner: %s\n", player2->name);
    }

    printf("\nBattle history:\n");
    for (i = 0; i < rounds; i++) {
        printf("Round %d: %s\n", history[i].roundNumber, history[i].summary);
    }
    free(history);
}
