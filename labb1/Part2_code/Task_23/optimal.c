#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    // unpack argV
    int numOfPages = atoi(argv[1]);
    int pageSize = atoi(argv[2]);
    char line[20];

    if (!numOfPages || !pageSize || !argv[3])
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

    int traceCapacity = 1024; // preemptively sätt en stor size så vi inte måste reallocata mer size for arrayen i memory
    int ref_count = 0;        // count av referencer som storas i arrayen just nu;
    int biggestPage = 0;

    int *referencedPages = malloc(traceCapacity * sizeof(int));
    while (fgets(line, 20, file))
    {
        // Guard som utökar referenced pages vid behov
        if (ref_count == traceCapacity)
        {
            traceCapacity *= 2;
            referencedPages = realloc(referencedPages, traceCapacity * sizeof(int));
        }

        // flyttade direkt modifiering av ref pages av atoi till en placeholder var
        // det va det som va fucked för att Biggestpage bara tog in  random shit värde från den

        int page = atoi(line) / pageSize;
        referencedPages[ref_count] = page;

        if (page > biggestPage)
        {
            biggestPage = page;
        }
        ref_count++;
    }
    fclose(file);

    int *nextOccurenceIndex = malloc(ref_count * sizeof(int));
    int *lastSeenIndex = malloc((biggestPage + 1) * sizeof(int));

    for (int i = 0; i <= biggestPage; i++)
    {
        lastSeenIndex[i] = ref_count;
    }

    for (int i = ref_count - 1; i >= 0; --i)
    {
        nextOccurenceIndex[i] = lastSeenIndex[referencedPages[i]];
        lastSeenIndex[referencedPages[i]] = i;
    }

    int *pages_in_memory = malloc(numOfPages * sizeof(int));
    int *next_use = malloc(numOfPages * sizeof(int));

    for (int i = 0; i < numOfPages; i++)
    {
        pages_in_memory[i] = -1;
        // va initialized till 0 men ska vara till reference count
        next_use[i] = ref_count;
    }

    int page_fault = 0;

    for (int i = 0; i < ref_count; i++)
    {
        int page = referencedPages[i];
        int found = -1;

        for (int j = 0; j < numOfPages; j++)
        {
            if (page == pages_in_memory[j])
            {
                found = j;
                break;
            }
        }

        if (found >= 0)
        {
            next_use[found] = nextOccurenceIndex[i];
        }
        else
        {
            page_fault++;
            int page_to_switch = 0;
            for (int i = 0; i < numOfPages; i++)
            {
                if (pages_in_memory[i] == -1)
                {
                    page_to_switch = i;
                    break;
                }
                if (next_use[i] > next_use[page_to_switch])
                {
                    page_to_switch = i;
                }
            }
            // flyttade ut ur Loopen så de inte uppdateras hela tiden
            pages_in_memory[page_to_switch] = page;
            next_use[page_to_switch] = nextOccurenceIndex[i];
        }
    }

    printf("Result | %d page faults\n", page_fault);
    free(referencedPages);
    free(nextOccurenceIndex);
    free(lastSeenIndex);

    free(pages_in_memory);
    free(next_use);

    return 0;
}