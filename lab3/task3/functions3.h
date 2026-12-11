#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define BYTE_COUNT 256
#define MAX_CODE_LEN 256

typedef enum status {
    SUCCESS = 0, // успех
    ERR_NULL, // указатель нулевой
    ERR_INVALID, // наличие неверных значений
    ERR_OVERFLOW, // переполнение
    ERR_MEMORY, // ошибка выделения памяти
    ERR_FILE_OPEN, // ошибка открытия файла
    ERR_FILE_READ, // ошибка чтения файла
    ERR_HEAP_EMPTY, // куча пуста
    ERR_HEAP_FULL, // куча заполнена
    ERR_INVALID_ARGC // количество аргументов
} status;

// узел дерева Хаффмана
typedef struct Node {
    unsigned char value; // значение байта
    unsigned long long weight; // сумм частота байтов в поддереве
    struct Node *left;
    struct Node *right;
} Node;

// бинарная мин куча из указателей на узлы
typedef struct MinHeap {
    Node **data; // массив указателей на узлы
    size_t size; // текущее кол-во узлов в куче
    size_t capacity;
} MinHeap;

// таблица кодов
typedef struct CodeTable {
    char code[BYTE_COUNT][MAX_CODE_LEN];
} CodeTable;


// вывод ошибок
void print_error(status err) {
    switch (err) {
        case ERR_NULL: printf("Нулевой указатель.\n"); break;
        case ERR_INVALID: printf("Неверные данные.\n"); break;
        case ERR_OVERFLOW: printf("Переполнение.\n"); break;
        case ERR_MEMORY: printf("Ошибка выделения памяти.\n"); break;
        case ERR_FILE_OPEN: printf("Не удалось открыть файл.\n"); break;
        case ERR_FILE_READ: printf("Ошибка чтения файла.\n"); break;
        case ERR_HEAP_EMPTY: printf("Куча пуста.\n"); break;
        case ERR_HEAP_FULL: printf("Куча заполнена.\n"); break;
        case ERR_INVALID_ARGC: printf("Неверное количество аргументов.\n"); break;
        default: printf("Неизвестная ошибка.\n"); break;
    }
}


// проверка пути к файлу
status validate_path(const char *path) {
    if (path == NULL) return ERR_NULL;
    if (path[0] == '\0') return ERR_INVALID;
    return SUCCESS;
}


// подсчёт частоты каждого значения байта в файле
status count_frequencies(const char *path, unsigned long long *freq, unsigned long long *file_size) {
    if (path == NULL || freq == NULL || file_size == NULL) return ERR_NULL;

    for (int i = 0; i < BYTE_COUNT; i++) freq[i] = 0;
    *file_size = 0;

    FILE *file = fopen(path, "rb");
    if (file == NULL) return ERR_FILE_OPEN;

    int c;
    while ((c = fgetc(file)) != EOF) {
        if (*file_size == ULLONG_MAX) {
            fclose(file);
            return ERR_OVERFLOW;
        }
        freq[c]++;
        (*file_size)++;
    }

    if (ferror(file)) {
        fclose(file);
        return ERR_FILE_READ;
    }

    fclose(file);
    return SUCCESS;
}


// создание узла дерева
status create_node(const unsigned char value, const unsigned long long weight, Node *left, Node *right, Node **out_node) {
    if (out_node == NULL) return ERR_NULL;

    Node *node = (Node *)malloc(sizeof(Node));
    if (node == NULL) return ERR_MEMORY;

    node->value = value;
    node->weight = weight;
    node->left = left;
    node->right = right;

    *out_node = node;
    return SUCCESS;
}

// освобождение дерева
void free_tree(Node *root) {
    if (root == NULL) return;
    free_tree(root->left);
    free_tree(root->right);
    free(root);
}


// создание кучи
status heap_init(MinHeap *heap, const size_t capacity) {
    if (heap == NULL) return ERR_NULL;
    if (capacity == 0) return ERR_INVALID;

    heap->data = (Node **)malloc(capacity * sizeof(Node *));
    if (heap->data == NULL) return ERR_MEMORY;

    heap->size = 0;
    heap->capacity = capacity;
    return SUCCESS;
}

