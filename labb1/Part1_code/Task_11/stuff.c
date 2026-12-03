#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>

#define N 5
#define ITER 5

pthread_mutex_t chopstick[N];

static const char *NAME[N] = {
    "Tanenbaum", "Bos", "Lamport", "Stallings", "Silberschatz"};

static void sleep_rand(int low, int high)
{
    int s = low + rand() % (high - low + 1);
    printf("[thinking %ds]\n", s);
    fflush(stdout);
    sleep(s);
}

static void *philosopher(void *arg)
{
    int id = *(int *)arg;
    int left = id;
    int right = (id - 1 + N) % N;

    printf("%s is thinking...\n", NAME[id]);
    sleep_rand(1, 5);
    while (1)
    {
        pthread_mutex_lock(&chopstick[left]);
        printf("%s picked up left chopstick: %d\n", NAME[id], left);
        printf("%s is hungry... \n", NAME[id]);
        if (pthread_mutex_trylock(&chopstick[right]) == 0)
        {
            // Has left, got right chopstick
            printf("%s picked up right chopstick: %d\n", NAME[id], right);
            printf("%s is eating... \n", NAME[id]);
            sleep_rand(2, 8);

            pthread_mutex_unlock(&chopstick[left]);
            pthread_mutex_unlock(&chopstick[right]);
            printf("%s put down left chopstick: %d\n", NAME[id], left);
            printf("%s put down right chopstick: %d\n", NAME[id], right);
            break;
        }
        else
        {
            pthread_mutex_unlock(&chopstick[left]);
            printf("%s put down left chopstick: %d\n", NAME[id], left);
        }

        sleep_rand(1, 2);
    }
    return NULL;
}

int main(void)
{
    pthread_t threads[N];
    int ids[N];

    srand((unsigned)time(NULL));

    for (int i = 0; i < N; i++)
    {
        pthread_mutex_init(&chopstick[i], NULL);
    }

    for (int i = 0; i < N; i++)
    {
        ids[i] = i;
        if (pthread_create(&threads[i], NULL, philosopher, &ids[i]) != 0)
        {
            perror("pthread_create");
            exit(EXIT_FAILURE);
        }
    }

    for (int i = 0; i < N; i++)
        pthread_join(threads[i], NULL);

    for (int i = 0; i < N; i++)
        pthread_mutex_destroy(&chopstick[i]);

    return 0;
}
