#ifndef REPORT_H
#define REPORT_H

#include <mysql.h>

/* Q06 (Linh): Bao cao thong ke GPA trung binh, canh bao, hoc bong theo khoa (GROUP BY). */
void report_by_department(MYSQL *db);

#endif
