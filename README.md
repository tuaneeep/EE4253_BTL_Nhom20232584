# EE4253 — Bài Tập Lớn Cơ Sở Dữ Liệu (Đề 10)

## Cảnh báo học tập và xét học bổng theo quy tắc

Ứng dụng **console (CLI) bằng ngôn ngữ C** kết nối **MySQL 8.x** trên bộ dữ liệu **University Large** (schema riêng: `university_btl_nhom20232584`).

Dự án cho phép phòng đào tạo / cố vấn học tập:
- **Cấu hình linh hoạt** các ngưỡng cảnh báo học tập và học bổng (`academic_policy`) thay vì viết cứng trong code.
- **Tính GPA tích lũy chuẩn** theo trọng số tín chỉ từ `takes` + `course` (dùng `TRIM(grade)`, **không** dùng `student.tot_cred` làm GPA).
- **Xuất danh sách** sinh viên thuộc diện cảnh báo học tập và ứng viên học bổng.
- **Chạy đợt đánh giá theo Transaction** (`COMMIT` khi thành công, `ROLLBACK` khi lỗi trùng `batch_code` hoặc chính sách không hợp lệ) và lưu lịch sử vào `student_assessment`.
- **Thống kê theo khoa** bằng `GROUP BY` / `LEFT JOIN`.

---

## 1. Thành viên nhóm (`BTL_Nhom20232584`)

| MSSV | Họ và tên | Vai trò | Truy vấn | File phụ trách |
|---|---|---|---|---|
| `20232584` | Nguyễn Phi Long | Nhóm trưởng | `Q01`, `Q02` | `src/policy.c`, `include/policy.h` |
| `20232600` | Đỗ Hữu Tuấn | Thành viên | `Q03`, `Q04` | `src/assessment.c`, `include/assessment.h` |
| `20232583` | Nguyễn Văn Linh | Thành viên | `Q05`, `Q06` | `src/assessment.c`, `src/report.c`, `include/report.h` |

*(Dùng chung: `src/db.c`, `include/db.h`, `src/main.c`.)*

---

## 2. Cấu trúc thư mục

```text
BTL_Nhom20232584/
├── README.md                  # Trang giới thiệu dự án (hiển thị trên GitHub)
├── README.txt                 # Hướng dẫn nộp bài theo mẫu EE4253
├── REPORT.docx                # Báo cáo bài tập lớn
├── slides.pptx                # Slide bảo vệ (tối đa 4 slide)
├── team.json                  # Thông tin nhóm & thành viên
├── member_work.csv            # Bảng phân công theo truy vấn Q01–Q06
├── test_matrix.csv            # Ma trận kiểm thử T01–T09 (PASS)
├── db.cnf.example             # Mẫu cấu hình kết nối (KHÔNG chứa mật khẩu thật)
├── Build-Windows.ps1          # Script biên dịch C trên Windows (w64devkit)
├── Run-Windows.ps1            # Script chạy ứng dụng trên Windows
├── sql/
│   ├── 01_create_database.sql         # Tạo schema university_btl_nhom20232584
│   ├── 02_DDL.sql                     # DDL gốc (giữ nguyên)
│   ├── 03_largeRelationsInsertFile.sql# Dữ liệu University Large gốc (giữ nguyên)
│   ├── 04_extra_schema.sql            # Bảng academic_policy & student_assessment
│   ├── 05_extra_data.sql              # 4 chính sách mẫu để kiểm thử
│   └── 06_test.sql                    # Các truy vấn kiểm tra mốc gốc & nghiệp vụ
├── include/                   # Các file header (.h)
├── src/                       # Mã nguồn C tách module (.c)
└── evidence/members/<MSSV>/   # Ảnh chụp minh chứng kiểm thử T01–T09
```

---

## 3. Quy tắc thiết kế & quy đổi điểm

### 2 bảng mở rộng (`sql/04_extra_schema.sql`)
- **`academic_policy`**: lưu ngưỡng cảnh báo (`WARNING`) và học bổng (`SCHOLARSHIP`), có `CHECK` ràng buộc `0 <= min_gpa <= max_gpa <= 4.00`, `min_credits >= 0`, `policy_code` `UNIQUE`.
- **`student_assessment`**: lưu kết quả từng đợt đánh giá, có `UNIQUE(batch_code, student_id, policy_id)` để chống chạy trùng đợt (cũng là điểm kích hoạt test `ROLLBACK` lỗi `1062`) và `FOREIGN KEY (policy_id) ... ON DELETE RESTRICT` để chặn xóa chính sách đang có lịch sử.

### Quy đổi `grade` sang thang điểm 4.0
Dữ liệu gốc `university_large` có khoảng trắng cuối (ví dụ `'A '`, `'B '`, `'C '`), nên toàn bộ truy vấn đều dùng **`TRIM(takes.grade)`**:

| Grade | `A+`, `A` | `A-` | `B+` | `B` | `B-` | `C+` | `C` | `C-` | `D+` | `D` | `D-` | `F` | Khác / `NULL` |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Điểm | `4.0` | `3.7` | `3.3` | `3.0` | `2.7` | `2.3` | `2.0` | `1.7` | `1.3` | `1.0` | `0.7` | `0.0` | Bỏ qua |

