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

    int *page_in_mem = malloc(numPages * sizeof(int));
    int pageFaultsCount = 0;
    int old_frame = 0;
    unsigned int address;

    for (int frame = 0; frame < numPages; frame++)
        page_in_mem[frame] = -1;

    // while (fscanf(file, "%u", &address) == 1)
    // {
    //     int referenced_page = address / pageSize;
    //     int page_is_present = 0;

    //     for (int frame = 0; frame < numPages; frame++)
    //     {
    //         if (page_in_mem[frame] == referenced_page)
    //         {
    //             page_is_present = 1;
    //             break;
    //         }
    //     }
    //     if (!page_is_present)
    //     {
    //         page_in_mem[old_frame] = referenced_page;
    //         old_frame = (old_frame + 1) % numPages;
    //         pageFaultsCount++;
    //     }
    // }

    // Read every line from file
    while (fgets(line, 20, file))
    {
        int referenced_page = atoi(line) / pageSize;
        int page_is_present = 0;

        for (int frame = 0; frame < numPages; frame++)
        {
            if (page_in_mem[frame] == referenced_page)
            {
                page_is_present = 1;
                break;
            }
        }
        if (!page_is_present)
        {
            page_in_mem[old_frame] = referenced_page;
            old_frame = (old_frame + 1) % numPages;
            pageFaultsCount++;
        }
    }
    printf("Result | %d page faults\n", pageFaultsCount);

    return 0;
}