#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>

#define N 5
#define ITER 5

pthread_mutex_t chopstick[N];

static const char *NAME[N] = {
    "Aristotle", "Plato", "Socrates", "Hypatia", "Han Fei-zi"};

static void sleep_rand(int low, int high)
{
    int s = low + rand() % (high - low + 1);
    printf("[thinking %ds]\n", s);
    fflush(stdout);
    sleep(s);
}

static void take_left_chopstick(int philId, int id)
{
    // int left = id;
    // int right = (id - 1 + N) % N;

    // if (pthread_mutex_lock(&chopstick[left]) == 0)
    // {
    //     printf("%s picked up left chopstick %d\n", NAME[id], left);
    //     fflush(stdout);
    // }

    // if (pthread_mutex_lock(&chopstick[right]) == 0)
    // {
    //     printf("%s picked up right chopstick %d\n", NAME[id], right);
    //     fflush(stdout);
    // }

    pthread_mutex_lock(&chopstick[id]);
    printf("%s picked up left chopstick %d\n", NAME[philId], id);
    fflush(stdout);
}

static void take_right_chopstick(int philId, int id)
{
    // int left = id;
    // int right = (id - 1 + N) % N;

    // if (pthread_mutex_lock(&chopstick[left]) == 0)
    // {
    //     printf("%s picked up left chopstick %d\n", NAME[id], left);
    //     fflush(stdout);
    // }

    // if (pthread_mutex_lock(&chopstick[right]) == 0)
    // {
    //     printf("%s picked up right chopstick %d\n", NAME[id], right);
    //     fflush(stdout);
    // }

    pthread_mutex_lock(&chopstick[id]);
    printf("%s picked up right chopstick %d\n", NAME[philId], id);
    fflush(stdout);
}

static void put_down_chopstick(int philId, int left, int right)
{
    if (pthread_mutex_unlock(&chopstick[left]) == 0)
    {
        printf("%s put down left chopstick %d\n", NAME[philId], left);
    }

    if (pthread_mutex_unlock(&chopstick[right]) == 0)
    {
        printf("%s put down right chopstick %d\n", NAME[philId], right);
    }
}

static void *philosopher(void *arg)
{
    int id = *(int *)arg;
    int left = id;
    int right = (id - 1 + N) % N;

    for (int i = 0; i < ITER; i++)
    {
        printf("%s is thinking\n", NAME[id]);
        sleep_rand(1, 5);

        printf("%s is hungry\n", NAME[id]);
        take_left_chopstick(id, left);
        sleep_rand(2, 8);
        take_right_chopstick(id, right);

        printf("%s is eating\n", NAME[id]);
        sleep_rand(5, 10);

        put_down_chopstick(id, left, right);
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
