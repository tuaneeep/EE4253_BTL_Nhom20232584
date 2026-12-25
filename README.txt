EE4253 — README BÀI TẬP LỚN

1. THÔNG TIN NHÓM
Mã nhóm: Nhom20232584
Mã đề / tên đề: 10 / Cảnh báo học tập và xét học bổng theo quy tắc
Schema: university_btl_nhom20232584
Thành viên:
- 20232584 — Nguyễn Phi Long (Nhóm trưởng)
- 20232583 — Nguyễn Văn Linh
- 20232600 — Đỗ Hữu Tuấn
Commit hoặc phiên bản nộp: EE4253_BTL_Nhom20232584.zip

2. MÔI TRƯỜNG
Windows: Windows 10/11
Visual Studio Code: [điền phiên bản]
w64devkit / MinGW: [điền phiên bản]
MySQL Server: MySQL 8.0.x / 8.4.x
MySQL C API: C:\Program Files\MySQL\MySQL Server 8.0 (đặt biến MYSQL_HOME nếu khác mặc định)

3. TẠO LẠI CƠ SỞ DỮ LIỆU
1) Tạo schema riêng university_btl_nhom20232584.
2) Chạy theo thứ tự các tệp:
   - sql/01_create_database.sql
   - sql/02_DDL.sql
   - sql/03_largeRelationsInsertFile.sql
   - sql/04_extra_schema.sql
   - sql/05_extra_data.sql
   - sql/06_test.sql
3) Trong MySQL CLI (đứng tại thư mục BTL_Nhom20232584):
   SOURCE sql/01_create_database.sql;
   SOURCE sql/02_DDL.sql;
   SOURCE sql/03_largeRelationsInsertFile.sql;
   SOURCE sql/04_extra_schema.sql;
   SOURCE sql/05_extra_data.sql;
   SOURCE sql/06_test.sql;
4) Reset dữ liệu mở rộng khi cần: chỉ xóa bảng student_assessment, academic_policy rồi chạy lại 04 -> 05 (không chạy lại 03 lên dữ liệu đã sửa).

Lưu ý: Không sửa nội dung 02_DDL.sql và 03_largeRelationsInsertFile.sql. Không ghi mật khẩu vào README; cấu hình cục bộ để trong db.cnf (không nộp).

4. QUY ĐỔI GRADE SANG THANG ĐIỂM 4.0
Dùng TRIM(takes.grade) vì dữ liệu gốc có khoảng trắng cuối (ví dụ 'A ', 'B ', 'C '):
A+/A = 4.0 | A- = 3.7 | B+ = 3.3 | B = 3.0 | B- = 2.7
C+ = 2.3 | C = 2.0 | C- = 1.7 | D+ = 1.3 | D = 1.0 | D- = 0.7 | F = 0.0
GPA = SUM(course.credits * grade_point) / SUM(course.credits) trên các học phần có điểm hợp lệ.
Không sử dụng student.tot_cred làm GPA.

5. BUILD VÀ CHẠY CHƯƠNG TRÌNH C
1) Sao chép db.cnf.example thành db.cnf và điền cấu hình trên máy cá nhân.
2) Build: .\Build-Windows.ps1
3) Chạy: .\Run-Windows.ps1
4) Trước khi nộp: xóa db.cnf và thư mục build/.

6. PHÂN CÔNG VÀ MINH CHỨNG
Đóng góp chi tiết theo từng thành viên: REPORT.docx và member_work.csv.
Kết quả kiểm thử và minh chứng: test_matrix.csv và evidence/.
Slide trình bày nộp riêng dưới tên slides.pptx, tối đa 4 slide; bản sao được giữ trong thư mục này.
