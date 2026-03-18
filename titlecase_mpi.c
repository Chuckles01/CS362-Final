#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_WORD_LEN 128
#define HASH_SIZE 20011
#define TAG_WORK 1
#define TAG_RESULT_COUNT 2
#define TAG_RESULT_DATA 3
#define TAG_STOP 4

typedef struct Node {
    char *word;
    int count;
    struct Node *next;
} Node;

static Node *hash_table[HASH_SIZE];

/* ---------------- Hash map utilities ---------------- */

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

int count_total_unique_words() {
    int total = 0;
    for (int i = 0; i < HASH_SIZE; i++) {
        Node *curr = hash_table[i];
        while (curr) {
            total++;
            curr = curr->next;
        }
    }
    return total;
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

/* ---------------- Word classification ---------------- */

int is_all_caps(const char *word) {
    int has_alpha = 0;
    for (int i = 0; word[i]; i++) {
        if (isalpha((unsigned char)word[i])) {
            has_alpha = 1;
            if (!isupper((unsigned char)word[i])) {
                return 0;
            }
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

    if (is_all_caps(word)) return 0;  // exclude acronyms
    return 1;
}

/* ---------------- Text cleaning ---------------- */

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

/* ---------------- Core processing ---------------- */

void process_text_chunk(const char *text) {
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

/* ---------------- File reading ---------------- */

char *read_entire_file(const char *filename, long *out_size) {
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
    *out_size = (long)read_bytes;
    return buffer;
}

/* ---------------- Result packing ---------------- */

char *serialize_results(int *out_size) {
    int capacity = 1024;
    int used = 0;
    char *data = (char *)malloc(capacity);
    if (!data) return NULL;
    data[0] = '\0';

    for (int i = 0; i < HASH_SIZE; i++) {
        Node *curr = hash_table[i];
        while (curr) {
            char line[256];
            int line_len = snprintf(line, sizeof(line), "%s\t%d\n", curr->word, curr->count);

            if (used + line_len + 1 > capacity) {
                while (used + line_len + 1 > capacity) capacity *= 2;
                data = (char *)realloc(data, capacity);
            }

            memcpy(data + used, line, line_len);
            used += line_len;
            data[used] = '\0';

            curr = curr->next;
        }
    }

    *out_size = used;
    return data;
}

void deserialize_and_merge_results(const char *data) {
    char *copy = strdup(data);
    char *line = strtok(copy, "\n");

    while (line) {
        char word[MAX_WORD_LEN];
        int count;
        if (sscanf(line, "%127[^\t]\t%d", word, &count) == 2) {
            add_word_count(word, count);
        }
        line = strtok(NULL, "\n");
    }

    free(copy);
}

/* ---------------- Optional result printing ---------------- */

void print_results_sorted_like_hash() {
    for (int i = 0; i < HASH_SIZE; i++) {
        Node *curr = hash_table[i];
        while (curr) {
            printf("%s: %d\n", curr->word, curr->count);
            curr = curr->next;
        }
    }
}

/* ---------------- Main ---------------- */

int main(int argc, char *argv[]) {
    int rank, size;
    double start_time, end_time;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (argc < 2) {
        if (rank == 0) {
            fprintf(stderr, "Usage: mpirun -np <p> ./titlecase_mpi <inputfile> [print]\n");
        }
        MPI_Finalize();
        return 1;
    }

    int print_results = (argc >= 3 && strcmp(argv[2], "print") == 0);

    start_time = MPI_Wtime();

    if (rank == 0) {
        long text_size;
        char *text = read_entire_file(argv[1], &text_size);
        if (!text) {
            MPI_Abort(MPI_COMM_WORLD, 1);
        }

        if (size == 1) {
            /* sequential fallback if user accidentally runs MPI with 1 process */
            process_text_chunk(text);
        } else {
            int workers = size - 1;
            long chunk_size = text_size / workers;

            for (int w = 1; w <= workers; w++) {
                long start = (w - 1) * chunk_size;
                long end = (w == workers) ? text_size : w * chunk_size;

                while (start > 0 && isalpha((unsigned char)text[start])) start--;
                while (end < text_size && isalpha((unsigned char)text[end])) end++;

                int send_size = (int)(end - start);
                MPI_Send(&send_size, 1, MPI_INT, w, TAG_WORK, MPI_COMM_WORLD);
                MPI_Send(text + start, send_size, MPI_CHAR, w, TAG_WORK, MPI_COMM_WORLD);
            }

            for (int w = 1; w <= workers; w++) {
                int result_size;
                MPI_Recv(&result_size, 1, MPI_INT, w, TAG_RESULT_COUNT, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

                char *result_data = (char *)malloc(result_size + 1);
                MPI_Recv(result_data, result_size, MPI_CHAR, w, TAG_RESULT_DATA, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                result_data[result_size] = '\0';

                deserialize_and_merge_results(result_data);
                free(result_data);
            }
        }

        end_time = MPI_Wtime();

        if (print_results) {
            print_results_sorted_like_hash();
        }

        printf("Execution time: %.6f seconds\n", end_time - start_time);

        free(text);
        free_hash_table();
    } else {
        int recv_size;
        MPI_Recv(&recv_size, 1, MPI_INT, 0, TAG_WORK, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        char *chunk = (char *)malloc(recv_size + 1);
        MPI_Recv(chunk, recv_size, MPI_CHAR, 0, TAG_WORK, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        chunk[recv_size] = '\0';

        process_text_chunk(chunk);

        int result_size;
        char *result_data = serialize_results(&result_size);

        MPI_Send(&result_size, 1, MPI_INT, 0, TAG_RESULT_COUNT, MPI_COMM_WORLD);
        MPI_Send(result_data, result_size, MPI_CHAR, 0, TAG_RESULT_DATA, MPI_COMM_WORLD);

        free(chunk);
        free(result_data);
        free_hash_table();
    }

    MPI_Finalize();
    return 0;
}
