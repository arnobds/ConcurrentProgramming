#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <omp.h>

#define HASH_SIZE 10007
#define MAX_WORD_LENGTH 100
#define OUTPUT_FILE "Palindromes.txt"

struct HashNode {
    char *word;
    struct HashNode *next;
};

struct HashNode *hash_table[HASH_SIZE];
char **words;
int total_words;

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
    for (int i = 0; i < len/2; i++) {
        char temp = str[i];
        str[i] = str[len-1-i];
        str[len-1-i] = temp;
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

void free_hash_table() {
    for (int i = 0; i < HASH_SIZE; i++) {
        struct HashNode *current = hash_table[i];
        while (current) {
            struct HashNode *temp = current;
            current = current->next;
            free(temp->word);
            free(temp);
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: %s <dictionary_file> <num_threads>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *filename = argv[1];
    int num_threads = atoi(argv[2]);
    omp_set_num_threads(num_threads);
    
    FILE *dict_file = fopen(filename, "r");
    if (!dict_file) {
        printf("Error opening dictionary file\n");
        return EXIT_FAILURE;
    }

    char buffer[MAX_WORD_LENGTH];
    total_words = 0;
    while (fgets(buffer, sizeof(buffer), dict_file)) {
        total_words++;
    }
    rewind(dict_file);

    words = malloc(total_words * sizeof(char*));
    for (int i = 0; i < total_words; i++) {
        words[i] = malloc(MAX_WORD_LENGTH);
        fgets(words[i], MAX_WORD_LENGTH, dict_file);
        words[i][strcspn(words[i], "\n")] = 0;  // Remove newline
        insert_word(hash_table, words[i]);
    }
    fclose(dict_file);

    FILE *output_file = fopen(OUTPUT_FILE, "w");
    fclose(output_file);

    int total_palindromes = 0;
    int total_semordnilaps = 0;

    double start_time = omp_get_wtime();

    #pragma omp parallel reduction(+:total_palindromes,total_semordnilaps)
    {
        char output_buffer[10000] = {0};
        int output_offset = 0;
        int local_palindromes = 0;
        int local_semordnilaps = 0;

        #pragma omp for schedule(dynamic)
        for (int i = 0; i < total_words; i++) {
            char word[MAX_WORD_LENGTH];
            strcpy(word, words[i]);

            char reversed_word[MAX_WORD_LENGTH];
            strcpy(reversed_word, word);
            reverse_string(reversed_word);

            if (strcmp(word, reversed_word) == 0) {
                output_offset += sprintf(output_buffer + output_offset, 
                                      " %s\n", word);
                local_palindromes++;
            } 
            else if (find_word(hash_table, reversed_word)) {
                output_offset += sprintf(output_buffer + output_offset, 
                                      " %s - %s\n", word, reversed_word);
                local_semordnilaps++;
            }

            if (output_offset > 9000) {
                #pragma omp critical
                {
                    FILE *output_file = fopen(OUTPUT_FILE, "a");
                    if (output_file) {
                        fputs(output_buffer, output_file);
                        fclose(output_file);
                    }
                }
                output_offset = 0;
                memset(output_buffer, 0, sizeof(output_buffer));
            }
        }

        if (output_offset > 0) {
            #pragma omp critical
            {
                FILE *output_file = fopen(OUTPUT_FILE, "a");
                if (output_file) {
                    fputs(output_buffer, output_file);
                    fclose(output_file);
                }
            }
        }

        total_palindromes += local_palindromes;
        total_semordnilaps += local_semordnilaps;

        #pragma omp barrier
        #pragma omp single
        {
            printf("Thread %d: Total threads used = %d\n", 
                   omp_get_thread_num(), omp_get_num_threads());
        }
    }

    double end_time = omp_get_wtime();
    printf("Parallel Execution Time: %f seconds\n", end_time - start_time);

    printf("\nTotal Palindromes: %d\n", total_palindromes);
    printf("Total Semordnilaps: %d\n", total_semordnilaps);

    for (int i = 0; i < total_words; i++) {
        free(words[i]);
    }
    free(words);
    free_hash_table();

    return EXIT_SUCCESS;
}