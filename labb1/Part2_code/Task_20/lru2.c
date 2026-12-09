#include <stdio.h>
#include <stdlib.h>

int findLRU(int numPages, int *counter)
{
    int highest = 0;
    for (int i = 0; i < numPages; ++i)
    {

        if (counter[i] < counter[highest])
        {
            highest = i;
        }
    }

    return highest;
}

int main(int argc, char *argv[])
{
    int numPages = atoi(argv[1]);
    int pageSize = atoi(argv[2]);
    char line[20];

    if (!numPages || !pageSize || !argv[3])
    {
        fprintf(stderr, "Usage | num_of_phys_pages, page_size, filename \n");
        return 1;
    }

    FILE *file = fopen(argv[3], "r");
    if (file == NULL)
    {
        printf("Error | No such file exists\n");
        return 1;
    }
    int *page_in_mem = malloc(numPages * sizeof(int));
    int *counter = malloc(numPages * sizeof(int));
    int pageFault = 0;

    for (int frame = 0; frame < numPages; frame++)
        page_in_mem[frame] = -1;

    while (fgets(line, 20, file))
    {
        int referenced_page = atoi(line) / pageSize;
        int page_is_present = 0;
        int found = -1;

        for (int frame = 0; frame < numPages; frame++)
        {
            if (page_in_mem[frame] == referenced_page)
            {
                page_is_present = 1;
                counter[frame]++;
                break;
            }
            else
            {
                int lruIndex = findLRU(numPages, counter);
                page_in_mem[lruIndex] = referenced_page;
                counter[frame] = 0;
                pageFault++;
            }
        }
    }
    printf("Result | %d page faults\n", pageFault);
    fclose(file);
    free(page_in_mem);
}