$$\text{GPA} = \frac{\sum (\text{course.credits} \times \text{grade\_point})}{\sum \text{course.credits}}$$

> **Mốc đối chiếu dữ liệu gốc:** sinh viên `ID = '123'` (`Wingb`, khoa `Civil Eng.`) có `tot_cred = 86`, nhưng tổng tín chỉ có điểm trong `takes` là **`44`** (13 lượt đăng ký) và GPA tính đúng là **`2.89`**.

---

## 4. Hướng dẫn cài đặt & chạy nhanh (Windows)

### Yêu cầu
- **MySQL Server 8.0 / 8.4** (có sẵn thư mục `include\mysql.h` và `lib\libmysql.dll`)
- **w64devkit x64 2.11.0** giải nén tại `C:\tools\w64devkit`
- **PowerShell** và **Visual Studio Code** (tùy chọn)

### Bước 1: Tạo cơ sở dữ liệu
Mở PowerShell tại thư mục `BTL_Nhom20232584`, đăng nhập MySQL (`mysql -u csdl -p` hoặc `root`) rồi chạy đúng thứ tự:

```sql
SOURCE sql/01_create_database.sql;
SOURCE sql/02_DDL.sql;
SOURCE sql/03_largeRelationsInsertFile.sql;
SOURCE sql/04_extra_schema.sql;
SOURCE sql/05_extra_data.sql;
SOURCE sql/06_test.sql;
```

### Bước 2: Tạo file cấu hình cục bộ `db.cnf`
```powershell
Copy-Item db.cnf.example db.cnf
notepad db.cnf
```
Thay `THAY_BANG_MAT_KHAU_CUA_BAN` bằng mật khẩu MySQL của máy bạn. *(File `db.cnf` đã nằm trong `.gitignore`, **không bao giờ** push lên Git.)*

### Bước 3: Build và chạy
```powershell
$env:MYSQL_HOME = "C:\Program Files\MySQL\MySQL Server 8.0"   # đổi sang 8.4 nếu máy cài bản 8.4
powershell -ExecutionPolicy Bypass -File .\Build-Windows.ps1
powershell -ExecutionPolicy Bypass -File .\Run-Windows.ps1
```

> **Ghi chú:** `Build-Windows.ps1` và `Run-Windows.ps1` dùng đường dẫn tương đối để tránh lỗi Unicode trên Windows (`ld.exe` / `fopen()` khi thư mục cha có dấu tiếng Việt). `src/db.c` tự phân tích `db.cnf` và bỏ qua UTF-8 BOM.

---

## 5. Các chức năng trong menu

1. `[Long - Q01]` Xem danh sách chính sách (`academic_policy`)
2. `[Long - Q01]` Thêm chính sách mới (prepared statement, bắt lỗi trùng mã `1062`)
3. `[Long - Q01]` Cập nhật ngưỡng/trạng thái chính sách
4. `[Long - Q02]` Xóa chính sách (bắt lỗi khóa ngoại `1451` `RESTRICT`)
5. `[Tuấn - Q03]` Tra cứu GPA sinh viên từ `takes` + `course` (prepared statement)
6. `[Tuấn - Q03]` Danh sách sinh viên cảnh báo học tập (`WARN_LOW_GPA` ≤ `2.50`)
7. `[Tuấn - Q04]` Danh sách ứng viên học bổng (`SCHOL_EXCELLENT` ≥ `3.60`)
8. `[Linh - Q05]` Chạy đợt đánh giá (**Transaction `COMMIT` / `ROLLBACK`**)
9. `[Linh - Q05]` Xem lịch sử đợt đánh giá (`student_assessment`)
10. `[Linh - Q06]` Báo cáo thống kê GPA / cảnh báo / học bổng theo khoa (`GROUP BY`)

---

## 6. Kết quả kiểm thử tóm tắt (`T01–T09`)

Chi tiết đầy đủ nằm trong [`test_matrix.csv`](test_matrix.csv) và ảnh chụp trong `evidence/members/`:
- `T01`–`T02`: Hiển thị đúng 4 chính sách mẫu; thêm `TEST_POL` thành công (`PASS`).
- `T03`: Xóa `SCHOL_EXCELLENT` sau khi đã chạy batch bị chặn đúng lỗi khóa ngoại `1451` (`PASS`).
- `T04`: SV `123` → `Wingb | Civil Eng. | 44 tín chỉ | GPA 2.89` (`PASS`).
- `T05`–`T06`: Xuất đúng danh sách cảnh báo (`WARN_LOW_GPA`) và 2 ứng viên học bổng `SCHOL_EXCELLENT`: `19362` (`3.67`), `98619` (`3.64`) (`PASS`).
- `T07`–`T08`: `BATCH_01` `COMMIT` thành công; chạy lại trùng `BATCH_01` lỗi `1062` và `ROLLBACK` an toàn (`PASS`).
- `T09`: Báo cáo đủ **20 khoa** với GPA trung bình và số lượng cảnh báo/học bổng (`PASS`).
