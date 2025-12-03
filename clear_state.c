#include <stdio.h>
#include <stdlib.h>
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

int compare_dates(int day1, int month1, int year1, int day2, int month2, int year2) {
    if (year1 != year2) return year1 - year2;
    if (month1 != month2) return month1 - month2;
    return day1 - day2;
}

int is_date_in_range(const DoorRecord *record, int start_day, int start_month, int start_year, int end_day,
                     int end_month, int end_year) {
    if (!record) return 0;

    int cmp_start =
        compare_dates(record->day, record->month, record->year, start_day, start_month, start_year);
    int cmp_end = compare_dates(record->day, record->month, record->year, end_day, end_month, end_year);
    return cmp_start >= 0 && cmp_end <= 0;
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

FILE *try_open_file_read(const char *filename) {
    if (!filename) return NULL;

    FILE *fp = fopen(filename, "rb");
    if (fp) return fp;

    size_t filename_len = strlen(filename);
    if (filename_len > MAX_PATH_LEN) return NULL;

    char alt_path[MAX_PATH_LEN + 4];
    strcpy(alt_path, "../");
    strcat(alt_path, filename);

    return fopen(alt_path, "rb");
}

int safe_create_temp_filename(const char *filename, char *temp_filename, size_t temp_size) {
    if (!filename || !temp_filename || temp_size < 10) return 0;

    size_t filename_len = strlen(filename);
    if (filename_len + 5 >= temp_size) return 0;

    strcpy(temp_filename, filename);
    strcat(temp_filename, ".tmp");

    return 1;
}

int safe_create_alt_temp_filename(const char *filename, char *alt_temp, size_t alt_size) {
    if (!filename || !alt_temp || alt_size < 15) return 0;

    size_t filename_len = strlen(filename);
    if (filename_len + 8 >= alt_size) return 0;

    strcpy(alt_temp, "../");
    strcat(alt_temp, filename);
    strcat(alt_temp, ".tmp");

    return 1;
}

int clear_data_in_range(const char *filename, const char *start_date, const char *end_date) {
    if (!filename || !start_date || !end_date) return 0;

    FILE *read_fp = try_open_file_read(filename);
    if (!read_fp) {
        return 0;
    }

    int start_day, start_month, start_year;
    int end_day, end_month, end_year;

    if (!parse_date(start_date, &start_day, &start_month, &start_year) ||
        !parse_date(end_date, &end_day, &end_month, &end_year)) {
        fclose(read_fp);
        return 0;
    }

    int count = get_record_count(read_fp);
    if (count <= 0) {
        fclose(read_fp);
        return 0;
    }

    char temp_filename[512];
    if (!safe_create_temp_filename(filename, temp_filename, sizeof(temp_filename))) {
        fclose(read_fp);
        return 0;
    }

    FILE *write_fp = fopen(temp_filename, "wb");
    if (!write_fp) {
        char alt_temp[300];
        if (!safe_create_alt_temp_filename(filename, alt_temp, sizeof(alt_temp))) {
            fclose(read_fp);
            return 0;
        }

        write_fp = fopen(alt_temp, "wb");
        if (!write_fp) {
            fclose(read_fp);
            return 0;
        }

        if (strlen(alt_temp) >= sizeof(temp_filename)) {
            fclose(read_fp);
            fclose(write_fp);
            return 0;
        }
        strcpy(temp_filename, alt_temp);
    }

    int write_error = 0;
    for (int j = 0; j < count && !write_error; j++) {
        DoorRecord record;
        if (read_record(read_fp, j, &record)) {
            if (!is_date_in_range(&record, start_day, start_month, start_year, end_day, end_month,
                                  end_year)) {
                if (fwrite(&record, RECORD_SIZE, 1, write_fp) != 1) {
                    write_error = 1;
                }
            }
        }
    }

    fclose(read_fp);
    fclose(write_fp);

    if (write_error) {
        remove(temp_filename);
        return 0;
    }

    char original_path[300];
    int found_original = 0;

    FILE *test_fp = fopen(filename, "rb");
    if (test_fp) {
        fclose(test_fp);
        if (strlen(filename) < sizeof(original_path)) {
            strcpy(original_path, filename);
            found_original = 1;
        }
    } else {
        if (strlen(filename) + 3 < sizeof(original_path)) {
            strcpy(original_path, "../");
            strcat(original_path, filename);

            test_fp = fopen(original_path, "rb");
            if (test_fp) {
                fclose(test_fp);
                found_original = 1;
            }
        }
    }

    if (!found_original) {
        remove(temp_filename);
        return 0;
    }

    if (remove(original_path) != 0) {
        remove(temp_filename);
        return 0;
    }

    if (rename(temp_filename, original_path) != 0) {
        return 0;
    }

    return 1;
}

void print_all_records(const char *filename) {
    if (!filename) {
        printf("n/a\n");
        return;
    }

    FILE *fp = try_open_file_read(filename);
    if (!fp) {
        printf("n/a\n");
        return;
    }

    int count = get_record_count(fp);
    if (count <= 0) {
        printf("n/a\n");
        fclose(fp);
        return;
    }

    for (int i = 0; i < count; i++) {
        DoorRecord r;
        if (read_record(fp, i, &r)) {
            printf("%d %d %d %d %d %d %d %d", r.year, r.month, r.day, r.hour, r.minute, r.second, r.status,
                   r.code);
        }
        if (i < count - 1) {
            printf("\n");
        }
    }

    fclose(fp);
}

int main(void) {
    char path[MAX_PATH_LEN + 1];
    char start_date[MAX_DATE_LEN + 1];
    char end_date[MAX_DATE_LEN + 1];

    if (scanf("%255s", path) != 1) {
        printf("n/a\n");
        return 1;
    }

    if (scanf("%10s", start_date) != 1) {
        printf("n/a\n");
        return 1;
    }

    if (scanf("%10s", end_date) != 1) {
        printf("n/a\n");
        return 1;
    }

    if (!clear_data_in_range(path, start_date, end_date)) {
        printf("n/a\n");
        return 1;
    }

    print_all_records(path);
    return 0;
}