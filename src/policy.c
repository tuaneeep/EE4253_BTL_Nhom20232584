#include "db.h"
#include "policy.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_double_range(const char *s, double min_v, double max_v, double *out) {
    char *end = NULL;
    if (s[0] == '\0') return 0;
    double val = strtod(s, &end);
    if (end == s || *end != '\0') return 0;
    if (val < min_v || val > max_v) return 0;
    *out = val;
    return 1;
}

static int parse_int_min(const char *s, int min_v, int *out) {
    char *end = NULL;
    if (s[0] == '\0') return 0;
    long val = strtol(s, &end, 10);
    if (end == s || *end != '\0' || val < min_v) return 0;
    *out = (int)val;
    return 1;
}

void policy_list(MYSQL *db) {
    const char *sql =
        "SELECT policy_id, policy_code, policy_name, policy_type, "
        "COALESCE(CAST(min_gpa AS CHAR), '-'), "
        "COALESCE(CAST(max_gpa AS CHAR), '-'), "
        "min_credits, is_active "
        "FROM academic_policy "
        "ORDER BY policy_type, policy_code";

    if (mysql_query(db, sql) != 0) {
        fprintf(stderr, "[LOI] Khong lay duoc danh sach chinh sach: %s\n", mysql_error(db));
        return;
    }

    MYSQL_RES *res = mysql_store_result(db);
    if (res == NULL) {
        fprintf(stderr, "[LOI] mysql_store_result: %s\n", mysql_error(db));
        return;
    }

    printf("\n%-4s %-16s %-34s %-12s %-7s %-7s %-7s %-6s\n",
           "ID", "Ma", "Ten chinh sach", "Loai", "MinGPA", "MaxGPA", "MinTC", "Bat");
    puts("----------------------------------------------------------------------------------------------------");

    MYSQL_ROW row;
    unsigned int count = 0;
    while ((row = mysql_fetch_row(res)) != NULL) {
        printf("%-4s %-16s %-34s %-12s %-7s %-7s %-7s %-6s\n",
               row[0] ? row[0] : "-",
               row[1] ? row[1] : "-",
               row[2] ? row[2] : "-",
               row[3] ? row[3] : "-",
               row[4] ? row[4] : "-",
               row[5] ? row[5] : "-",
               row[6] ? row[6] : "-",
               (row[7] && strcmp(row[7], "1") == 0) ? "CO" : "TAT");
        ++count;
    }

    printf("Tong so chinh sach: %u\n", count);
    mysql_free_result(res);
}