// освобождение кучи
void heap_free(MinHeap *heap) {
    if (heap == NULL || heap->data == NULL) return;

    for (size_t i = 0; i < heap->size; i++) {
        free_tree(heap->data[i]);
    }
    free(heap->data);

    heap->data = NULL;
    heap->size = 0;
    heap->capacity = 0;
}

// обмен двух указателей
void swap_nodes(Node **a, Node **b) {
    Node *tmp = *a;
    *a = *b;
    *b = tmp;
}

// добавление узла в кучу
status heap_push(MinHeap *heap, Node *node) {
    if (heap == NULL || node == NULL || heap->data == NULL) return ERR_NULL;
    if (heap->size == heap->capacity) return ERR_HEAP_FULL;

    size_t i = heap->size;
    heap->data[i] = node;
    heap->size++;

    // просеивание вверх
    while (i > 0) {
        size_t parent = (i - 1) / 2;
        if (heap->data[i]->weight < heap->data[parent]->weight) {
            swap_nodes(&heap->data[i], &heap->data[parent]);
            i = parent;
        }
        else break;
    }

    return SUCCESS;
}

// извлечение узла с минимальным весом
status heap_pop(MinHeap *heap, Node **out_node) {
    if (heap == NULL || out_node == NULL || heap->data == NULL) return ERR_NULL;
    if (heap->size == 0) return ERR_HEAP_EMPTY;

    *out_node = heap->data[0]; // минимум
    heap->size--;
    heap->data[0] = heap->data[heap->size]; // переносим последний наверх

    // просеивание вниз
    size_t i = 0;
    while (1) {
        size_t left = 2 * i + 1;
        size_t right = 2 * i + 2;
        size_t smallest = i;

        if (left < heap->size && heap->data[left]->weight < heap->data[smallest]->weight)
            smallest = left;
        if (right < heap->size && heap->data[right]->weight < heap->data[smallest]->weight)
            smallest = right;

        if (smallest == i) break;

        swap_nodes(&heap->data[i], &heap->data[smallest]);
        i = smallest;
    }

    return SUCCESS;
}


// построение дерева Хаффмана по частотам
status build_huffman_tree(const unsigned long long *freq, Node **root) {
    if (freq == NULL || root == NULL) return ERR_NULL;

    *root = NULL;

    MinHeap heap;
    status st = heap_init(&heap, BYTE_COUNT);
    if (st != SUCCESS) return st;

    // для каждого байта создали лист с частотой и положили в кучу
    for (int i = 0; i < BYTE_COUNT; i++) {
        if (freq[i] == 0) continue;

        Node *leaf = NULL;
        st = create_node((unsigned char)i, freq[i], NULL, NULL, &leaf);
        if (st != SUCCESS) {
            heap_free(&heap);
            return st;
        }

        st = heap_push(&heap, leaf);
        if (st != SUCCESS) {
            free(leaf);
            heap_free(&heap);
            return st;
        }
    }

    if (heap.size == 0) {
        heap_free(&heap);
        return SUCCESS;
    }

    // достоем 2 минимальный из кучи и объединяем, кладем обратно, до последнего оставшегося - хаффман
    while (heap.size > 1) {
        Node *first = NULL;
        Node *second = NULL;
        Node *parent = NULL;

        st = heap_pop(&heap, &first);
        if (st != SUCCESS) {
            heap_free(&heap);
            return st;
        }

        st = heap_pop(&heap, &second);
        if (st != SUCCESS) {
            free_tree(first);
            heap_free(&heap);
            return st;
        }

        if (first->weight > ULLONG_MAX - second->weight) {
            free_tree(first);
            free_tree(second);
            heap_free(&heap);
            return ERR_OVERFLOW;
        }

        st = create_node(0, first->weight + second->weight, first, second, &parent);
        if (st != SUCCESS) {
            free_tree(first);
            free_tree(second);
            heap_free(&heap);
            return st;
        }

        st = heap_push(&heap, parent);
        if (st != SUCCESS) {
            free_tree(parent);
            heap_free(&heap);
            return st;
        }
    }

    st = heap_pop(&heap, root);
    heap_free(&heap);
    return st;
}

