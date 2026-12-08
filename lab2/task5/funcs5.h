#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <limits.h>
#include <stdlib.h>

#define CAPACITY 256

typedef enum status{
    SUCCESS = 0, // успех
    ERR_NULL, // указатель нулевой
    ERR_INVALID, // наличие неверных значений
    ERR_INVALID_FLAG, // проверка флага
    ERR_OVERFLOW, // переполнение
    ERR_INVALID_BASE, // проверка основания сс
    ERR_MEMORY // ошибка выделения памяти
} status;

typedef struct Output {
    FILE *file;
    char *buffer;
    int written;
    int capacity;
} Output;

// вывод ошибок
void print_error(status err) {
    switch (err) {
        case ERR_NULL: printf("Нулевой указатель.\n"); break;
        case ERR_INVALID_FLAG: printf("Неверный флаг.\n"); break;
        case ERR_INVALID: printf("Неверные данные.\n"); break;
        case ERR_OVERFLOW: printf("Переполнение массива.\n"); break;
        case ERR_INVALID_BASE: printf("Неверное основание системы счисления.\n"); break;
        case ERR_MEMORY: printf("Ошибка выделения памяти.\n"); break;            
        default: printf("Неизвестная ошибка.\n"); break;
    }
}

// запись 1 символа
status write_char(Output *buf, char c) {
    if (buf == NULL) return ERR_NULL;

    if (buf->file != NULL) {
        if (fputc(c, buf->file) == EOF) return ERR_INVALID;
        buf->written++;
        return SUCCESS;
    }
    else if (buf->buffer != NULL) {
        if (buf->written >= buf->capacity) return ERR_OVERFLOW;
        buf->buffer[buf->written] = c;
        buf->written++;
        return SUCCESS;
    }

    return ERR_NULL;
}

// запись строки
status write_string(Output *buf, const char *str) {
    if (buf == NULL || str == NULL) return ERR_NULL;

    while (*str != '\0') {
        status st = write_char(buf, *str);
        if (st != SUCCESS) return st;
        str++;
    }
    
    return SUCCESS;
}

// добавляет \0 в буфер
status fin_output(Output *buf) {
    if (buf == NULL) return ERR_NULL;

    if (buf->buffer != NULL) {
        if (buf->written >= buf->capacity) return ERR_OVERFLOW;
        buf->buffer[buf->written] = '\0';
    }

    return SUCCESS;
}

