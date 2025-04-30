#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <math.h>
#include <sys/stat.h>
#include <stdbool.h>
#include <unistd.h>

#define MAX_EVENTS 1000 // Adjust as needed for maximum throughput

#define BI_SIGNAL_DIR "bi_signal_data"
#define MONO_SIGNAL_DIR "mono_signal_stream2"
#define MONO_SIGNAL_STREAM_DIR "mono_signal_stream1" // NEW DIRECTORY for iteration_*.csv

// Structure to hold call data
typedef struct {
    char start_timestamp[30];
    char end_timestamp[30];
    long long calling_party;
    long long called_party;
    int call_duration;
    char disposition[10];
    long long imei;
    int unique_id;
} CallData;

// Function to generate a random number within a given range
int get_random(int min, int max) {
    return rand() % (max - min + 1) + min;
}

// Function to generate a random disposition
void get_random_disposition(char *disposition) {
    const char *dispositions[] = {"connected", "busy", "failed", "connected"};
    strcpy(disposition, dispositions[get_random(0, 0)]);
}

int normal_distribution_call_duration(int threshold) {
    if (threshold <= 0) return 0;

    double mean = threshold / 2.0;
    double stddev = threshold / 4.0;
    double value;

    do {
        double u1, u2;
        do {
            u1 = ((double)rand() / RAND_MAX);
        } while (u1 == 0.0);

        u2 = ((double)rand() / RAND_MAX);
        double z = sqrt(-2.0 * log(u1)) * cos(2.0 * M_PI * u2);
        value = mean + z * stddev;
    } while (value < 1 || value > threshold);

    return (int)value;
}

int compare_ints(const void *a, const void *b) {
    return (*(int *)a - *(int *)b);
}

void save_mono_signal(int unique_id, char tower[], char start_timestamp[], char end_timestamp[]) {
    struct stat st = {0};
    if (stat(MONO_SIGNAL_DIR, &st) == -1) {
        mkdir(MONO_SIGNAL_DIR, 0700);
    }

    char filename[50];
    snprintf(filename, sizeof(filename), "%s/%.*s.csv", MONO_SIGNAL_DIR, 14, end_timestamp);
    int new_file = access(filename, F_OK) != 0;

    FILE *file = fopen(filename, "a");
    if (!file) {
        perror("Error opening mono-signal file");
        exit(EXIT_FAILURE);
    }

    if (new_file) {
        fprintf(file, "Unique ID,Tower,Start Timestamp,End Timestamp\n");
    }
    fprintf(file, "%d,%s,%s,%s\n", unique_id, tower, start_timestamp, end_timestamp);

    fclose(file);
}

bool is_unique(int arr[], int size, int num) {
    for (int i = 0; i < size; i++) {
        if (arr[i] == num)
            return false;
    }
    return true;
}

void subtract_time(char *start_timestamp, int interval_seconds, char *new_timestamp) {
    int year, month, day, hh, mm, ss, ms;

    sscanf(start_timestamp, "%4d%2d%2d%2d%2d%2d%3d", &year, &month, &day, &hh, &mm, &ss, &ms);

    int total_ms = (hh * 3600 + mm * 60 + ss) * 1000 + ms;
    total_ms -= interval_seconds * 1000;

    hh = (total_ms / 3600000) % 24;
    mm = (total_ms / 60000) % 60;
    ss = (total_ms / 1000) % 60;
    ms = rand() % 1000;

    if (total_ms < 0) {
        day -= 1;
        hh += 24;
    }

    sprintf(new_timestamp, "%04d%02d%02d%02d%02d%02d%03d", year, month, day, hh, mm, ss, ms);
}

