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
    long long start_timestamp;  // Changed from char[30] to long long
    long long end_timestamp;    // Changed from char[30] to long long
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

// Convert timestamp components to long long format (YYYYMMDDHHMMSSmmm)
long long components_to_timestamp(int year, int month, int day, int hour, int minute, int second, int millis) {
    long long timestamp = 0;
    timestamp += year;     timestamp *= 100;
    timestamp += month;    timestamp *= 100;
    timestamp += day;      timestamp *= 100;
    timestamp += hour;     timestamp *= 100;
    timestamp += minute;   timestamp *= 100;
    timestamp += second;   timestamp *= 1000;
    timestamp += millis;
    return timestamp;
}

// Convert long long timestamp to string
void timestamp_to_string(long long timestamp, char *str) {
    int millis = timestamp % 1000; timestamp /= 1000;
    int second = timestamp % 100; timestamp /= 100;
    int minute = timestamp % 100; timestamp /= 100;
    int hour = timestamp % 100; timestamp /= 100;
    int day = timestamp % 100; timestamp /= 100;
    int month = timestamp % 100; timestamp /= 100;
    int year = timestamp;
    
    sprintf(str, "%04d%02d%02d%02d%02d%02d%03d", year, month, day, hour, minute, second, millis);
}

void save_mono_signal(int unique_id, char tower[], long long start_timestamp, long long end_timestamp) {
    struct stat st = {0};
    if (stat(MONO_SIGNAL_DIR, &st) == -1) {
        mkdir(MONO_SIGNAL_DIR, 0700);
    }

    char start_str[20], end_str[20];
    timestamp_to_string(end_timestamp, end_str);
    
    char filename[50];
    snprintf(filename, sizeof(filename), "%s/%.*s.csv", MONO_SIGNAL_DIR, 14, end_str);
    int new_file = access(filename, F_OK) != 0;

    FILE *file = fopen(filename, "a");
    if (!file) {
        perror("Error opening mono-signal file");
        exit(EXIT_FAILURE);
    }

    timestamp_to_string(start_timestamp, start_str);
    timestamp_to_string(end_timestamp, end_str);

    if (new_file) {
        fprintf(file, "Unique ID,Tower,Start Timestamp,End Timestamp\n");
    }
    fprintf(file, "%d,%s,%s,%s\n", unique_id, tower, start_str, end_str);

    fclose(file);
}

bool is_unique(int arr[], int size, int num) {
    for (int i = 0; i < size; i++) {
        if (arr[i] == num)
            return false;
    }
    return true;
}

long long subtract_time(long long timestamp, int interval_seconds) {
    int millis = timestamp % 1000; timestamp /= 1000;
    int second = timestamp % 100; timestamp /= 100;
    int minute = timestamp % 100; timestamp /= 100;
    int hour = timestamp % 100; timestamp /= 100;
    int day = timestamp % 100; timestamp /= 100;
    int month = timestamp % 100; timestamp /= 100;
    int year = timestamp;
    
    struct tm timeinfo = {0};
    timeinfo.tm_year = year - 1900;
    timeinfo.tm_mon = month - 1;
    timeinfo.tm_mday = day;
    timeinfo.tm_hour = hour;
    timeinfo.tm_min = minute;
    timeinfo.tm_sec = second - interval_seconds;
    
    time_t new_time = mktime(&timeinfo);
    struct tm *new_timeinfo = localtime(&new_time);
    
    return components_to_timestamp(
        new_timeinfo->tm_year + 1900,
        new_timeinfo->tm_mon + 1,
        new_timeinfo->tm_mday,
        new_timeinfo->tm_hour,
        new_timeinfo->tm_min,
        new_timeinfo->tm_sec,
        millis
    );
}

long long add_time(long long timestamp, int interval_seconds) {
    int millis = timestamp % 1000; timestamp /= 1000;
    int second = timestamp % 100; timestamp /= 100;
    int minute = timestamp % 100; timestamp /= 100;
    int hour = timestamp % 100; timestamp /= 100;
    int day = timestamp % 100; timestamp /= 100;
    int month = timestamp % 100; timestamp /= 100;
    int year = timestamp;
    
    struct tm timeinfo = {0};
    timeinfo.tm_year = year - 1900;
    timeinfo.tm_mon = month - 1;
    timeinfo.tm_mday = day;
    timeinfo.tm_hour = hour;
    timeinfo.tm_min = minute;
    timeinfo.tm_sec = second + interval_seconds;
    
    time_t new_time = mktime(&timeinfo);
    struct tm *new_timeinfo = localtime(&new_time);
    
    return components_to_timestamp(
        new_timeinfo->tm_year + 1900,
        new_timeinfo->tm_mon + 1,
        new_timeinfo->tm_mday,
        new_timeinfo->tm_hour,
        new_timeinfo->tm_min,
        new_timeinfo->tm_sec,
        millis
    );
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

    long long cur_start = data.start_timestamp;
    for (int i = 0; i < num_towers; i++) {
        char tower[5];
        sprintf(tower, "T%d", get_random(1, 10));
        long long end = add_time(data.start_timestamp, intervals[i]);
        save_mono_signal(data.unique_id, tower, cur_start, end);
        cur_start = end;
    }
}