// стандартные флаги
status standard_flags(Output *buf, const char **format_ptr, va_list args) {
    if (buf == NULL || format_ptr == NULL || *format_ptr == NULL) return ERR_NULL;

    const char *p = *format_ptr;
    char fmt[CAPACITY]; // строка формата
    char out[CAPACITY]; // итог
    int pos = 0, len_mod = 0, n = -1; // len_mod - модификатор длины

    fmt[pos++] = '%';

    // флаги
    while (*p && strchr("-+0 #", *p)) {
        if (pos >= CAPACITY - 1) return ERR_OVERFLOW;
        fmt[pos++] = *p++;
    }

    // ширина
    if (*p == '*') {
        int w = va_arg(args, int);
        n = snprintf(fmt + pos, CAPACITY - pos, "%d", w);
        if (n < 0 || n >= CAPACITY - pos) return ERR_OVERFLOW;
        pos += n;
        p++;
    }
    else {
        while (*p >= '0' && *p <= '9') {
            if (pos >= CAPACITY - 1) return ERR_OVERFLOW;
            fmt[pos++] = *p++;
        }
    }

    // точность
    if (*p == '.') {
        if (pos >= CAPACITY - 1) return ERR_OVERFLOW;
        fmt[pos++] = *p++;
        if (*p == '*') {
            int pr = va_arg(args, int);
            n = snprintf(fmt + pos, CAPACITY - pos, "%d", pr);
            if (n < 0 || n >= CAPACITY - pos) return ERR_OVERFLOW;
            pos += n;
            p++;
        }
        else {
            while (*p >= '0' && *p <= '9') {
                if (pos >= CAPACITY - 1) return ERR_OVERFLOW;
                fmt[pos++] = *p++;
            }
        }
    }

    // модификатор длины
    if (*p == 'h') { 
        if (pos >= CAPACITY - 1) return ERR_OVERFLOW;
        fmt[pos++] = *p++;
        if (*p == 'h') {
            if (pos >= CAPACITY - 1) return ERR_OVERFLOW;
            fmt[pos++] = *p++;
            len_mod = 1;
        }
        else len_mod = 2;
    } 
    else if (*p == 'l') {
        if (pos >= CAPACITY - 1) return ERR_OVERFLOW;
        fmt[pos++] = *p++;
        if (*p == 'l') {
            if (pos >= CAPACITY - 1) return ERR_OVERFLOW;
            fmt[pos++] = *p++;
            len_mod = 4;
        } 
        else len_mod = 3;
    } 
    else if (*p == 'L') {
        if (pos >= CAPACITY - 1) return ERR_OVERFLOW;
        fmt[pos++] = *p++;
        len_mod = 5;
    }

    // спецификатор
    if (!*p) return ERR_INVALID_FLAG;
    char spec = *p;
    if (pos >= CAPACITY - 1) return ERR_OVERFLOW;
    fmt[pos++] = spec;
    p++;
    fmt[pos] = '\0';

    // форматирование
    if (spec == 'd' || spec == 'i') {
        if (len_mod == 4) n = snprintf(out, CAPACITY, fmt, va_arg(args, long long));
        else if (len_mod == 3) n = snprintf(out, CAPACITY, fmt, va_arg(args, long));
        else if (len_mod == 1) n = snprintf(out, CAPACITY, fmt, (signed char)va_arg(args, int));
        else if (len_mod == 2) n = snprintf(out, CAPACITY, fmt, (short)va_arg(args, int));
        else n = snprintf(out, CAPACITY, fmt, va_arg(args, int));
    } 
    else if (strchr("uxXo", spec)) {
        if (len_mod == 4) n = snprintf(out, CAPACITY, fmt, va_arg(args, unsigned long long));
        else if (len_mod == 3) n = snprintf(out, CAPACITY, fmt, va_arg(args, unsigned long));
        else if (len_mod == 1) n = snprintf(out, CAPACITY, fmt, (unsigned char)va_arg(args, int));
        else if (len_mod == 2) n = snprintf(out, CAPACITY, fmt, (unsigned short)va_arg(args, int));
        else n = snprintf(out, CAPACITY, fmt, va_arg(args, unsigned int));
    } 
    else if (strchr("feEgGaA", spec)) {
        if (len_mod == 5) n = snprintf(out, CAPACITY, fmt, va_arg(args, long double));
        else n = snprintf(out, CAPACITY, fmt, va_arg(args, double));
    } 
    else if (spec == 'c') {
        n = snprintf(out, CAPACITY, fmt, va_arg(args, int));
    } 
    else if (spec == 's') {
        n = snprintf(out, CAPACITY, fmt, va_arg(args, char *));
    } 
    else if (spec == 'p') {
        n = snprintf(out, CAPACITY, fmt, va_arg(args, void *));
    }
    else return ERR_INVALID_FLAG;

    if (n < 0 || n >= CAPACITY) return ERR_OVERFLOW;

    *format_ptr = p;
    
    return write_string(buf, out);
}


// перевод в 10 сс
status to_base_ten (const char *str, int base, unsigned long long *res, int uppercase) {
    if (str == NULL || res == NULL) return ERR_NULL;
    if (base < 2 || base > 36) return ERR_INVALID_BASE;

    *res = 0;

    for (int i = 0; str[i] != '\0'; i++) {
        char ch = str[i];
        int value = 0;

        if (ch >= '0' && ch <= '9') value = ch - '0';
        else if (uppercase){
            if (ch >= 'A' && ch <= 'Z') value = ch - 'A' + 10;
            else return ERR_INVALID;
        }
        else {
            if (ch >= 'a' && ch <= 'z') value = ch - 'a' + 10;
            else return ERR_INVALID;
        }

        if (value >= base) return ERR_INVALID;

        if (*res > (ULLONG_MAX - value) / base) return ERR_OVERFLOW;

        *res = (*res * base) + value; // схема Горнера
    }

    return SUCCESS;
}

// перевод в другую сс
status to_other_base(long long value, char *str_res, int base, int max_len, int uppercase){
    if (str_res == NULL || max_len <= 0) return ERR_NULL;
    if (base < 2 || base > 36) return ERR_INVALID_BASE;
    if (value < 0) return ERR_INVALID;

    if (value == 0) {
        str_res[0] = '0';
        str_res[1] = '\0';
        return SUCCESS;
    }

    char temp[65];
    int index = 0;

    while (value > 0) {
        if (index >= 64) return ERR_OVERFLOW;
        int num = value % base;

        if (num < 10) temp[index] = '0' + num;
        else temp[index] = (uppercase ? 'A' : 'a') + (num - 10); // тк от 10 идут буквы, а мы к а прибавляем чтобы получить букву

        index++;
        value = value / base;
    }
    temp[index] = '\0'; // конец числа

    if (index + 1 > max_len) // проверка что все влезет в итоговый массив и +1 на \0
        return ERR_OVERFLOW;

    int pos = 0;
    for (int i = index-1; i >= 0; i--){ // переворачиваем
        str_res[pos] = temp[i];
        pos++;
    }

    str_res[pos] = '\0';
    
    return SUCCESS;   
}


