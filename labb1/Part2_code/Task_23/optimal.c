#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    // unpack argV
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

    int capacity = 1024; // preemptively sätt en stor size så vi inte måste reallocata mer size for arrayen i memory
    int ref_count = 0;   // count av referencer som storas i arrayen just nu;

    int *referenced_pages = malloc(capacity * sizeof(int));
    while (fgets(line, 20, file))
    {
        // Guard som utökar referenced pages vid behov
        if (ref_count == capacity)
        {
            capacity *= 2;
            referenced_pages = realloc(referenced_pages, capacity * sizeof(int));
        }
        referenced_pages[ref_count++] = atoi(line) / pageSize;
    }
    fclose(file);

    printf("Result | %d page faults\n", pageFaultsCount);
    fclose(file);
    free(page_in_mem);

    return 0;
}