// обход дерева - лево - 0, право - 1
status build_codes(const Node *node, char *path, const size_t depth, CodeTable *table) {
    if (node == NULL || path == NULL || table == NULL) return ERR_NULL;
    if (depth >= MAX_CODE_LEN) return ERR_OVERFLOW;

    // лист
    if (node->left == NULL && node->right == NULL) {
        if (depth == 0) {
            table->code[node->value][0] = '0';
            table->code[node->value][1] = '\0';
        }
        else {
            memcpy(table->code[node->value], path, depth); // копируем код в таблицу для байта
            table->code[node->value][depth] = '\0';
        }
        return SUCCESS;
    }

    if (node->left == NULL || node->right == NULL) return ERR_INVALID;

    path[depth] = '0';
    status st_left = build_codes(node->left, path, depth + 1, table);
    if (st_left != SUCCESS) return st_left;

    path[depth] = '1';
    status st_right = build_codes(node->right, path, depth + 1, table);
    if (st_right != SUCCESS) return st_right;
}

// формирование таблицы кодов
status generate_codes(const Node *root, CodeTable *table) {
    if (table == NULL) return ERR_NULL;

    for (int i = 0; i < BYTE_COUNT; i++) {
        table->code[i][0] = '\0';
    }

    if (root == NULL) return SUCCESS;

    char path[MAX_CODE_LEN];
    return build_codes(root, path, 0, table);
}


// размер закодированных данных в битах и в байтах - с округлением вверх
status calculate_encoded_size(const unsigned long long *freq, const CodeTable *table, unsigned long long *bits, unsigned long long *bytes) {
    if (freq == NULL || table == NULL || bits == NULL || bytes == NULL) return ERR_NULL;

    unsigned long long sum = 0;

    for (int i = 0; i < BYTE_COUNT; i++) {
        if (freq[i] == 0) continue;

        size_t len = strlen(table->code[i]); // длина кода
        if (len == 0) return ERR_INVALID;

        if (freq[i] > (ULLONG_MAX - sum) / len) return ERR_OVERFLOW;

        sum += freq[i] * len;
    }

    *bits = sum;
    *bytes = sum / 8 + (sum % 8 != 0 ? 1 : 0);
    return SUCCESS;
}

// экономия в процентах 100 * (1 - M / N) - N - исх размер, M - закод в байтах
status calculate_savings(const unsigned long long original_bytes, const unsigned long long encoded_bytes, double *percent) {
    if (percent == NULL) return ERR_NULL;

    if (original_bytes == 0) {
        *percent = 0.0;
        return SUCCESS;
    }

    *percent = 100.0 * (1.0 - (double)encoded_bytes / (double)original_bytes);
    return SUCCESS;
}


// вывод таблицы кодов (байты по возрастанию)
status print_code_table(const unsigned long long *freq, const CodeTable *table) {
    if (freq == NULL || table == NULL) return ERR_NULL;

    printf("Байт   Частота              Код\n");

    int is_empty = 1;
    for (int i = 0; i < BYTE_COUNT; i++) {
        if (freq[i] == 0) continue;
        printf("%-6d %-20llu %s\n", i, freq[i], table->code[i]);
        is_empty = 0;
    }

    if (is_empty) printf("(таблица кодов пуста)\n");

    return SUCCESS;
}

// вывод размеров и экономии
void print_statistics(const unsigned long long original_bytes, const unsigned long long encoded_bits, const unsigned long long encoded_bytes, const double percent) {
    printf("\n");
    printf("Размер исходного файла: %llu байт\n", original_bytes);
    printf("Размер закодированных данных: %llu бит\n", encoded_bits);
    printf("Размер закодированных данных: %llu байт\n", encoded_bytes);
    printf("Экономия: %.2f%%\n", percent);
}
