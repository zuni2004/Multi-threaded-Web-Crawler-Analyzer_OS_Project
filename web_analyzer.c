#include "web_analyzer.h"

WordCount word_frequency[MAX_WORDS];
int word_count = 0;
pthread_mutex_t word_frequency_mutex;

void process_url_list_from_file(const char *filename, int num_threads, int chunk_size)
{
    FILE *file = fopen(filename, "r");
    if (!file)
    {
        perror("Failed to open URL list file");
        exit(1);
    }
    char url[2048];
    while (fgets(url, sizeof(url), file))
    {
        url[strcspn(url, "\r\n")] = 0;
        if (strlen(url) == 0)
            continue;
        process_url(url, num_threads, chunk_size);
    }
    fclose(file);
}

char *download_url_content(const char *url)
{
    CURL *curl;
    CURLcode res;
    DownloadedContent chunk;
    chunk.memory = malloc(1);
    chunk.size = 0;

    if (chunk.memory == NULL)
    {
        fprintf(stderr, "Memory allocation failed before CURL init.\n");
        return NULL;
    }

    curl = curl_easy_init();
    if (!curl)
    {
        free(chunk.memory);
        return NULL;
    }

    clock_t start = clock();
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
    res = curl_easy_perform(curl);
    clock_t end = clock();

    if (res != CURLE_OK)
    {
        fprintf(stderr, "CURL error: %s\n", curl_easy_strerror(res));
        free(chunk.memory);
        curl_easy_cleanup(curl);
        return NULL;
    }

    curl_easy_cleanup(curl);
    printf("Download Time: %.4f seconds\n", (double)(end - start) / CLOCKS_PER_SEC);
    return chunk.memory;
}

size_t WriteCallback(void *contents, size_t size, size_t nmemb, void *userp)
{
    size_t real_size = size * nmemb;
    DownloadedContent *mem = (DownloadedContent *)userp;
    char *ptr = realloc(mem->memory, mem->size + real_size + 1);
    if (ptr == NULL)
    {
        fprintf(stderr, "realloc() failed\n");
        free(mem->memory);
        mem->memory = NULL;
        return 0;
    }
    mem->memory = ptr;
    memcpy(&(mem->memory[mem->size]), contents, real_size);
    mem->size += real_size;
    mem->memory[mem->size] = '\0';
    return real_size;
}

void process_text_chunks_with_threads(const char *text, int num_threads, int chunk_size)
{
    clock_t start = clock();
    int len = strlen(text);
    int current_start = 0;

    while (current_start < len)
    {
        int threads_this_round = 0;
        pthread_t threads[num_threads];
        ThreadContent thread_data[num_threads];

        for (int i = 0; i < num_threads && current_start < len; i++)
        {
            int current_end = current_start + chunk_size;
            if (current_end > len)
                current_end = len;

            while (current_end < len && !isspace(text[current_end]))
                current_end++;

            thread_data[i].text = text;
            thread_data[i].start = current_start;
            thread_data[i].end = current_end;

            pthread_create(&threads[i], NULL, process_chunk, &thread_data[i]);

            current_start = current_end;
            threads_this_round++;
        }

        for (int i = 0; i < threads_this_round; i++)
        {
            pthread_join(threads[i], NULL);
        }
    }

    clock_t end = clock();
    printf("Text Processing Time: %.4f seconds\n", (double)(end - start) / CLOCKS_PER_SEC);
}

void *process_chunk(void *arg)
{
    ThreadContent *data = (ThreadContent *)arg;
    char word[MAX_WORD_LEN];
    int i = data->start, j = 0;
    while (i < data->end)
    {
        if (is_valid_char(data->text[i]))
        {
            word[j++] = tolower(data->text[i]);
        }
        else if (j > 0)
        {
            word[j] = '\0';
            pthread_mutex_lock(&word_frequency_mutex);
            int found = 0;
            for (int k = 0; k < word_count; k++)
            {
                if (strcmp(word_frequency[k].word, word) == 0)
                {
                    word_frequency[k].count++;
                    found = 1;
                    break;
                }
            }
            if (!found && word_count < MAX_WORDS)
            {
                strcpy(word_frequency[word_count].word, word);
                word_frequency[word_count].count = 1;
                word_count++;
            }
            pthread_mutex_unlock(&word_frequency_mutex);
            j = 0;
        }
        i++;
    }
    return NULL;
}

