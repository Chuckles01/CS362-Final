#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_WORD_LEN 128
#define HASH_SIZE 20011

typedef struct Node {
    char *word;
    int count;
    struct Node *next;
} Node;

static Node *hash_table[HASH_SIZE];

unsigned int hash_word(const char *s) {
    unsigned int h = 5381;
    while (*s) {
        h = ((h << 5) + h) + (unsigned char)(*s);
        s++;
    }
    return h % HASH_SIZE;
}

void add_word_count(const char *word, int amount) {
    unsigned int h = hash_word(word);
    Node *curr = hash_table[h];

    while (curr) {
        if (strcmp(curr->word, word) == 0) {
            curr->count += amount;
            return;
        }
        curr = curr->next;
    }

    Node *new_node = (Node *)malloc(sizeof(Node));
    new_node->word = strdup(word);
    new_node->count = amount;
    new_node->next = hash_table[h];
    hash_table[h] = new_node;
}

void free_hash_table() {
    for (int i = 0; i < HASH_SIZE; i++) {
        Node *curr = hash_table[i];
        while (curr) {
            Node *tmp = curr;
            curr = curr->next;
            free(tmp->word);
            free(tmp);
        }
        hash_table[i] = NULL;
    }
}

int is_all_caps(const char *word) {
    int has_alpha = 0;
    for (int i = 0; word[i]; i++) {
        if (isalpha((unsigned char)word[i])) {
            has_alpha = 1;
            if (!isupper((unsigned char)word[i])) return 0;
        }
    }
    return has_alpha;
}

int is_title_case_word(const char *word) {
    int len = strlen(word);
    if (len == 0) return 0;
    if (!isupper((unsigned char)word[0])) return 0;

    for (int i = 1; i < len; i++) {
        if (isalpha((unsigned char)word[i]) &&
            !islower((unsigned char)word[i])) {
            return 0;
        }
    }

    if (is_all_caps(word)) return 0;
    return 1;
}

void normalize_word(char *word) {
    int len = strlen(word);

    while (len > 0 && !isalpha((unsigned char)word[len - 1])) {
        word[len - 1] = '\0';
        len--;
    }

    int start = 0;
    while (word[start] && !isalpha((unsigned char)word[start])) {
        start++;
    }

    if (start > 0) {
        memmove(word, word + start, strlen(word + start) + 1);
    }
}

void process_text(const char *text) {
    char buffer[MAX_WORD_LEN];
    int idx = 0;

    for (int i = 0;; i++) {
        char c = text[i];

        if (isalpha((unsigned char)c) || c == '\'' || c == '-') {
            if (idx < MAX_WORD_LEN - 1) {
                buffer[idx++] = c;
            }
        } else {
            if (idx > 0) {
                buffer[idx] = '\0';
                normalize_word(buffer);

                if (strlen(buffer) > 0 && is_title_case_word(buffer)) {
                    add_word_count(buffer, 1);
                }
                idx = 0;
            }

            if (c == '\0') break;
        }
    }
}

char *read_entire_file(const char *filename) {
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        perror("Error opening file");
        return NULL;
    }

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);

    char *buffer = (char *)malloc(size + 1);
    if (!buffer) {
        fclose(fp);
        return NULL;
    }

    size_t read_bytes = fread(buffer, 1, size, fp);
    buffer[read_bytes] = '\0';

    fclose(fp);
    return buffer;
}

void print_results() {
    for (int i = 0; i < HASH_SIZE; i++) {
        Node *curr = hash_table[i];
        while (curr) {
            printf("%s: %d\n", curr->word, curr->count);
            curr = curr->next;
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: ./titlecase_seq <inputfile> [print]\n");
        return 1;
    }

    int print_output = (argc >= 3 && strcmp(argv[2], "print") == 0);

    char *text = read_entire_file(argv[1]);
    if (!text) return 1;

    double start = 0.0, end = 0.0;
    start = (double)clock() / CLOCKS_PER_SEC;

    process_text(text);

    end = (double)clock() / CLOCKS_PER_SEC;

    if (print_output) {
        print_results();
    }

    printf("Execution time: %.6f seconds\n", end - start);

    free(text);
    free_hash_table();
    return 0;
}
