#include "assessment.h"
#include "db.h"
#include "policy.h"
#include "report.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    const char *config_path = (argc >= 2) ? argv[1] : "db.cnf";
    MYSQL *db = db_connect_from_config(config_path);
    if (db == NULL) {
        return 1;
    }

    printf("Da ket noi MySQL thanh cong.\n");

    char choice[16];
    char buf1[64], buf2[64];

    for (;;) {
        puts("\n===== BTL NHOM 01 - DE 10: CANH BAO HOC TAP & HOC BONG =====");
        puts("1. [Long - Q01] Xem danh sach chinh sach (academic_policy)");
        puts("2. [Long - Q01] Them chinh sach moi");
        puts("3. [Long - Q01] Cap nhat chinh sach");
        puts("4. [Long - Q02] Xoa chinh sach");
        puts("5. [Tuan - Q03] Tra cuu GPA sinh vien (prepared statement)");
        puts("6. [Tuan - Q03] Danh sach sinh vien canh bao hoc tap");
        puts("7. [Tuan - Q04] Danh sach ung vien hoc bong");
        puts("8. [Linh - Q05] Chay dot danh gia (TRANSACTION COMMIT/ROLLBACK)");
        puts("9. [Linh - Q05] Xem lich su dot danh gia (student_assessment)");
        puts("10.[Linh - Q06] Bao cao thong ke theo khoa (GROUP BY)");
        puts("0. Thoat");
        printf("Chon chuc nang: ");

        if (!read_line(choice, sizeof(choice))) break;

        if (strcmp(choice, "0") == 0) {
            break;
        } else if (strcmp(choice, "1") == 0) {
            policy_list(db);
        } else if (strcmp(choice, "2") == 0) {
            policy_add(db);
        } else if (strcmp(choice, "3") == 0) {
            policy_update(db);
        } else if (strcmp(choice, "4") == 0) {
            policy_delete(db);
        } else if (strcmp(choice, "5") == 0) {
            printf("Nhap ma sinh vien (1-5 chu so): ");
            if (!read_line(buf1, sizeof(buf1))) break;
            if (!is_valid_student_id(buf1)) {
                puts("[LOI] Ma sinh vien phai gom 1-5 chu so.");
                continue;
            }
            show_student_gpa(db, buf1);
        } else if (strcmp(choice, "6") == 0) {
            printf("Nhap ma chinh sach WARNING (mac dinh WARN_LOW_GPA): ");
            if (!read_line(buf1, sizeof(buf1))) break;
            list_warning_students(db, buf1[0] == '\0' ? "WARN_LOW_GPA" : buf1);
        } else if (strcmp(choice, "7") == 0) {
            printf("Nhap ma chinh sach SCHOLARSHIP (mac dinh SCHOL_EXCELLENT): ");
            if (!read_line(buf1, sizeof(buf1))) break;
            list_scholarship_candidates(db, buf1[0] == '\0' ? "SCHOL_EXCELLENT" : buf1);
        } else if (strcmp(choice, "8") == 0) {
            printf("Nhap batch_code (vd BATCH_01): ");
            if (!read_line(buf1, sizeof(buf1))) break;
            printf("Nhap ma chinh sach (mac dinh SCHOL_EXCELLENT): ");
            if (!read_line(buf2, sizeof(buf2))) break;
            run_assessment_batch(db, buf1, buf2[0] == '\0' ? "SCHOL_EXCELLENT" : buf2);
        } else if (strcmp(choice, "9") == 0) {
            printf("Nhap batch_code can xem: ");
            if (!read_line(buf1, sizeof(buf1))) break;
            show_assessment_history(db, buf1);
        } else if (strcmp(choice, "10") == 0) {
            report_by_department(db);
        } else {
            puts("[LOI] Lua chon khong hop le.");
        }
    }

    db_disconnect(db);
    puts("Da dong ket noi MySQL. Ket thuc chuong trinh.");
    return 0;
}
