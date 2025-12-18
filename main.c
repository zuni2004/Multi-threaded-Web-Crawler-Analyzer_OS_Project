#include "web_analyzer.h"
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>


int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        fprintf(stderr, "Usage: %s <url_list_file> <num_threads> <chunk_size>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *filename = argv[1];

    char *endptr;
    errno = 0;
    int num_threads = strtol(argv[2], &endptr, 10);
    if (errno != 0 || *endptr != '\0' || num_threads <= 0)
    {
        fprintf(stderr, "Invalid number of threads: %s\n", argv[2]);
        return EXIT_FAILURE;
    }

    errno = 0;
    int chunk_size = strtol(argv[3], &endptr, 10);
    if (errno != 0 || *endptr != '\0' || chunk_size <= 0)
    {
        fprintf(stderr, "Invalid chunk size: %s\n", argv[3]);
        return EXIT_FAILURE;
    }

    printf("Starting analysis with %d threads and chunk size %d...\n", num_threads, chunk_size);

    clock_t start = clock();

    process_url_list_from_file(filename, num_threads, chunk_size);

    clock_t end = clock();
    double duration = (double)(end - start) / CLOCKS_PER_SEC;

    printf("\nAnalysis completed in %.4f seconds.\n", duration);

    return EXIT_SUCCESS;
}














// #include "web_analyzer.h"
// #include <time.h>
// #include <stdio.h>
// #include <stdlib.h>

// #define MAX_CONFIGS 3 // adjust as needed

// int main(int argc, char *argv[])
// {
//     if (argc < 2)
//     {
//         fprintf(stderr, "Usage: %s <url_list_file>\n", argv[0]);
//         return 1;
//     }
//     const char *filename = argv[1];

//     int thread_counts[MAX_CONFIGS] = {2, 4, 8};
//     int chunk_sizes[MAX_CONFIGS] = {500, 1000, 2000};

//     FILE *log = fopen("timing_results.csv", "w");
//     if (!log)
//     {
//         perror("Cannot open timing_results.csv");
//         return 1;
//     }

//     fprintf(log, "Threads,ChunkSize,TimeSeconds\n");

//     for (int i = 0; i < MAX_CONFIGS; i++)
//     {
//         for (int j = 0; j < MAX_CONFIGS; j++)
//         {
//             int num_threads = thread_counts[i];
//             int chunk_size = chunk_sizes[j];

//             printf("\n=== Running with %d threads & chunk size %d ===\n", num_threads, chunk_size);
//             clock_t start = clock();

//             // Process URLs with current config
//             process_url_list_from_file(filename, num_threads, chunk_size);

//             clock_t end = clock();
//             double duration = (double)(end - start) / CLOCKS_PER_SEC;

//             // Log to CSV
//             fprintf(log, "%d,%d,%.4f\n", num_threads, chunk_size, duration);
//         }
//     }

//     fclose(log);
//     printf("\n✔ Timing data saved to 'timing_results.csv'\n");
//     return 0;
// }