void policy_add(MYSQL *db) {
    char code[32], name[128], type[24], buf[64], desc[256];
    double min_gpa = 0.0, max_gpa = 4.0;
    int min_credits = 0, is_active = 1;

    printf("Nhap ma chinh sach (vd WARN_TEST): ");
    if (!read_line(code, sizeof(code)) || code[0] == '\0' || strlen(code) > 20) {
        puts("[LOI] Ma chinh sach khong hop le (1-20 ky tu).");
        return;
    }
    printf("Nhap ten chinh sach: ");
    if (!read_line(name, sizeof(name)) || name[0] == '\0' || strlen(name) > 100) {
        puts("[LOI] Ten chinh sach khong hop le.");
        return;
    }
    printf("Loai (WARNING / SCHOLARSHIP): ");
    if (!read_line(type, sizeof(type)) ||
        (strcmp(type, "WARNING") != 0 && strcmp(type, "SCHOLARSHIP") != 0)) {
        puts("[LOI] Loai phai la WARNING hoac SCHOLARSHIP.");
        return;
    }
    printf("Nhap min_gpa (0.00 - 4.00): ");
    if (!read_line(buf, sizeof(buf)) || !parse_double_range(buf, 0.0, 4.0, &min_gpa)) {
        puts("[LOI] min_gpa phai nam trong khoang 0.00 - 4.00.");
        return;
    }
    printf("Nhap max_gpa (0.00 - 4.00): ");
    if (!read_line(buf, sizeof(buf)) || !parse_double_range(buf, 0.0, 4.0, &max_gpa)) {
        puts("[LOI] max_gpa phai nam trong khoang 0.00 - 4.00.");
        return;
    }
    if (min_gpa > max_gpa) {
        puts("[LOI] min_gpa khong duoc lon hon max_gpa.");
        return;
    }
    printf("Nhap so tin chi toi thieu (>= 0): ");
    if (!read_line(buf, sizeof(buf)) || !parse_int_min(buf, 0, &min_credits)) {
        puts("[LOI] min_credits phai la so nguyen >= 0.");
        return;
    }
    printf("Kich hoat ngay? (1 = CO, 0 = TAT): ");
    if (!read_line(buf, sizeof(buf)) || !parse_int_min(buf, 0, &is_active) || is_active > 1) {
        puts("[LOI] Chi nhap 0 hoac 1.");
        return;
    }
    printf("Mo ta ngan: ");
    if (!read_line(desc, sizeof(desc))) {
        desc[0] = '\0';
    }

    const char *sql =
        "INSERT INTO academic_policy "
        "(policy_code, policy_name, policy_type, min_gpa, max_gpa, min_credits, is_active, description) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)";

    MYSQL_STMT *stmt = mysql_stmt_init(db);
    if (stmt == NULL) {
        fprintf(stderr, "[LOI] mysql_stmt_init that bai.\n");
        return;
    }
    if (mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        fprintf(stderr, "[LOI] mysql_stmt_prepare: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    MYSQL_BIND p[8];
    memset(p, 0, sizeof(p));
    unsigned long code_len = (unsigned long)strlen(code);
    unsigned long name_len = (unsigned long)strlen(name);
    unsigned long type_len = (unsigned long)strlen(type);
    unsigned long desc_len = (unsigned long)strlen(desc);

    p[0].buffer_type = MYSQL_TYPE_STRING;
    p[0].buffer = code;
    p[0].buffer_length = code_len;
    p[0].length = &code_len;

    p[1].buffer_type = MYSQL_TYPE_STRING;
    p[1].buffer = name;
    p[1].buffer_length = name_len;
    p[1].length = &name_len;

    p[2].buffer_type = MYSQL_TYPE_STRING;
    p[2].buffer = type;
    p[2].buffer_length = type_len;
    p[2].length = &type_len;

    p[3].buffer_type = MYSQL_TYPE_DOUBLE;
    p[3].buffer = &min_gpa;

    p[4].buffer_type = MYSQL_TYPE_DOUBLE;
    p[4].buffer = &max_gpa;

    p[5].buffer_type = MYSQL_TYPE_LONG;
    p[5].buffer = &min_credits;

    p[6].buffer_type = MYSQL_TYPE_LONG;
    p[6].buffer = &is_active;

    p[7].buffer_type = MYSQL_TYPE_STRING;
    p[7].buffer = desc;
    p[7].buffer_length = desc_len;
    p[7].length = &desc_len;

    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0) {
        unsigned int err = mysql_stmt_errno(stmt);
        if (err == 1062) {
            fprintf(stderr, "[LOI] Ma chinh sach '%s' da ton tai.\n", code);
        } else {
            fprintf(stderr, "[LOI] Them chinh sach that bai (%u): %s\n", err, mysql_stmt_error(stmt));
        }
        mysql_stmt_close(stmt);
        return;
    }

    printf("Da them chinh sach '%s' thanh cong (%llu dong).\n",
           code, (unsigned long long)mysql_stmt_affected_rows(stmt));
    mysql_stmt_close(stmt);
}

void policy_update(MYSQL *db) {
    char code[32], buf[64];
    double min_gpa = 0.0, max_gpa = 4.0;
    int min_credits = 0, is_active = 1;

    printf("Nhap ma chinh sach can cap nhat: ");
    if (!read_line(code, sizeof(code)) || code[0] == '\0') {
        puts("[LOI] Ma chinh sach khong duoc de trong.");
        return;
    }
    printf("Nhap min_gpa moi (0.00 - 4.00): ");
    if (!read_line(buf, sizeof(buf)) || !parse_double_range(buf, 0.0, 4.0, &min_gpa)) {
        puts("[LOI] min_gpa khong hop le.");
        return;
    }
    printf("Nhap max_gpa moi (0.00 - 4.00): ");
    if (!read_line(buf, sizeof(buf)) || !parse_double_range(buf, 0.0, 4.0, &max_gpa)) {
        puts("[LOI] max_gpa khong hop le.");
        return;
    }
    if (min_gpa > max_gpa) {
        puts("[LOI] min_gpa khong duoc lon hon max_gpa.");
        return;
    }
    printf("Nhap min_credits moi (>= 0): ");
    if (!read_line(buf, sizeof(buf)) || !parse_int_min(buf, 0, &min_credits)) {
        puts("[LOI] min_credits khong hop le.");
        return;
    }
    printf("Trang thai moi (1 = CO, 0 = TAT): ");
    if (!read_line(buf, sizeof(buf)) || !parse_int_min(buf, 0, &is_active) || is_active > 1) {
        puts("[LOI] Chi nhap 0 hoac 1.");
        return;
    }

    const char *sql =
        "UPDATE academic_policy "
        "SET min_gpa = ?, max_gpa = ?, min_credits = ?, is_active = ? "
        "WHERE policy_code = ?";

    MYSQL_STMT *stmt = mysql_stmt_init(db);
    if (stmt == NULL) {
        fprintf(stderr, "[LOI] mysql_stmt_init that bai.\n");
        return;
    }
    if (mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        fprintf(stderr, "[LOI] mysql_stmt_prepare: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    MYSQL_BIND p[5];
    memset(p, 0, sizeof(p));
    unsigned long code_len = (unsigned long)strlen(code);

    p[0].buffer_type = MYSQL_TYPE_DOUBLE;
    p[0].buffer = &min_gpa;
    p[1].buffer_type = MYSQL_TYPE_DOUBLE;
    p[1].buffer = &max_gpa;
    p[2].buffer_type = MYSQL_TYPE_LONG;
    p[2].buffer = &min_credits;
    p[3].buffer_type = MYSQL_TYPE_LONG;
    p[3].buffer = &is_active;
    p[4].buffer_type = MYSQL_TYPE_STRING;
    p[4].buffer = code;
    p[4].buffer_length = code_len;
    p[4].length = &code_len;

    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0) {
        fprintf(stderr, "[LOI] Cap nhat chinh sach that bai: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    unsigned long long affected = (unsigned long long)mysql_stmt_affected_rows(stmt);
    if (affected == 0) {
        printf("Khong co thay doi (ma '%s' khong ton tai hoac gia tri khong doi).\n", code);
    } else {
        printf("Da cap nhat chinh sach '%s' thanh cong (%llu dong).\n", code, affected);
    }
    mysql_stmt_close(stmt);
}

void policy_delete(MYSQL *db) {
    char code[32];
    printf("Nhap ma chinh sach can xoa: ");
    if (!read_line(code, sizeof(code)) || code[0] == '\0') {
        puts("[LOI] Ma chinh sach khong duoc de trong.");
        return;
    }

    const char *sql = "DELETE FROM academic_policy WHERE policy_code = ?";
    MYSQL_STMT *stmt = mysql_stmt_init(db);
    if (stmt == NULL) {
        fprintf(stderr, "[LOI] mysql_stmt_init that bai.\n");
        return;
    }
    if (mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        fprintf(stderr, "[LOI] mysql_stmt_prepare: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    MYSQL_BIND p[1];
    memset(p, 0, sizeof(p));
    unsigned long code_len = (unsigned long)strlen(code);
    p[0].buffer_type = MYSQL_TYPE_STRING;
    p[0].buffer = code;
    p[0].buffer_length = code_len;
    p[0].length = &code_len;

    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0) {
        unsigned int err = mysql_stmt_errno(stmt);
        if (err == 1451) {
            fprintf(stderr,
                    "[LOI] Khong the xoa '%s' vi da co ban ghi trong student_assessment (rang buoc khoa ngoai RESTRICT).\n",
                    code);
        } else {
            fprintf(stderr, "[LOI] Xoa chinh sach that bai (%u): %s\n", err, mysql_stmt_error(stmt));
        }
        mysql_stmt_close(stmt);
        return;
    }

    unsigned long long affected = (unsigned long long)mysql_stmt_affected_rows(stmt);
    if (affected == 0) {
        printf("Khong tim thay chinh sach '%s'.\n", code);
    } else {
        printf("Da xoa chinh sach '%s' thanh cong (%llu dong).\n", code, affected);
    }
    mysql_stmt_close(stmt);
}
