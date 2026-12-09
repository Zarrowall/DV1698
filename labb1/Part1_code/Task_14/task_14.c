/***************************************************************************
 *
 * Sequential version of Matrix-Matrix multiplication
 *
 ***************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define SIZE 1024

static double a[SIZE][SIZE];
static double b[SIZE][SIZE];
static double c[SIZE][SIZE];

pthread_t threads[SIZE];
static int row_args[SIZE];

static void *para_init_matrix_thread(void *arg)
{
    int i = *(int *)arg;

    for (int j = 0; j < SIZE; j++)
    {
        /* Simple initialization, which enables us to easy check
         * the correct answer. Each element in c will have the same
         * value as SIZE after the matmul operation.
         */
        a[i][j] = 1.0;
        b[i][j] = 1.0;
    }
    return NULL;
}

static void
init_matrix(void)
{
    int i;

    for (i = 0; i < SIZE; i++)
    {
        // for (j = 0; j < SIZE; j++)
        // {
        //     /* Simple initialization, which enables us to easy check
        //      * the correct answer. Each element in c will have the same
        //      * value as SIZE after the matmul operation.
        //      */
        //     a[i][j] = 1.0;
        //     b[i][j] = 1.0;
        // }
        row_args[i] = i;
        if (pthread_create(&threads[i], NULL, para_init_matrix_thread, &row_args[i]) != 0)
        {
            perror("pthread_create");
            exit(EXIT_FAILURE);
        }
    }
}

static void *mat_thread(void *arg)
{
    int i = *(int *)arg;
    for (int j = 0; j < SIZE; j++)
    {
        c[i][j] = 0.0;
        for (int k = 0; k < SIZE; k++)
            c[i][j] = c[i][j] + a[i][k] * b[k][j];
    }

    return NULL;
}
static void
matmul_seq()
{

    for (int i = 0; i < SIZE; i++)
    {
        // for (j = 0; j < SIZE; j++)
        // {
        //     c[i][j] = 0.0;
        //     for (k = 0; k < SIZE; k++)
        //         c[i][j] = c[i][j] + a[i][k] * b[k][j];
        // }
        // row_args[i] = i;
        if (pthread_create(&threads[i], NULL, mat_thread, &row_args[i]) != 0)
        {
            perror("pthread_create");
            exit(EXIT_FAILURE);
        }
    }
}

static void
print_matrix(void)
{
    int i, j;

    for (i = 0; i < SIZE; i++)
    {
        for (j = 0; j < SIZE; j++)
            printf(" %7.2f", c[i][j]);
        printf("\n");
    }
}
/*

#TODO ORIGINAL CODE ABOVE DO NOT FUCKIN TOUCH

*/

int main(int argc, char **argv)
{
    init_matrix();
    matmul_seq();
    for (int i = 0; i < SIZE; ++i)
    {
        pthread_join(threads[i], NULL);
    }
    // print_matrix();

    return 0;
}
