#include "assessment.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Quy doi grade sang thang 4.0 (dung TRIM vi du lieu goc co khoang trang cuoi). */
static const char *GRADE_POINT_CASE =
    "CASE TRIM(t.grade) "
    "WHEN 'A+' THEN 4.0 WHEN 'A' THEN 4.0 WHEN 'A-' THEN 3.7 "
    "WHEN 'B+' THEN 3.3 WHEN 'B' THEN 3.0 WHEN 'B-' THEN 2.7 "
    "WHEN 'C+' THEN 2.3 WHEN 'C' THEN 2.0 WHEN 'C-' THEN 1.7 "
    "WHEN 'D+' THEN 1.3 WHEN 'D' THEN 1.0 WHEN 'D-' THEN 0.7 "
    "WHEN 'F'  THEN 0.0 ELSE NULL END";

/* Q03 (Tuan): Tra cuu GPA 1 sinh vien bang prepared statement. */
void show_student_gpa(MYSQL *db, const char *student_id) {
    char sql[1200];
    snprintf(sql, sizeof(sql),
             "SELECT s.ID, s.name, COALESCE(s.dept_name, '-'), "
             "SUM(CASE WHEN %s IS NOT NULL THEN c.credits ELSE 0 END) AS graded_credits, "
             "ROUND(SUM(c.credits * (%s)) / "
             "NULLIF(SUM(CASE WHEN %s IS NOT NULL THEN c.credits ELSE 0 END), 0), 2) AS gpa "
             "FROM student s "
             "JOIN takes t ON s.ID = t.ID "
             "JOIN course c ON t.course_id = c.course_id "
             "WHERE s.ID = ? "
             "GROUP BY s.ID, s.name, s.dept_name",
             GRADE_POINT_CASE, GRADE_POINT_CASE, GRADE_POINT_CASE);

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

    MYSQL_BIND param[1];
    memset(param, 0, sizeof(param));
    unsigned long id_len = (unsigned long)strlen(student_id);
    param[0].buffer_type = MYSQL_TYPE_STRING;
    param[0].buffer = (void *)student_id;
    param[0].buffer_length = id_len;
    param[0].length = &id_len;

    if (mysql_stmt_bind_param(stmt, param) != 0 || mysql_stmt_execute(stmt) != 0) {
        fprintf(stderr, "[LOI] Thuc thi truy van GPA: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    char out_id[16] = {0}, out_name[64] = {0}, out_dept[64] = {0};
    double out_credits = 0.0, out_gpa = 0.0;
    bool is_null[5] = {0};

    MYSQL_BIND res[5];
    memset(res, 0, sizeof(res));
    res[0].buffer_type = MYSQL_TYPE_STRING; res[0].buffer = out_id;   res[0].buffer_length = sizeof(out_id);   res[0].is_null = &is_null[0];
    res[1].buffer_type = MYSQL_TYPE_STRING; res[1].buffer = out_name; res[1].buffer_length = sizeof(out_name); res[1].is_null = &is_null[1];
    res[2].buffer_type = MYSQL_TYPE_STRING; res[2].buffer = out_dept; res[2].buffer_length = sizeof(out_dept); res[2].is_null = &is_null[2];
    res[3].buffer_type = MYSQL_TYPE_DOUBLE; res[3].buffer = &out_credits; res[3].is_null = &is_null[3];
    res[4].buffer_type = MYSQL_TYPE_DOUBLE; res[4].buffer = &out_gpa;     res[4].is_null = &is_null[4];

    if (mysql_stmt_bind_result(stmt, res) != 0 || mysql_stmt_store_result(stmt) != 0) {
        fprintf(stderr, "[LOI] Doc ket qua GPA: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    if (mysql_stmt_fetch(stmt) == 0) {
        printf("\n=== KET QUA GPA TINH TU TAKES + COURSE ===\n");
        printf("Ma SV          : %s\n", out_id);
        printf("Ho ten         : %s\n", out_name);
        printf("Khoa           : %s\n", out_dept);
        printf("Tin chi co diem: %.0f\n", is_null[3] ? 0.0 : out_credits);
        if (is_null[4]) {
            printf("GPA (thang 4.0): Chua co diem hop le\n");
        } else {
            printf("GPA (thang 4.0): %.2f\n", out_gpa);
        }
    } else {
        printf("Khong tim thay sinh vien hoac chua co dang ky cho ID = %s.\n", student_id);
    }

    mysql_stmt_free_result(stmt);
    mysql_stmt_close(stmt);
}

/* Ham dung chung de in danh sach WARNING (is_warning=1) hoac SCHOLARSHIP (is_warning=0). */
static void list_students_by_policy(MYSQL *db, const char *policy_code, int is_warning) {
    char sql[2048];
    const char *expected_type = is_warning ? "WARNING" : "SCHOLARSHIP";
    const char *cond = is_warning
        ? "sg.computed_gpa <= p.max_gpa"
        : "sg.computed_gpa >= p.min_gpa";
    const char *order = is_warning
        ? "sg.computed_gpa ASC, sg.ID ASC"
        : "sg.computed_gpa DESC, sg.graded_credits DESC, sg.ID ASC";

    snprintf(sql, sizeof(sql),
             "WITH student_gpa AS ("
             "  SELECT s.ID, s.name, COALESCE(s.dept_name, '-') AS dept_name, "
             "    SUM(CASE WHEN %s IS NOT NULL THEN c.credits ELSE 0 END) AS graded_credits, "
             "    ROUND(SUM(c.credits * (%s)) / "
             "      NULLIF(SUM(CASE WHEN %s IS NOT NULL THEN c.credits ELSE 0 END), 0), 2) AS computed_gpa "
             "  FROM student s "
             "  JOIN takes t ON s.ID = t.ID "
             "  JOIN course c ON t.course_id = c.course_id "
             "  GROUP BY s.ID, s.name, s.dept_name"
             ") "
             "SELECT sg.ID, sg.name, sg.dept_name, sg.graded_credits, sg.computed_gpa "
             "FROM student_gpa sg "
             "JOIN academic_policy p ON p.policy_code = ? AND p.policy_type = '%s' "
             "WHERE sg.graded_credits >= p.min_credits AND %s "
             "ORDER BY %s LIMIT 30",
             GRADE_POINT_CASE, GRADE_POINT_CASE, GRADE_POINT_CASE,
             expected_type, cond, order);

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
    unsigned long code_len = (unsigned long)strlen(policy_code);
    p[0].buffer_type = MYSQL_TYPE_STRING;
    p[0].buffer = (void *)policy_code;
    p[0].buffer_length = code_len;
    p[0].length = &code_len;

    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0) {
        fprintf(stderr, "[LOI] Thuc thi truy van: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    char out_id[16] = {0}, out_name[64] = {0}, out_dept[64] = {0};
    double out_credits = 0.0, out_gpa = 0.0;
    MYSQL_BIND r[5];
    memset(r, 0, sizeof(r));
    r[0].buffer_type = MYSQL_TYPE_STRING; r[0].buffer = out_id;   r[0].buffer_length = sizeof(out_id);
    r[1].buffer_type = MYSQL_TYPE_STRING; r[1].buffer = out_name; r[1].buffer_length = sizeof(out_name);
    r[2].buffer_type = MYSQL_TYPE_STRING; r[2].buffer = out_dept; r[2].buffer_length = sizeof(out_dept);
    r[3].buffer_type = MYSQL_TYPE_DOUBLE; r[3].buffer = &out_credits;
    r[4].buffer_type = MYSQL_TYPE_DOUBLE; r[4].buffer = &out_gpa;

    if (mysql_stmt_bind_result(stmt, r) != 0 || mysql_stmt_store_result(stmt) != 0) {
        fprintf(stderr, "[LOI] Doc ket qua: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    printf("\n=== DANH SACH %s (%s) ===\n",
           is_warning ? "CANH BAO HOC TAP" : "UNG VIEN HOC BONG", policy_code);
    printf("%-8s %-22s %-18s %-8s %-6s\n", "Ma SV", "Ho ten", "Khoa", "TinChi", "GPA");
    puts("------------------------------------------------------------------");

    unsigned int count = 0;
    while (mysql_stmt_fetch(stmt) == 0) {
        printf("%-8s %-22s %-18s %-8.0f %-6.2f\n",
               out_id, out_name, out_dept, out_credits, out_gpa);
        ++count;
    }
    printf("Tong so ban ghi (toi da 30): %u\n", count);
    if (count == 0) {
        puts("Khong co sinh vien phu hop, hoac ma chinh sach khong ton tai/khong dung loai.");
    }

    mysql_stmt_free_result(stmt);
    mysql_stmt_close(stmt);
}

void list_warning_students(MYSQL *db, const char *policy_code) {
    list_students_by_policy(db, policy_code, 1);
}

void list_scholarship_candidates(MYSQL *db, const char *policy_code) {
    list_students_by_policy(db, policy_code, 0);
}

/* Q05 (Linh): Transaction nhieu buoc COMMIT / ROLLBACK.
   - Buoc 1: Kiem tra chinh sach co ton tai va is_active = 1.
   - Buoc 2: Chen hang loat ket qua vao student_assessment cho batch_code.
   - Neu loi o bat ky buoc nao (vd trung batch_code -> loi UNIQUE 1062) -> ROLLBACK.
   - Neu tat ca thanh cong -> COMMIT. */
void run_assessment_batch(MYSQL *db, const char *batch_code, const char *policy_code) {
    if (batch_code[0] == '\0' || strlen(batch_code) > 30) {
        puts("[LOI] batch_code phai gom 1-30 ky tu.");
        return;
    }
    if (policy_code[0] == '\0' || strlen(policy_code) > 20) {
        puts("[LOI] policy_code phai gom 1-20 ky tu.");
        return;
    }

    if (mysql_autocommit(db, 0) != 0) {
        fprintf(stderr, "[LOI] Khong tat duoc autocommit: %s\n", mysql_error(db));
        return;
    }

    /* Buoc 1: Lay thong tin chinh sach */
    const char *q_policy =
        "SELECT policy_id, policy_type, min_gpa, max_gpa, min_credits, is_active "
        "FROM academic_policy WHERE policy_code = ?";

    MYSQL_STMT *stmt_pol = mysql_stmt_init(db);
    if (stmt_pol == NULL || mysql_stmt_prepare(stmt_pol, q_policy, (unsigned long)strlen(q_policy)) != 0) {
        fprintf(stderr, "[LOI] Chuan bi truy van policy: %s\n", mysql_error(db));
        if (stmt_pol) mysql_stmt_close(stmt_pol);
        mysql_rollback(db);
        mysql_autocommit(db, 1);
        return;
    }

    MYSQL_BIND pp[1];
    memset(pp, 0, sizeof(pp));
    unsigned long code_len = (unsigned long)strlen(policy_code);
    pp[0].buffer_type = MYSQL_TYPE_STRING;
    pp[0].buffer = (void *)policy_code;
    pp[0].buffer_length = code_len;
    pp[0].length = &code_len;

    int policy_id = 0, min_credits = 0, is_active = 0;
    double min_gpa = 0.0, max_gpa = 4.0;
    char policy_type[24] = {0};

    MYSQL_BIND pr[6];
    memset(pr, 0, sizeof(pr));
    pr[0].buffer_type = MYSQL_TYPE_LONG;   pr[0].buffer = &policy_id;
    pr[1].buffer_type = MYSQL_TYPE_STRING; pr[1].buffer = policy_type; pr[1].buffer_length = sizeof(policy_type);
    pr[2].buffer_type = MYSQL_TYPE_DOUBLE; pr[2].buffer = &min_gpa;
    pr[3].buffer_type = MYSQL_TYPE_DOUBLE; pr[3].buffer = &max_gpa;
    pr[4].buffer_type = MYSQL_TYPE_LONG;   pr[4].buffer = &min_credits;
    pr[5].buffer_type = MYSQL_TYPE_LONG;   pr[5].buffer = &is_active;

    if (mysql_stmt_bind_param(stmt_pol, pp) != 0 ||
        mysql_stmt_execute(stmt_pol) != 0 ||
        mysql_stmt_bind_result(stmt_pol, pr) != 0 ||
        mysql_stmt_store_result(stmt_pol) != 0 ||
        mysql_stmt_fetch(stmt_pol) != 0) {
        fprintf(stderr, "[ROLLBACK] Khong tim thay chinh sach '%s'.\n", policy_code);
        mysql_stmt_free_result(stmt_pol);
        mysql_stmt_close(stmt_pol);
        mysql_rollback(db);
        mysql_autocommit(db, 1);
        return;
    }
    mysql_stmt_free_result(stmt_pol);
    mysql_stmt_close(stmt_pol);

    if (!is_active) {
        fprintf(stderr, "[ROLLBACK] Chinh sach '%s' dang TAT (is_active = 0).\n", policy_code);
        mysql_rollback(db);
        mysql_autocommit(db, 1);
        return;
    }

    /* Buoc 2: Chen ket qua vao student_assessment theo quy tac */
    char q_insert[2200];
    const char *match_cond = (strcmp(policy_type, "WARNING") == 0)
        ? "sg.computed_gpa <= ?"
        : "sg.computed_gpa >= ?";
    double threshold = (strcmp(policy_type, "WARNING") == 0) ? max_gpa : min_gpa;

    snprintf(q_insert, sizeof(q_insert),
             "INSERT INTO student_assessment "
             "(batch_code, student_id, policy_id, computed_gpa, graded_credits, course_count, result_status) "
             "WITH student_gpa AS ("
             "  SELECT s.ID, "
             "    COUNT(CASE WHEN %s IS NOT NULL THEN 1 END) AS course_count, "
             "    SUM(CASE WHEN %s IS NOT NULL THEN c.credits ELSE 0 END) AS graded_credits, "
             "    ROUND(SUM(c.credits * (%s)) / "
             "      NULLIF(SUM(CASE WHEN %s IS NOT NULL THEN c.credits ELSE 0 END), 0), 2) AS computed_gpa "
             "  FROM student s "
             "  JOIN takes t ON s.ID = t.ID "
             "  JOIN course c ON t.course_id = c.course_id "
             "  GROUP BY s.ID"
             ") "
             "SELECT ?, sg.ID, ?, sg.computed_gpa, sg.graded_credits, sg.course_count, ? "
             "FROM student_gpa sg "
             "WHERE sg.graded_credits >= ? AND %s",
             GRADE_POINT_CASE, GRADE_POINT_CASE, GRADE_POINT_CASE, GRADE_POINT_CASE, match_cond);

    MYSQL_STMT *stmt_ins = mysql_stmt_init(db);
    if (stmt_ins == NULL || mysql_stmt_prepare(stmt_ins, q_insert, (unsigned long)strlen(q_insert)) != 0) {
        fprintf(stderr, "[ROLLBACK] Chuan bi INSERT that bai: %s\n", mysql_error(db));
        if (stmt_ins) mysql_stmt_close(stmt_ins);
        mysql_rollback(db);
        mysql_autocommit(db, 1);
        return;
    }

    MYSQL_BIND ip[5];
    memset(ip, 0, sizeof(ip));
    unsigned long batch_len = (unsigned long)strlen(batch_code);
    unsigned long type_len = (unsigned long)strlen(policy_type);

    ip[0].buffer_type = MYSQL_TYPE_STRING; ip[0].buffer = (void *)batch_code; ip[0].buffer_length = batch_len; ip[0].length = &batch_len;
    ip[1].buffer_type = MYSQL_TYPE_LONG;   ip[1].buffer = &policy_id;
    ip[2].buffer_type = MYSQL_TYPE_STRING; ip[2].buffer = policy_type;        ip[2].buffer_length = type_len;  ip[2].length = &type_len;
    ip[3].buffer_type = MYSQL_TYPE_LONG;   ip[3].buffer = &min_credits;
    ip[4].buffer_type = MYSQL_TYPE_DOUBLE; ip[4].buffer = &threshold;

    if (mysql_stmt_bind_param(stmt_ins, ip) != 0 || mysql_stmt_execute(stmt_ins) != 0) {
        unsigned int err = mysql_stmt_errno(stmt_ins);
        fprintf(stderr, "[ROLLBACK] Loi INSERT student_assessment (%u): %s\n",
                err, mysql_stmt_error(stmt_ins));
        if (err == 1062) {
            fprintf(stderr, "-> Trung batch_code '%s' cho chinh sach '%s'. Da ROLLBACK an toan.\n",
                    batch_code, policy_code);
        }
        mysql_stmt_close(stmt_ins);
        mysql_rollback(db);
        mysql_autocommit(db, 1);
        return;
    }

    unsigned long long inserted = (unsigned long long)mysql_stmt_affected_rows(stmt_ins);
    mysql_stmt_close(stmt_ins);

    /* Buoc 3: Tat ca thanh cong -> COMMIT */
    if (mysql_commit(db) != 0) {
        fprintf(stderr, "[ROLLBACK] Loi mysql_commit: %s\n", mysql_error(db));
        mysql_rollback(db);
        mysql_autocommit(db, 1);
        return;
    }
    mysql_autocommit(db, 1);

    printf("[COMMIT THANH CONG] Dot '%s' | Chinh sach '%s' | Da luu %llu ban ghi vao student_assessment.\n",
           batch_code, policy_code, inserted);
}

void show_assessment_history(MYSQL *db, const char *batch_code) {
    const char *sql =
        "SELECT sa.batch_code, sa.student_id, s.name, p.policy_code, "
        "sa.computed_gpa, sa.graded_credits, sa.result_status "
        "FROM student_assessment sa "
        "JOIN student s ON sa.student_id = s.ID "
        "JOIN academic_policy p ON sa.policy_id = p.policy_id "
        "WHERE sa.batch_code = ? "
        "ORDER BY sa.computed_gpa DESC, sa.student_id ASC LIMIT 30";

    MYSQL_STMT *stmt = mysql_stmt_init(db);
    if (stmt == NULL || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        fprintf(stderr, "[LOI] Chuan bi truy van lich su: %s\n", mysql_error(db));
        if (stmt) mysql_stmt_close(stmt);
        return;
    }

    MYSQL_BIND p[1];
    memset(p, 0, sizeof(p));
    unsigned long len = (unsigned long)strlen(batch_code);
    p[0].buffer_type = MYSQL_TYPE_STRING;
    p[0].buffer = (void *)batch_code;
    p[0].buffer_length = len;
    p[0].length = &len;

    if (mysql_stmt_bind_param(stmt, p) != 0 || mysql_stmt_execute(stmt) != 0) {
        fprintf(stderr, "[LOI] Thuc thi truy van lich su: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    char out_batch[40] = {0}, out_id[16] = {0}, out_name[64] = {0}, out_pcode[32] = {0}, out_status[24] = {0};
    double out_gpa = 0.0;
    int out_credits = 0;

    MYSQL_BIND r[7];
    memset(r, 0, sizeof(r));
    r[0].buffer_type = MYSQL_TYPE_STRING; r[0].buffer = out_batch;  r[0].buffer_length = sizeof(out_batch);
    r[1].buffer_type = MYSQL_TYPE_STRING; r[1].buffer = out_id;     r[1].buffer_length = sizeof(out_id);
    r[2].buffer_type = MYSQL_TYPE_STRING; r[2].buffer = out_name;   r[2].buffer_length = sizeof(out_name);
    r[3].buffer_type = MYSQL_TYPE_STRING; r[3].buffer = out_pcode;  r[3].buffer_length = sizeof(out_pcode);
    r[4].buffer_type = MYSQL_TYPE_DOUBLE; r[4].buffer = &out_gpa;
    r[5].buffer_type = MYSQL_TYPE_LONG;   r[5].buffer = &out_credits;
    r[6].buffer_type = MYSQL_TYPE_STRING; r[6].buffer = out_status; r[6].buffer_length = sizeof(out_status);

    if (mysql_stmt_bind_result(stmt, r) != 0 || mysql_stmt_store_result(stmt) != 0) {
        fprintf(stderr, "[LOI] Doc ket qua lich su: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    printf("\n%-14s %-7s %-20s %-16s %-6s %-6s %-12s\n",
           "Dot", "MaSV", "Ho ten", "Chinh sach", "GPA", "TC", "Ket qua");
    puts("-------------------------------------------------------------------------------------");

    unsigned int count = 0;
    while (mysql_stmt_fetch(stmt) == 0) {
        printf("%-14s %-7s %-20s %-16s %-6.2f %-6d %-12s\n",
               out_batch, out_id, out_name, out_pcode, out_gpa, out_credits, out_status);
        ++count;
    }
    printf("Tong so ban ghi (toi da 30): %u\n", count);
    if (count == 0) {
        printf("Chua co ket qua cho dot '%s'.\n", batch_code);
    }

    mysql_stmt_free_result(stmt);
    mysql_stmt_close(stmt);
}
