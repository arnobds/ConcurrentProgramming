#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdbool.h>
#include <sys/time.h>

#define HASH_SIZE 10007  
#define MAX_WORD_LENGTH 100
#define MAX_WORKERS 16
#define OUTPUT_FILE "results.txt"

pthread_mutex_t output_lock = PTHREAD_MUTEX_INITIALIZER;

struct HashNode {
    char *word;
    struct HashNode *next;
};

struct WorkerResult {
    int palindrome_count;
    int semordnilap_count;
};

struct {
    struct HashNode *hash_table[HASH_SIZE];
    char **words;
    int total_words;
    int num_workers;
    struct WorkerResult worker_results[MAX_WORKERS];
} shared_data;

unsigned int hash(const char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c;
    }
    return hash % HASH_SIZE;
}

void reverse_string(char *str) {
    int len = strlen(str);
    for (int i = 0; i < len / 2; i++) {
        char temp = str[i];
        str[i] = str[len - 1 - i];
        str[len - 1 - i] = temp;
    }
}

void insert_word(struct HashNode **table, const char *word) {
    unsigned int index = hash(word);
    struct HashNode *new_node = malloc(sizeof(struct HashNode));
    new_node->word = strdup(word);
    new_node->next = table[index];
    table[index] = new_node;
}

int find_word(struct HashNode **table, const char *word) {
    unsigned int index = hash(word);
    struct HashNode *current = table[index];
    while (current) {
        if (strcmp(current->word, word) == 0) {
            return 1;
        }
        current = current->next;
    }
    return 0;
}

void *worker_function(void *arg) {
    int worker_id = *(int*)arg;
    int start = worker_id * (shared_data.total_words / shared_data.num_workers);
    int end = (worker_id == shared_data.num_workers - 1) ? 
              shared_data.total_words : 
              start + (shared_data.total_words / shared_data.num_workers);

    char output_buffer[10000] = {0};
    int output_offset = 0;
    int palindrome_count = 0;
    int semordnilap_count = 0;

    for (int i = start; i < end; i++) {
        char word[MAX_WORD_LENGTH];
        strcpy(word, shared_data.words[i]);

        char reversed_word[MAX_WORD_LENGTH];
        strcpy(reversed_word, word);
        reverse_string(reversed_word);

        if (strcmp(word, reversed_word) == 0) {
            output_offset += sprintf(output_buffer + output_offset, 
                                     " %s\n", word);
            palindrome_count++;
        } 
        else if (find_word(shared_data.hash_table, reversed_word)) {
            output_offset += sprintf(output_buffer + output_offset, 
                                     " %s - %s\n", word, reversed_word);
            semordnilap_count++;
        }
    }

    pthread_mutex_lock(&output_lock);
    FILE *output_file = fopen(OUTPUT_FILE, "a");
    if (output_file) {
        fputs(output_buffer, output_file);
        fclose(output_file);
    }
    pthread_mutex_unlock(&output_lock);

    shared_data.worker_results[worker_id].palindrome_count = palindrome_count;
    shared_data.worker_results[worker_id].semordnilap_count = semordnilap_count;

    return NULL;
}

void free_hash_table() {
    for (int i = 0; i < HASH_SIZE; i++) {
        struct HashNode *current = shared_data.hash_table[i];
        while (current) {
            struct HashNode *temp = current;
            current = current->next;
            free(temp->word);
            free(temp);
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <filename> <num_workers>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *filename = argv[1];
    shared_data.num_workers = atoi(argv[2]);

    if (shared_data.num_workers <= 0 || shared_data.num_workers > MAX_WORKERS) {
        fprintf(stderr, "Number of workers must be between 1 and %d\n", MAX_WORKERS);
        return EXIT_FAILURE;
    }

    FILE *dict_file = fopen(filename, "r");
    if (!dict_file) {
        perror("Error opening file");
        return EXIT_FAILURE;
    }

    char buffer[MAX_WORD_LENGTH];
    shared_data.total_words = 0;
    while (fgets(buffer, sizeof(buffer), dict_file)) {
        shared_data.total_words++;
    }
    rewind(dict_file);

    shared_data.words = malloc(shared_data.total_words * sizeof(char*));
    for (int i = 0; i < shared_data.total_words; i++) {
        shared_data.words[i] = malloc(MAX_WORD_LENGTH);
        fgets(shared_data.words[i], MAX_WORD_LENGTH, dict_file);
        shared_data.words[i][strcspn(shared_data.words[i], "\n")] = 0;
        insert_word(shared_data.hash_table, shared_data.words[i]);
    }
    fclose(dict_file);

    FILE *output_file = fopen(OUTPUT_FILE, "w");
    fclose(output_file);

    struct timeval start_time, end_time;
    gettimeofday(&start_time, NULL);

    pthread_t workers[MAX_WORKERS];
    int worker_ids[MAX_WORKERS];
    for (int i = 0; i < shared_data.num_workers; i++) {
        worker_ids[i] = i;
        pthread_create(&workers[i], NULL, worker_function, &worker_ids[i]);
    }

    for (int i = 0; i < shared_data.num_workers; i++) {
        pthread_join(workers[i], NULL);
    }

    gettimeofday(&end_time, NULL);

    int total_palindromes = 0;
    int total_semordnilaps = 0;
    for (int i = 0; i < shared_data.num_workers; i++) {
        printf("Worker %d: %d palindromes, %d semordnilaps\n", 
               i, 
               shared_data.worker_results[i].palindrome_count,
               shared_data.worker_results[i].semordnilap_count);
        
        total_palindromes += shared_data.worker_results[i].palindrome_count;
        total_semordnilaps += shared_data.worker_results[i].semordnilap_count;
    }

    printf("\nTotal Palindromes: %d\n", total_palindromes);
    printf("Total Semordnilaps: %d\n", total_semordnilaps);

    double execution_time = (end_time.tv_sec - start_time.tv_sec) + 
                            (end_time.tv_usec - start_time.tv_usec) / 1e6;
    printf("Execution Time: %.6f seconds\n", execution_time);

    for (int i = 0; i < shared_data.total_words; i++) {
        free(shared_data.words[i]);
    }
    free(shared_data.words);
    free_hash_table();

    return EXIT_SUCCESS;
}

