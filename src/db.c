#include "db.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void trim_inplace(char *s) {
    char *start = s;
    while (*start && isspace((unsigned char)*start)) {
        ++start;
    }
    if (start != s) {
        memmove(s, start, strlen(start) + 1);
    }
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
}

/* Doc truc tiep cac tham so [client] trong db.cnf (khong phu thuoc MYSQL_READ_DEFAULT_FILE
   von hay loi tren Windows voi duong dan tuong doi / UTF-8 BOM). */
static int load_config(const char *path,
                       char *host, size_t host_sz,
                       unsigned int *port,
                       char *user, size_t user_sz,
                       char *pass, size_t pass_sz,
                       char *dbname, size_t db_sz) {
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        fprintf(stderr, "[LOI] Khong tim thay file cau hinh: %s\n", path);
        return 0;
    }

    char line[256];
    int first_line = 1;
    while (fgets(line, sizeof(line), f) != NULL) {
        char *p = line;
        if (first_line) {
            first_line = 0;
            /* Bo UTF-8 BOM neu co (PowerShell Set-Content thuong chen BOM). */
            if ((unsigned char)p[0] == 0xEF &&
                (unsigned char)p[1] == 0xBB &&
                (unsigned char)p[2] == 0xBF) {
                p += 3;
            }
        }
        trim_inplace(p);
        if (p[0] == '\0' || p[0] == '#' || p[0] == ';' || p[0] == '[') {
            continue;
        }
        char *eq = strchr(p, '=');
        if (eq == NULL) {
            continue;
        }
        *eq = '\0';
        char *key = p;
        char *val = eq + 1;
        trim_inplace(key);
        trim_inplace(val);

        if (strcmp(key, "host") == 0) {
            strncpy(host, val, host_sz - 1);
            host[host_sz - 1] = '\0';
        } else if (strcmp(key, "port") == 0) {
            *port = (unsigned int)strtoul(val, NULL, 10);
        } else if (strcmp(key, "user") == 0) {
            strncpy(user, val, user_sz - 1);
            user[user_sz - 1] = '\0';
        } else if (strcmp(key, "password") == 0) {
            strncpy(pass, val, pass_sz - 1);
            pass[pass_sz - 1] = '\0';
        } else if (strcmp(key, "database") == 0) {
            strncpy(dbname, val, db_sz - 1);
            dbname[db_sz - 1] = '\0';
        }
    }

    fclose(f);
    return 1;
}

MYSQL *db_connect_from_config(const char *config_path) {
    char host[128] = "127.0.0.1";
    unsigned int port = 3306;
    char user[128] = "";
    char pass[128] = "";
    char dbname[128] = "";

    if (!load_config(config_path, host, sizeof(host), &port,
                     user, sizeof(user), pass, sizeof(pass), dbname, sizeof(dbname))) {
        return NULL;
    }

    if (user[0] == '\0' || dbname[0] == '\0') {
        fprintf(stderr, "[LOI] File %s thieu truong user hoac database.\n", config_path);
        return NULL;
    }

    MYSQL *db = mysql_init(NULL);
    if (db == NULL) {
        fprintf(stderr, "[LOI] Khong khoi tao duoc MySQL client.\n");
        return NULL;
    }

    if (mysql_real_connect(db, host, user, pass, dbname, port, NULL, 0) == NULL) {
        fprintf(stderr, "[LOI] Khong ket noi duoc MySQL: %s\n", mysql_error(db));
        mysql_close(db);
        return NULL;
    }

    if (mysql_set_character_set(db, "utf8mb4") != 0) {
        fprintf(stderr, "[CANH BAO] Khong dat duoc utf8mb4: %s\n", mysql_error(db));
    }

    return db;
}

void db_disconnect(MYSQL *db) {
    if (db != NULL) {
        mysql_close(db);
    }
}

int read_line(char *buf, size_t size) {
    if (fgets(buf, (int)size, stdin) == NULL) {
        return 0;
    }
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

int is_valid_student_id(const char *id) {
    size_t n = strlen(id);
    if (n == 0 || n > 5) {
        return 0;
    }
    for (size_t i = 0; i < n; ++i) {
        if (!isdigit((unsigned char)id[i])) {
            return 0;
        }
    }
    return 1;
}
