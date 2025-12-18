#ifndef WEB_ANALYZER_H
#define WEB_ANALYZER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <curl/curl.h>
#include <pthread.h>
#include <time.h>

#define MAX_WORD_LEN 100
#define MAX_WORDS 100000

typedef struct DownloadedContent
{
    char *memory;
    size_t size;
} DownloadedContent;

typedef struct ThreadContent
{
    const char *text;
    int start;
    int end;
    int *sentence_count;
    pthread_mutex_t *lock;
} ThreadContent;

typedef struct WordCount
{
    char word[MAX_WORD_LEN];
    int count;
} WordCount;

extern WordCount word_frequency[MAX_WORDS];
extern int word_count;
extern pthread_mutex_t word_frequency_mutex;

void process_url_list_from_file(const char *filename, int num_threads, int chunk_size);
void *count_sentences_thread(void *arg);
int count_sentences(const char *text, int num_threads);
void process_url(const char *url, int num_threads, int chunk_size);
size_t WriteCallback(void *contents, size_t size, size_t nmemb, void *userp);
char *download_url_content(const char *url);
int count_unique_words_threadsafe();
void process_text_chunks_with_threads(const char *text, int num_threads, int chunk_size);
void *process_chunk(void *arg);
int compare_freq(const void *a, const void *b);
void print_top_10_frequent_words();
void log_stats_to_csv(const char *url, int sentence_count, int unique_word_count, double total_time);
void to_lowercase(char *word);
int is_valid_char(char c);
void clean_word(char *word);

#endif
