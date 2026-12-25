#ifndef ASSESSMENT_H
#define ASSESSMENT_H

#include <mysql.h>

/* Q03 (Tuan): Tra cuu GPA tinh tu takes + course cho 1 sinh vien (prepared statement). */
void show_student_gpa(MYSQL *db, const char *student_id);

/* Q03 (Tuan): Liet ke sinh vien canh bao hoc tap theo ma chinh sach WARNING. */
void list_warning_students(MYSQL *db, const char *policy_code);

/* Q04 (Tuan): Liet ke ung vien hoc bong theo ma chinh sach SCHOLARSHIP. */
void list_scholarship_candidates(MYSQL *db, const char *policy_code);

/* Q05 (Linh): Transaction chay dot danh gia va luu vao student_assessment (COMMIT / ROLLBACK). */
void run_assessment_batch(MYSQL *db, const char *batch_code, const char *policy_code);

/* Q05 (Linh): Xem ket qua mot dot danh gia da luu trong student_assessment. */
void show_assessment_history(MYSQL *db, const char *batch_code);

#endif