void save_bi_signal(CallData data) {
    struct stat st = {0};
    if (stat(BI_SIGNAL_DIR, &st) == -1) {
        mkdir(BI_SIGNAL_DIR, 0700);
    }

    char start_str[20], end_str[20];
    timestamp_to_string(data.start_timestamp, start_str);
    timestamp_to_string(data.end_timestamp, end_str);

    char start_filename[50], end_filename[50];
    snprintf(start_filename, sizeof(start_filename), "%s/%.*s.csv", BI_SIGNAL_DIR, 14, start_str);
    snprintf(end_filename, sizeof(end_filename), "%s/%.*s.csv", BI_SIGNAL_DIR, 14, end_str);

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

    fprintf(start_file, "%d,0,%lld,%lld,%s,%s,%lld\n", 
            data.unique_id, data.calling_party, data.called_party, start_str, data.disposition, data.imei);
    fprintf(end_file, "%d,1,%lld,%lld,%s,%s,%lld\n", 
            data.unique_id, data.calling_party, data.called_party, end_str, data.disposition, data.imei);

    fclose(start_file);
    fclose(end_file);

    FILE *bi_file_list = fopen("bi_file_names.txt", "a");
    fprintf(bi_file_list, "%s\n%s\n", start_filename, end_filename);
    fclose(bi_file_list);
}

int compare_by_end_time(const void *a, const void *b) {
    return (int)(((CallData *)a)->end_timestamp - ((CallData *)b)->end_timestamp);
}

void save_iteration_data(const char *temp_filename, int iteration, int throughput, time_t base_time, int threshold) {
    FILE *file = fopen(temp_filename, "w");
    if (!file) {
        perror("Error opening file");
        exit(EXIT_FAILURE);
    }

    fprintf(file, "Unique ID,Calling Party,Called Party,Start Time,End Time,Duration (sec),Disposition,IMEI\n");

    CallData records[throughput];
    char end_time_str[20];

    for (int i = 0; i < throughput; i++) {
        CallData data;

        int end_millis = get_random(0, 999);
        struct tm *time_info = localtime(&base_time);
        data.end_timestamp = components_to_timestamp(
            time_info->tm_year + 1900,
            time_info->tm_mon + 1,
            time_info->tm_mday,
            time_info->tm_hour,
            time_info->tm_min,
            time_info->tm_sec,
            end_millis
        );

        if (i == throughput - 1)
            timestamp_to_string(data.end_timestamp, end_time_str);

        get_random_disposition(data.disposition);

        if (strcmp(data.disposition, "busy") == 0 || strcmp(data.disposition, "failed") == 0)
            data.call_duration = 0;
        else
            data.call_duration = normal_distribution_call_duration(threshold);

        time_t start_time = base_time - data.call_duration;
        struct tm *start_time_info = localtime(&start_time);
        int end2 = get_random(1, end_millis > 0 ? end_millis : 1);
        if (data.call_duration == 0) end2 = end_millis;

        data.start_timestamp = components_to_timestamp(
            start_time_info->tm_year + 1900,
            start_time_info->tm_mon + 1,
            start_time_info->tm_mday,
            start_time_info->tm_hour,
            start_time_info->tm_min,
            start_time_info->tm_sec,
            end2
        );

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
        char start_str[20], end_str[20];
        timestamp_to_string(records[i].start_timestamp, start_str);
        timestamp_to_string(records[i].end_timestamp, end_str);
        
        fprintf(file, "%d, %lld, %lld, %s, %s, %d, %s, %lld\n",
                records[i].unique_id, records[i].calling_party, records[i].called_party,
                start_str, end_str, records[i].call_duration,
                records[i].disposition, records[i].imei);
        save_bi_signal(records[i]);
        generate_mono_signal_data(records[i]);
    }

    fclose(file);

    end_time_str[14] = '\0';

    // Move file to mono_signals_stream1 directory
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