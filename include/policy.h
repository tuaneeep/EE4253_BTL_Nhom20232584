#ifndef POLICY_H
#define POLICY_H

#include <mysql.h>

/* Q01 (Long): Xem toan bo chinh sach trong academic_policy. */
void policy_list(MYSQL *db);

/* Q01 (Long): Them chinh sach moi bang prepared statement. */
void policy_add(MYSQL *db);

/* Q01 (Long): Cap nhat nguong GPA / tin chi / trang thai chinh sach. */
void policy_update(MYSQL *db);

/* Q02 (Long): Xoa chinh sach theo policy_code (co bat loi rang buoc FK). */
void policy_delete(MYSQL *db);

#endif
