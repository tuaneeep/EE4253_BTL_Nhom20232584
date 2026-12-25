#ifndef DB_H
#define DB_H

#include <mysql.h>
#include <stddef.h>

/* Ket noi MySQL bang file cau hinh db.cnf (khong hardcode mat khau). */
MYSQL *db_connect_from_config(const char *config_path);

/* Dong ket noi an toan. */
void db_disconnect(MYSQL *db);

/* Doc mot dong tu stdin, bo ky tu xuong dong \r\n. */
int read_line(char *buf, size_t size);

/* Kiem tra ma sinh vien hop le: chi gom 1-5 chu so (khop student.ID VARCHAR(5)). */
int is_valid_student_id(const char *id);

#endif