status flag_Ro(Output *buf, int num) {
    if (buf == NULL) return ERR_NULL;
    if (num <= 0 || num > 3999) return ERR_INVALID;

    const int values[] = { 1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1};
    const char *symbols[] = {"M", "CM", "D", "CD", "C", "XC", "L", "XL", "X", "IX", "V", "IV", "I"};
    const int table_size = 13;

    for (int i = 0; i < table_size; i++) {
        while (num >= values[i]) {
            status st = write_string(buf, symbols[i]);
            if (st != SUCCESS) return st;
            num -= values[i];
        }
    }

    return SUCCESS;
}

status flag_Zr(Output *buf, unsigned int num) {
    if (buf == NULL) return ERR_NULL;

    if (num == 0) return write_char(buf, '0');

    unsigned long long fib[50]; // массив для чисел фибоначчи
    fib[0] = 1;
    fib[1] = 2;
    int count = 2; // сколько уже нашли

    while (1) {
        if (count >= 50) return ERR_OVERFLOW;
        unsigned long long next = fib[count - 1] + fib[count - 2];
        if (next > num) break;
        fib[count] = next;
        count++;
    }

    char coeffs[50];
    unsigned int temp = num;

    // от большого к маленькому
    for (int i = count - 1; i >= 0; i--) {
        if (temp >= fib[i]) {
            coeffs[i] = '1';
            temp -= fib[i];
        }
        else coeffs[i] = '0';
    }

    for (int i = 0; i < count; i++) {
        status st = write_char(buf, coeffs[i]);
        if (st != SUCCESS) return st;
    }

    status st = write_char(buf, '1'); // конец записи
    if (st != SUCCESS) return st;

    return SUCCESS;
}

status flag_Cv(Output *buf, int num, int base) {
    if (buf == NULL) return ERR_NULL;
    if (base < 2 || base > 36) return ERR_INVALID_BASE;

    char temp[CAPACITY];
    status st = to_other_base((long long)num, temp, base, CAPACITY, 0);
    if (st != SUCCESS) return st;

    return write_string(buf, temp);
}

status flag_CV(Output *buf, int num, int base) {
    if (buf == NULL) return ERR_NULL;
    if (base < 2 || base > 36) return ERR_INVALID_BASE;

    char temp[CAPACITY];
    status st = to_other_base((long long)num, temp, base, CAPACITY, 1);
    if (st != SUCCESS) return st;

    return write_string(buf, temp);
}

status flag_to(Output *buf, const char *str, int base) {
    if (buf == NULL || str == NULL) return ERR_NULL;
    if (base < 2 || base > 36) return ERR_INVALID_BASE;
    if (str[0] == '\0') return ERR_INVALID;

    unsigned long long result;
    status st = to_base_ten(str, base, &result, 0);
    if (st != SUCCESS) return st;

    char temp[CAPACITY];
    int len = snprintf(temp, CAPACITY, "%llu", result);
    if (len < 0 || len >= CAPACITY) return ERR_OVERFLOW;

    return write_string(buf, temp);
}

status flag_TO(Output *buf, const char *str, int base) {
    if (buf == NULL || str == NULL) return ERR_NULL;
    if (base < 2 || base > 36) return ERR_INVALID_BASE;
    if (str[0] == '\0') return ERR_INVALID;

    unsigned long long result;
    status st = to_base_ten(str, base, &result, 1);
    if (st != SUCCESS) return st;

    char temp[CAPACITY];
    int len = snprintf(temp, CAPACITY, "%llu", result);
    if (len < 0 || len >= CAPACITY) return ERR_OVERFLOW;

    return write_string(buf, temp);
}

status flag_mi(Output *buf, int num) {
    if (buf == NULL) return ERR_NULL;

    unsigned char *bytes = (unsigned char *)&num; // берем по байтам

    for (int i = 0; i < sizeof(int); i++) {
        for (int j = 7; j >= 0; j--) {
            char bit = ((bytes[i] >> j) & 1) ? '1' : '0';
            
            status st = write_char(buf, bit);
            if (st != SUCCESS) return st;
        }

        if (i < sizeof(int) - 1) {
            status st = write_char(buf, ' ');
            if (st != SUCCESS) return st;
        }
    }

    return SUCCESS;
}

status flag_mu(Output *buf, unsigned int num) {
    if (buf == NULL) return ERR_NULL;

    unsigned char *bytes = (unsigned char *)&num;

    for (int i = 0; i < sizeof(unsigned int); i++) {
        for (int j = 7; j >= 0; j--) {
            char bit = ((bytes[i] >> j) & 1) ? '1' : '0';
            
            status st = write_char(buf, bit);
            if (st != SUCCESS) return st;
        }

        if (i < sizeof(unsigned int) - 1) {
            status st = write_char(buf, ' ');
            if (st != SUCCESS) return st;
        }
    }

    return SUCCESS;
}

