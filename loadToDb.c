#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <string.h>
#include <mysql/mysql.h>

#define HOST "localhost"
#define USER "root"
#define PASS "akhil@1203"
#define DB   "StreamSpan"

void load_csv_files(MYSQL *conn, const char *folder, const char *table) {
    DIR *dir;
    struct dirent *entry;
    char query[1000];

    if ((dir = opendir(folder)) == NULL) {
        perror("opendir() failed");
        exit(EXIT_FAILURE);
    }

    while ((entry = readdir(dir)) != NULL) {
        if (strstr(entry->d_name, ".csv") != NULL) {
            char filepath[512];
            snprintf(filepath, sizeof(filepath), "%s/%s", folder, entry->d_name);

            snprintf(query, sizeof(query),
                "LOAD DATA LOCAL INFILE '%s' INTO TABLE %s "
                "FIELDS TERMINATED BY ',' ENCLOSED BY '\"' "
                "LINES TERMINATED BY '\\n' "
                "IGNORE 1 ROWS", filepath, table);

            if (mysql_query(conn, query)) {
                fprintf(stderr, "Error loading file %s: %s\n", filepath, mysql_error(conn));
            } else {
                printf("Loaded %s into %s\n", filepath, table);
            }
        }
    }

    closedir(dir);
}

int main() {
    MYSQL *conn = mysql_init(NULL);
    if (conn == NULL) {
        fprintf(stderr, "mysql_init() failed\n");
        return EXIT_FAILURE;
    }

    // Enable LOCAL INFILE
    mysql_options(conn, MYSQL_OPT_LOCAL_INFILE, 0);

    if (mysql_real_connect(conn, HOST, USER, PASS, DB, 0, NULL, 0) == NULL) {
        fprintf(stderr, "mysql_real_connect() failed: %s\n", mysql_error(conn));
        mysql_close(conn);
        return EXIT_FAILURE;
    }

    load_csv_files(conn, "mono_signal_stream1", "CallRecords");
    load_csv_files(conn, "mono_signal_stream2", "TowerSignals");

    mysql_close(conn);
    return EXIT_SUCCESS;
}
