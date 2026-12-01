#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>

// shared var
struct chopstick chopsticks[5];
struct philosophers philosopher[5];
char names[5][32] = {"Tanenbaum", "Bos", "Lamport", "Stallings", "Silberschatz"};

// helpers
static void sleep_rand(int min, int max)
{
    int delay = rand() % (max - min + 1) + min;
    sleep(delay);
}

struct chopsticks
{
    pthread_mutex_t lock;
};

struct philosopherArgs
{
    int id;
    char name[32];
};

struct philosopher
{
    int id;
    struct chopsticks *left;
    struct chopsticks *right;
    char name[32];
};

// pick left chop function
// lock
// print left chop
// unlock

// pick right chp function

void *child(void *buf)
{
    // wait random time between 1-5s
    // Lock mutex
    // take left function
    //  Wait 2-8s
    //  Take right function
    //  Eat for 5-10s
    //  Put down both chopsticks
    //  Write in terminal
    // unlock mutex
    //
}

int main(int argc, char **argv)
{
    pthread_t *children;
    children = malloc(5 * sizeof(pthread_t));
    for (int i = 0; i < 5; i++)
    {
        pthread_mutex_init(&chopsticks[i].lock, NULL);
    }
    for (int i = 0; i < 5; i++)
    {
        philosopherArgs[i].id = i;
        philosopherArgs[i].name = names[i];
        pthread_create(&children[i], NULL, child, &philosopherArgs);
    }
}