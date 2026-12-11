#include "functions3.h"

int main(int argc, char *argv[]) {
    if (argc != 2) {
        print_error(ERR_INVALID_ARGC);
        printf("Использование: %s <путь к файлу>\n", argv[0]);
        return 1;
    }

    status status_path = validate_path(argv[1]);
    if (status_path != SUCCESS) {
        print_error(status_path);
        return 1;
    }

    // подсчёт частот
    unsigned long long freq[BYTE_COUNT];
    unsigned long long file_size = 0;

    status status_freq = count_frequencies(argv[1], freq, &file_size);
    if (status_freq != SUCCESS) {
        print_error(status_freq);
        return 1;
    }

    // построение дерева
    Node *root = NULL;
    status status_tree = build_huffman_tree(freq, &root);
    if (status_tree != SUCCESS) {
        print_error(status_tree);
        return 1;
    }

    // построение кодов
    CodeTable table;
    status status_codes = generate_codes(root, &table);
    free_tree(root);
    root = NULL;
    if (status_codes != SUCCESS) {
        print_error(status_codes);
        return 1;
    }

    // размеры
    unsigned long long encoded_bits = 0;
    unsigned long long encoded_bytes = 0;
    status status_size = calculate_encoded_size(freq, &table, &encoded_bits, &encoded_bytes);
    if (status_size != SUCCESS) {
        print_error(status_size);
        return 1;
    }

    // экономия
    double percent = 0.0;
    status status_savings = calculate_savings(file_size, encoded_bytes, &percent);
    if (status_savings != SUCCESS) {
        print_error(status_savings);
        return 1;
    }

    // вывод
    status status_print = print_code_table(freq, &table);
    if (status_print != SUCCESS) {
        print_error(status_print);
        return 1;
    }
    print_statistics(file_size, encoded_bits, encoded_bytes, percent);

    return 0;
}
