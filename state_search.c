#include <stdio.h>
#include <string.h>

#define RECORD_SIZE sizeof(DoorRecord)
#define MAX_PATH_LEN 255
#define MAX_DATE_LEN 10

typedef struct {
    int year, month, day, hour, minute, second;
    int status;
    int code;
} DoorRecord;

int get_record_count(FILE *fp) {
    if (!fp) return -1;

    if (fseek(fp, 0, SEEK_END) != 0) return -1;

    long size = ftell(fp);
    if (size == -1L) return -1;

    if (fseek(fp, 0, SEEK_SET) != 0) return -1;

    if (size == 0 || RECORD_SIZE == 0) return 0;

    return (int)(size / RECORD_SIZE);
}

int read_record(FILE *fp, int index, DoorRecord *record) {
    if (!fp || !record || index < 0) return 0;

    if (fseek(fp, (long)index * RECORD_SIZE, SEEK_SET) != 0) return 0;

    return fread(record, RECORD_SIZE, 1, fp) == 1;
}

FILE *try_open_file(const char *filename) {
    if (!filename) return NULL;

    FILE *fp = fopen(filename, "rb");
    if (fp) return fp;

    char alt_path[MAX_PATH_LEN + 4];

    size_t filename_len = strlen(filename);
    if (filename_len > MAX_PATH_LEN) return NULL;

    strcpy(alt_path, "../");
    strcat(alt_path, filename);

    return fopen(alt_path, "rb");
}

int get_string_length(const char *str) {
    if (!str) return 0;

    int len = 0;
    while (str[len] != '\0') {
        len++;
    }
    return len;
}

int parse_date(const char *date_str, int *day, int *month, int *year) {
    if (!date_str || !day || !month || !year) return 0;

    int len = get_string_length(date_str);
    if (len != MAX_DATE_LEN) return 0;

    if (date_str[2] != '.' || date_str[5] != '.') return 0;

    *day = 0;
    *month = 0;
    *year = 0;

    for (int i = 0; i < 2; i++) {
        if (date_str[i] < '0' || date_str[i] > '9') return 0;
        *day = *day * 10 + (date_str[i] - '0');
    }

    for (int i = 3; i < 5; i++) {
        if (date_str[i] < '0' || date_str[i] > '9') return 0;
        *month = *month * 10 + (date_str[i] - '0');
    }

    for (int i = 6; i < 10; i++) {
        if (date_str[i] < '0' || date_str[i] > '9') return 0;
        *year = *year * 10 + (date_str[i] - '0');
    }

    if (*day < 1 || *day > 31 || *month < 1 || *month > 12 || *year < 1900) {
        return 0;
    }

    return 1;
}

int search_by_date(const char *filename, const char *date_str) {
    if (!filename || !date_str) return -1;

    FILE *fp = try_open_file(filename);
    if (!fp) {
        return -1;
    }

    int search_day, search_month, search_year;
    if (!parse_date(date_str, &search_day, &search_month, &search_year)) {
        fclose(fp);
        return -1;
    }

    int count = get_record_count(fp);
    if (count <= 0) {
        fclose(fp);
        return -1;
    }

    for (int i = 0; i < count; i++) {
        DoorRecord r;
        if (read_record(fp, i, &r)) {
            if (r.day == search_day && r.month == search_month && r.year == search_year) {
                fclose(fp);
                return r.code;
            }
        }
    }

    fclose(fp);
    return -1;
}

int main(void) {
    char path[MAX_PATH_LEN + 1];
    char date[MAX_DATE_LEN + 1];

    if (scanf("%255s", path) != 1) {
        printf("n/a");
        return 1;
    }

    if (scanf("%10s", date) != 1) {
        printf("n/a");
        return 1;
    }

    int code = search_by_date(path, date);
    if (code == -1) {
        printf("n/a");
    } else {
        printf("%d", code);
    }

    return 0;
}