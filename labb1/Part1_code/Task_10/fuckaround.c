#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

#define N 5
#define ITER 3

pthread_mutex_t chopstick[N];

static const char *NAME[N] = {
    "Aristotle", "Plato", "Socrates", "Hypatia", "Han Fei-zi"};

static void sleep_rand(int low, int high)
{
    int s = low + rand() % (high - low + 1);
    printf("[sleeping %d s]\n", s);
    fflush(stdout);
    sleep(s);
}

static void take_chopstick()
{
}

static void put_down_chopstick()
{
}