void add_time(char *start_timestamp, int interval_seconds, char *new_timestamp) {
    int year, month, day, hh, mm, ss, ms;

    sscanf(start_timestamp, "%4d%2d%2d%2d%2d%2d%3d", &year, &month, &day, &hh, &mm, &ss, &ms);
    int total_ms = (hh * 3600 + mm * 60 + ss) * 1000 + ms;

    total_ms += interval_seconds * 1000;

    hh = (total_ms / 3600000) % 24;
    mm = (total_ms / 60000) % 60;
    ss = (total_ms / 1000) % 60;
    ms = total_ms % 1000;

    if (total_ms >= 86400000) {
        day += 1;
        hh %= 24;
    }

    sprintf(new_timestamp, "%04d%02d%02d%02d%02d%02d%03d", year, month, day, hh, mm, ss, ms);
}

void generate_mono_signal_data(CallData data) {
    int num_towers = get_random(1, (data.call_duration < 10 ? data.call_duration : 10));
    int intervals[10];

    for (int i = 0; i < num_towers - 1; i++) {
        int rand_num;
        do {
            rand_num = get_random(1, data.call_duration - 1);
        } while (!is_unique(intervals, i, rand_num));
        intervals[i] = rand_num;
    }

    qsort(intervals, num_towers - 1, sizeof(int), compare_ints);
    intervals[num_towers - 1] = data.call_duration;

    char cur_start[20];
    strcpy(cur_start, data.start_timestamp);
    for (int i = 0; i < num_towers; i++) {
        char tower[5];
        sprintf(tower, "T%d", get_random(1, 10));
        char end[20];
        add_time(data.start_timestamp, intervals[i], end);
        save_mono_signal(data.unique_id, tower, cur_start, end);
        strcpy(cur_start, end);
    }
}

void save_bi_signal(CallData data) {
    struct stat st = {0};
    if (stat(BI_SIGNAL_DIR, &st) == -1) {
        mkdir(BI_SIGNAL_DIR, 0700);
    }

    char start_filename[50], end_filename[50];
    snprintf(start_filename, sizeof(start_filename), "%s/%.*s.csv", BI_SIGNAL_DIR, 14, data.start_timestamp);
    snprintf(end_filename, sizeof(end_filename), "%s/%.*s.csv", BI_SIGNAL_DIR, 14, data.end_timestamp);

    FILE *start_file = fopen(start_filename, "a");
    FILE *end_file = fopen(end_filename, "a");

    if (!start_file || !end_file) {
        perror("Error opening bi-signal files");
        exit(EXIT_FAILURE);
    }

    if (access(start_filename, F_OK) != 0)
        fprintf(start_file, "Unique ID,Event Type,Calling Party,Called Party,Timestamp,Disposition,IMEI\n");

    if (access(end_filename, F_OK) != 0)
        fprintf(end_file, "Unique ID,Event Type,Calling Party,Called Party,Timestamp,Disposition,IMEI\n");

    fprintf(start_file, "%d,0,%lld,%lld,%s,%s,%lld\n", data.unique_id, data.calling_party, data.called_party, data.start_timestamp, data.disposition, data.imei);
    fprintf(end_file, "%d,1,%lld,%lld,%s,%s,%lld\n", data.unique_id, data.calling_party, data.called_party, data.end_timestamp, data.disposition, data.imei);

    fclose(start_file);
    fclose(end_file);

    FILE *bi_file_list = fopen("bi_file_names.txt", "a");
    fprintf(bi_file_list, "%s\n%s\n", start_filename, end_filename);
    fclose(bi_file_list);
}

int compare_by_end_time(const void *a, const void *b) {
    return strcmp(((CallData *)a)->end_timestamp, ((CallData *)b)->end_timestamp);
}

