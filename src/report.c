#include "report.h"

#include <stdio.h>

void report_by_department(MYSQL *db) {
    const char *sql =
        "WITH student_gpa AS ("
        "  SELECT s.ID, s.dept_name, "
        "    SUM(CASE WHEN TRIM(t.grade) IN ('A+','A','A-','B+','B','B-','C+','C','C-','D+','D','D-','F') THEN c.credits ELSE 0 END) AS graded_credits, "
        "    SUM(c.credits * CASE TRIM(t.grade) "
        "      WHEN 'A+' THEN 4.0 WHEN 'A' THEN 4.0 WHEN 'A-' THEN 3.7 "
        "      WHEN 'B+' THEN 3.3 WHEN 'B' THEN 3.0 WHEN 'B-' THEN 2.7 "
        "      WHEN 'C+' THEN 2.3 WHEN 'C' THEN 2.0 WHEN 'C-' THEN 1.7 "
        "      WHEN 'D+' THEN 1.3 WHEN 'D' THEN 1.0 WHEN 'D-' THEN 0.7 "
        "      WHEN 'F'  THEN 0.0 ELSE NULL END) / "
        "    NULLIF(SUM(CASE WHEN TRIM(t.grade) IN ('A+','A','A-','B+','B','B-','C+','C','C-','D+','D','D-','F') THEN c.credits ELSE 0 END), 0) AS gpa "
        "  FROM student s "
        "  JOIN takes t ON s.ID = t.ID "
        "  JOIN course c ON t.course_id = c.course_id "
        "  GROUP BY s.ID, s.dept_name"
        ") "
        "SELECT d.dept_name, "
        "  COUNT(sg.ID) AS so_sv_co_diem, "
        "  COALESCE(ROUND(AVG(sg.gpa), 2), 0.00) AS gpa_tb_khoa, "
        "  SUM(CASE WHEN sg.gpa <= 2.50 AND sg.graded_credits >= 6 THEN 1 ELSE 0 END) AS so_sv_canh_bao, "
        "  SUM(CASE WHEN sg.gpa >= 3.60 AND sg.graded_credits >= 12 THEN 1 ELSE 0 END) AS so_sv_hoc_bong "
        "FROM department d "
        "LEFT JOIN student_gpa sg ON d.dept_name = sg.dept_name "
        "GROUP BY d.dept_name "
        "ORDER BY d.dept_name";

    if (mysql_query(db, sql) != 0) {
        fprintf(stderr, "[LOI] Khong chay duoc bao cao theo khoa: %s\n", mysql_error(db));
        return;
    }

    MYSQL_RES *res = mysql_store_result(db);
    if (res == NULL) {
        fprintf(stderr, "[LOI] mysql_store_result: %s\n", mysql_error(db));
        return;
    }

    printf("\n=== BAO CAO THONG KE THEO KHOA (WARN<=2.50 / SCHOL>=3.60) ===\n");
    printf("%-18s %-10s %-10s %-12s %-12s\n",
           "Khoa", "SV co diem", "GPA TB", "Canh bao", "Hoc bong");
    puts("--------------------------------------------------------------------");

    MYSQL_ROW row;
    unsigned int count = 0;
    while ((row = mysql_fetch_row(res)) != NULL) {
        printf("%-18s %-10s %-10s %-12s %-12s\n",
               row[0] ? row[0] : "-",
               row[1] ? row[1] : "0",
               row[2] ? row[2] : "0.00",
               row[3] ? row[3] : "0",
               row[4] ? row[4] : "0");
        ++count;
    }
    printf("Tong so khoa: %u\n", count);
    mysql_free_result(res);
}
