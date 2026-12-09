#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        fprintf(stderr, "Usage | num_of_phys_pages, page_size, filename \n");
        return 1;
    }

    int numPages = atoi(argv[1]);
    int pageSize = atoi(argv[2]);
    if (numPages <= 0 || pageSize <= 0)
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

    // 1. Läs hela spåret till en array av sidnummer
    long capacity = 1024, n = 0;
    unsigned int *refs = malloc(capacity * sizeof(*refs));
    unsigned int address, maxPage = 0;

    while (fscanf(file, "%u", &address) == 1)
    {
        if (n == capacity)
        {
            capacity *= 2;
            refs = realloc(refs, capacity * sizeof(*refs));
        }
        refs[n] = address / pageSize;
        if (refs[n] > maxPage)
            maxPage = refs[n];
        n++;
    }
    fclose(file);

    // 2. Förberäkna: nextOcc[i] = index för nästa referens till samma sida (n = aldrig mer)
    long *nextOcc = malloc(n * sizeof(*nextOcc));
    long *lastSeen = malloc(((long)maxPage + 1) * sizeof(*lastSeen));
    for (long p = 0; p <= maxPage; p++)
        lastSeen[p] = n;

    for (long i = n - 1; i >= 0; i--)
    {
        nextOcc[i] = lastSeen[refs[i]];
        lastSeen[refs[i]] = i;
    }

    // 3. Simulera OPT
    long *page_in_mem = malloc(numPages * sizeof(*page_in_mem));
    long *nextUse = malloc(numPages * sizeof(*nextUse)); // när sidan i ramen används nästa gång
    for (int f = 0; f < numPages; f++)
    {
        page_in_mem[f] = -1;
        nextUse[f] = 0;
    }

    long pageFault = 0;

    for (long i = 0; i < n; i++)
    {
        long page = refs[i];

        int found = -1;
        for (int f = 0; f < numPages; f++)
            if (page_in_mem[f] == page)
            {
                found = f;
                break;
            }

        if (found >= 0)
        {
            nextUse[found] = nextOcc[i]; // träff: uppdatera nästa användning
        }
        else
        {
            pageFault++;

            // offer: tom ram, annars den som används längst fram i tiden
            int victim = 0;
            for (int f = 0; f < numPages; f++)
            {
                if (page_in_mem[f] == -1)
                {
                    victim = f;
                    break;
                }
                if (nextUse[f] > nextUse[victim])
                    victim = f;
            }
            page_in_mem[victim] = page;
            nextUse[victim] = nextOcc[i];
        }
    }

    printf("Result | %ld page faults\n", pageFault);

    free(refs);
    free(nextOcc);
    free(lastSeen);
    free(page_in_mem);
    free(nextUse);
    return 0;
}