status flag_md(Output *buf, double num) {
    if (buf == NULL) return ERR_NULL;

    unsigned char *bytes = (unsigned char *)&num;

    for (int i = 0; i < sizeof(double); i++) {
        for (int j = 7; j >= 0; j--) {
            char bit = ((bytes[i] >> j) & 1) ? '1' : '0';
            
            status st = write_char(buf, bit);
            if (st != SUCCESS) return st;
        }

        if (i < sizeof(double) - 1) {
            status st = write_char(buf, ' ');
            if (st != SUCCESS) return st;
        }
    }

    return SUCCESS;
}

// float нельзя передать в функцию с переменным числом аргументов
status flag_mf(Output *buf, double num) {
    if (buf == NULL) return ERR_NULL;

    float f_num = (float)num; 
    unsigned char *bytes = (unsigned char *)&f_num;

    for (int i = 0; i < sizeof(float); i++) {
        for (int j = 7; j >= 0; j--) {
            char bit = ((bytes[i] >> j) & 1) ? '1' : '0';
            
            status st = write_char(buf, bit);
            if (st != SUCCESS) return st;
        }

        if (i < sizeof(float) - 1) {
            status st = write_char(buf, ' ');
            if (st != SUCCESS) return st;
        }
    }

    return SUCCESS;
}


status parse_format(Output *buf, const char *format, va_list args) {
    if (buf == NULL || format == NULL) return ERR_NULL;

    const char *custom_flags[] = { "Ro", "Zr", "Cv", "CV", "to", "TO", "mi", "mu", "md", "mf"};
    int flags_count = 10;

    while (*format != '\0') {
        if (*format != '%') {
            status st = write_char(buf, *format);
            if (st != SUCCESS) return st;
            format++;
            continue;
        }

        format++;
        if (*format == '%') {
            status st = write_char(buf, '%');
            if (st != SUCCESS) return st;
            format++;
            continue;
        }

        if (*format == '\0') return ERR_INVALID_FLAG;

        status st = SUCCESS;
        int found = 0; // нашли прикольный флаг

        for (int i = 0; i < flags_count; i++) {
            if (strncmp(format, custom_flags[i], 2) == 0) {
                
                switch (i) {
                    case 0: {
                        int n = va_arg(args, int);
                        st = flag_Ro(buf, n);
                        break;
                    }
                    case 1: {
                        unsigned int n = va_arg(args, unsigned int);
                        st = flag_Zr(buf, n);
                        break;
                    }
                    case 2: {
                        int n = va_arg(args, int);
                        int b = va_arg(args, int);
                        st = flag_Cv(buf, n, b);
                        break;
                    }
                    case 3: {
                        int n = va_arg(args, int);
                        int b = va_arg(args, int);
                        st = flag_CV(buf, n, b);
                        break;
                    }
                    case 4: {
                        char *s = va_arg(args, char*);
                        int b = va_arg(args, int);
                        st = flag_to(buf, s, b);
                        break;
                    }
                    case 5: {
                        char *s = va_arg(args, char*);
                        int b = va_arg(args, int);
                        st = flag_TO(buf, s, b);
                        break;
                    }
                    case 6: {
                        int n = va_arg(args, int);
                        st = flag_mi(buf, n);
                        break;
                    }
                    case 7: {
                        unsigned int n = va_arg(args, unsigned int);
                        st = flag_mu(buf, n);
                        break;
                    }
                    case 8: {
                        double n = va_arg(args, double);
                        st = flag_md(buf, n);
                        break;
                    }
                    case 9: {
                        double n = va_arg(args, double);
                        st = flag_mf(buf, n);
                        break;
                    }
                }
                
                format += 2;
                found = 1;
                break;
            }
        }

        if (!found) st = standard_flags(buf, &format, args);

        if (st != SUCCESS) return st;
    }

    return SUCCESS;
}


// функции
status overfprintf(FILE *stream, const char *format, ...) {
    if (stream == NULL || format == NULL) return ERR_NULL;

    Output buf;
    buf.file = stream;
    buf.buffer = NULL;
    buf.written = 0;
    buf.capacity = CAPACITY;

    va_list args;
    va_start(args, format);

    status st = parse_format(&buf, format, args);

    va_end(args);

    return st;
}

status oversprintf(char *buffer, const char *format, ...) {
    if (buffer == NULL || format == NULL) return ERR_NULL;

    Output buf;
    buf.file = NULL;
    buf.buffer = buffer;
    buf.written = 0;
    buf.capacity = CAPACITY;

    va_list args;
    va_start(args, format);

    status st = parse_format(&buf, format, args);

    va_end(args);

    if (st == SUCCESS) {
        status fin_st = fin_output(&buf);
        if (fin_st != SUCCESS) {
            buffer[0] = '\0';
            return fin_st;
        }
    } 
    else buffer[0] = '\0';

    return st;
}