void save_iteration_data(const char *temp_filename, int iteration, int throughput, time_t base_time, int threshold) {
    FILE *file = fopen(temp_filename, "w");
    if (!file) {
        perror("Error opening file");
        exit(EXIT_FAILURE);
    }

    fprintf(file, "Unique ID,Calling Party,Called Party,Start Time,End Time,Duration (sec),Disposition,IMEI\n");

    CallData records[throughput];
    char end_time_str[30];

    for (int i = 0; i < throughput; i++) {
        CallData data;

        int end_millis = get_random(0, 999);
        struct tm *time_info = localtime(&base_time);
        snprintf(data.end_timestamp, sizeof(data.end_timestamp), "%04d%02d%02d%02d%02d%02d%03d",
                 time_info->tm_year + 1900, time_info->tm_mon + 1, time_info->tm_mday,
                 time_info->tm_hour, time_info->tm_min, time_info->tm_sec, end_millis);

        if (i == throughput - 1)
            strcpy(end_time_str, data.end_timestamp);

        get_random_disposition(data.disposition);

        if (strcmp(data.disposition, "busy") == 0 || strcmp(data.disposition, "failed") == 0)
            data.call_duration = 0;
        else
            data.call_duration = normal_distribution_call_duration(threshold);

        time_t start_time = base_time - data.call_duration;
        struct tm *start_time_info = localtime(&start_time);
        int end2 = get_random(1, end_millis > 0 ? end_millis : 1);
        if (data.call_duration == 0) end2 = end_millis;

        snprintf(data.start_timestamp, sizeof(data.start_timestamp), "%04d%02d%02d%02d%02d%02d%03d",
                 start_time_info->tm_year + 1900, start_time_info->tm_mon + 1, start_time_info->tm_mday,
                 start_time_info->tm_hour, start_time_info->tm_min, start_time_info->tm_sec, end2);

        data.calling_party = 9000000000LL + get_random(0, 999999999);
        data.called_party = 9000000000LL + get_random(0, 999999999);
        data.imei = 100000000000000LL + (long long)get_random(0, 899999999999999);
        data.unique_id = iteration * 1000 + i + 1;
        records[i] = data;
    }

    qsort(records, throughput, sizeof(CallData), compare_by_end_time);
    for (int i = 0; i < throughput; i++) {
        records[i].unique_id = iteration * 1000 + i + 1;
    }

    for (int i = 0; i < throughput; i++) {
        fprintf(file, "%d, %lld, %lld, %s, %s, %d, %s, %lld\n",
                records[i].unique_id, records[i].calling_party, records[i].called_party,
                records[i].start_timestamp, records[i].end_timestamp, records[i].call_duration,
                records[i].disposition, records[i].imei);
        save_bi_signal(records[i]);
        generate_mono_signal_data(records[i]);
    }

    fclose(file);

    end_time_str[14] = '\0';

    // NEW: Move file to mono_signals_stream1 directory
    char final_filename[100];
    snprintf(final_filename, sizeof(final_filename), "%s/iteration_%s.csv", MONO_SIGNAL_STREAM_DIR, end_time_str);
    rename(temp_filename, final_filename);

    FILE *fileList = fopen("file_names.txt", "a");
    fprintf(fileList, "%s\n", final_filename);
    fclose(fileList);
}

int main() {
    srand(time(NULL));

    int throughput, iterations, threshold;
    printf("Enter throughput (number of events per second): ");
    scanf("%d", &throughput);
    printf("Enter number of iterations: ");
    scanf("%d", &iterations);
    printf("Enter threshold (maximum call duration in seconds): ");
    scanf("%d", &threshold);

    if (throughput > MAX_EVENTS) {
        printf("Throughput exceeds maximum allowed (%d). Aborting.\n", MAX_EVENTS);
        return EXIT_FAILURE;
    }

    // Create mono_signals_stream1 directory if not exists
    struct stat st = {0};
    if (stat(MONO_SIGNAL_STREAM_DIR, &st) == -1) {
        mkdir(MONO_SIGNAL_STREAM_DIR, 0700);
    }

    time_t current_time = time(NULL);

    for (int i = 0; i < iterations; i++) {
        char temp_filename[50];
        snprintf(temp_filename, sizeof(temp_filename), "temp_iteration_%ld.csv", current_time + i);

        save_iteration_data(temp_filename, i + 1, throughput, current_time + i, threshold);
        printf("Iteration %d data saved to %s\n", i + 1, temp_filename);
    }

    printf("Data generation complete.\n");
    return 0;
}