int compare_freq(const void *a, const void *b)
{
    return ((WordCount *)b)->count - ((WordCount *)a)->count;
}

void print_top_10_frequent_words()
{
    qsort(word_frequency, word_count, sizeof(WordCount), compare_freq);
    printf("Top 10 Most Frequent Words:\n");
    for (int i = 0; i < 10 && i < word_count; i++)
    {
        printf("%d. %s = %d\n", i + 1, word_frequency[i].word, word_frequency[i].count);
    }
}

void to_lowercase(char *word)
{
    while (*word)
    {
        *word = tolower(*word);
        word++;
    }
}

int is_valid_char(char c)
{
    return isalnum(c);
}

void clean_word(char *word)
{
    int i = 0, j = 0;
    while (word[i])
    {
        if (is_valid_char(word[i]))
        {
            word[j++] = tolower(word[i]);
        }
        i++;
    }
    word[j] = '\0';
}

int count_unique_words_threadsafe()
{
    pthread_mutex_lock(&word_frequency_mutex);
    int count = word_count;
    pthread_mutex_unlock(&word_frequency_mutex);
    return count;
}

void *count_sentences_thread(void *arg)
{
    ThreadContent *data = (ThreadContent *)arg;
    int local_count = 0;
    int last_was_terminator = 0;

    for (int i = data->start; i < data->end; i++)
    {
        char c = data->text[i];
        if (c == '.' || c == '!' || c == '?')
        {
            if (!last_was_terminator)
            {
                local_count++;
                last_was_terminator = 1;
            }
        }
        else
        {
            last_was_terminator = 0;
        }
    }

    pthread_mutex_lock(data->lock);
    *(data->sentence_count) += local_count;
    pthread_mutex_unlock(data->lock);

    return NULL;
}

int count_sentences(const char *text, int num_threads)
{
    clock_t start = clock();
    int sentence_count = 0;
    pthread_t threads[num_threads];
    ThreadContent thread_data[num_threads];
    pthread_mutex_t lock;

    pthread_mutex_init(&lock, NULL);

    int length = strlen(text);
    int chunk_size = length / num_threads;

    for (int i = 0; i < num_threads; i++)
    {
        thread_data[i].text = text;
        thread_data[i].start = i * chunk_size;

        int end = (i == num_threads - 1) ? length : (i + 1) * chunk_size;
        while (end < length && !isspace(text[end]))
            end++;
        thread_data[i].end = end;

        thread_data[i].sentence_count = &sentence_count;
        thread_data[i].lock = &lock;

        pthread_create(&threads[i], NULL, count_sentences_thread, &thread_data[i]);
    }

    for (int i = 0; i < num_threads; i++)
    {
        pthread_join(threads[i], NULL);
    }

    pthread_mutex_destroy(&lock);
    clock_t end = clock();
    printf("Sentence Count Time: %.4f seconds\n", (double)(end - start) / CLOCKS_PER_SEC);
    return sentence_count;
}

void process_url(const char *url, int num_threads, int chunk_size)
{
    printf("----------------------------------------------------\n");
    printf("Processing URL: %s\n", url);
    clock_t overall_start = clock();

    char *content = download_url_content(url);
    if (!content || strlen(content) < 10)
    {
        fprintf(stderr, "Failed to download valid content.\n");
        return;
    }

    int sentence_count = count_sentences(content, num_threads);
    process_text_chunks_with_threads(content, num_threads, chunk_size);
    int unique_word_count = count_unique_words_threadsafe();

    printf("Statistics:\n");
    printf("Sentence Count     : %d\n", sentence_count);
    printf("Unique Word Count  : %d\n", unique_word_count);
    print_top_10_frequent_words();

    clock_t overall_end = clock();
    double total_time = (double)(overall_end - overall_start) / CLOCKS_PER_SEC;
    printf("Total Processing Time: %.4f seconds\n", total_time);

    log_stats_to_csv(url, sentence_count, unique_word_count, total_time);

    printf("----------------------------------------------------\n\n");
    free(content);
    word_count = 0;
}

void log_stats_to_csv(const char *url, int sentence_count, int unique_word_count, double total_time)
{
    FILE *f = fopen("stats_log.csv", "a");
    if (!f)
    {
        perror("CSV log open failed");
        return;
    }

    fprintf(f, "\"%s\",%d,%d,%.4f\n", url, sentence_count, unique_word_count, total_time);
    fclose(f);
}
