-- EE4253 - BTL Nhom 01 - De 10
-- Tep 06: Cac truy van kiem thu du lieu goc, bang mo rong va nghiep vu chinh.
-- Quy doi grade sang thang 4.0 (dung TRIM vi du lieu goc co khoang trang cuoi nhu 'A ', 'B ', 'C '):
--   A+, A -> 4.0 | A- -> 3.7
--   B+    -> 3.3 | B  -> 3.0 | B- -> 2.7
--   C+    -> 2.3 | C  -> 2.0 | C- -> 1.7
--   D+    -> 1.3 | D  -> 1.0 | D- -> 0.7
--   F     -> 0.0 | NULL/khac -> bo qua khi tinh GPA
-- KHONG dung student.tot_cred lam GPA.

USE university_btl_nhom20232584;

-- 1. Kiem tra du lieu goc (moc bat buoc: Wingb, Civil Eng., so_dang_ky = 13)
SELECT ID, name, dept_name, tot_cred
FROM student
WHERE ID = '123';

SELECT COUNT(*) AS so_dang_ky
FROM takes
WHERE ID = '123';

-- 2. Kiem tra cac gia tri grade thuc te trong takes
SELECT TRIM(grade) AS grade_trimmed, COUNT(*) AS so_luot
FROM takes
GROUP BY TRIM(grade)
ORDER BY grade_trimmed;

-- 3. Kiem tra bang mo rong academic_policy
SELECT policy_id, policy_code, policy_name, policy_type, min_gpa, max_gpa, min_credits, is_active
FROM academic_policy
ORDER BY policy_type, policy_code;

-- 4. Q03 (Tuan): Tinh GPA & tin chi cho sinh vien 123 (JOIN takes + course + student)
SELECT
    s.ID,
    s.name,
    s.dept_name,
    COUNT(CASE WHEN TRIM(t.grade) IN ('A+','A','A-','B+','B','B-','C+','C','C-','D+','D','D-','F') THEN 1 END) AS so_luot_co_diem,
    SUM(CASE WHEN TRIM(t.grade) IN ('A+','A','A-','B+','B','B-','C+','C','C-','D+','D','D-','F') THEN c.credits ELSE 0 END) AS graded_credits,
    ROUND(
        SUM(c.credits * CASE TRIM(t.grade)
            WHEN 'A+' THEN 4.0 WHEN 'A'  THEN 4.0 WHEN 'A-' THEN 3.7
            WHEN 'B+' THEN 3.3 WHEN 'B'  THEN 3.0 WHEN 'B-' THEN 2.7
            WHEN 'C+' THEN 2.3 WHEN 'C'  THEN 2.0 WHEN 'C-' THEN 1.7
            WHEN 'D+' THEN 1.3 WHEN 'D'  THEN 1.0 WHEN 'D-' THEN 0.7
            WHEN 'F'  THEN 0.0
            ELSE NULL END) /
        NULLIF(SUM(CASE WHEN TRIM(t.grade) IN ('A+','A','A-','B+','B','B-','C+','C','C-','D+','D','D-','F') THEN c.credits ELSE 0 END), 0),
        2
    ) AS computed_gpa
FROM student s
JOIN takes t  ON s.ID = t.ID
JOIN course c ON t.course_id = c.course_id
WHERE s.ID = '123'
GROUP BY s.ID, s.name, s.dept_name;

-- 5. Q03 (Tuan): Danh sach sinh vien CANH BAO HOC TAP theo chinh sach WARN_LOW_GPA (lay top 15)
WITH student_gpa AS (
    SELECT
        s.ID,
        s.name,
        s.dept_name,
        SUM(CASE WHEN TRIM(t.grade) IN ('A+','A','A-','B+','B','B-','C+','C','C-','D+','D','D-','F') THEN c.credits ELSE 0 END) AS graded_credits,
        ROUND(
            SUM(c.credits * CASE TRIM(t.grade)
                WHEN 'A+' THEN 4.0 WHEN 'A'  THEN 4.0 WHEN 'A-' THEN 3.7
                WHEN 'B+' THEN 3.3 WHEN 'B'  THEN 3.0 WHEN 'B-' THEN 2.7
                WHEN 'C+' THEN 2.3 WHEN 'C'  THEN 2.0 WHEN 'C-' THEN 1.7
                WHEN 'D+' THEN 1.3 WHEN 'D'  THEN 1.0 WHEN 'D-' THEN 0.7
                WHEN 'F'  THEN 0.0
                ELSE NULL END) /
            NULLIF(SUM(CASE WHEN TRIM(t.grade) IN ('A+','A','A-','B+','B','B-','C+','C','C-','D+','D','D-','F') THEN c.credits ELSE 0 END), 0),
            2
        ) AS computed_gpa
    FROM student s
    JOIN takes t  ON s.ID = t.ID
    JOIN course c ON t.course_id = c.course_id
    GROUP BY s.ID, s.name, s.dept_name
)
SELECT sg.ID, sg.name, sg.dept_name, sg.graded_credits, sg.computed_gpa
FROM student_gpa sg
JOIN academic_policy p ON p.policy_code = 'WARN_LOW_GPA'
WHERE sg.graded_credits >= p.min_credits
  AND sg.computed_gpa <= p.max_gpa
ORDER BY sg.computed_gpa ASC, sg.ID ASC
LIMIT 15;

-- 6. Q04 (Tuan): Danh sach ung vien HOC BONG theo chinh sach SCHOL_EXCELLENT (lay top 15)
WITH student_gpa AS (
    SELECT
        s.ID,
        s.name,
        s.dept_name,
        SUM(CASE WHEN TRIM(t.grade) IN ('A+','A','A-','B+','B','B-','C+','C','C-','D+','D','D-','F') THEN c.credits ELSE 0 END) AS graded_credits,
        ROUND(
            SUM(c.credits * CASE TRIM(t.grade)
                WHEN 'A+' THEN 4.0 WHEN 'A'  THEN 4.0 WHEN 'A-' THEN 3.7
                WHEN 'B+' THEN 3.3 WHEN 'B'  THEN 3.0 WHEN 'B-' THEN 2.7
                WHEN 'C+' THEN 2.3 WHEN 'C'  THEN 2.0 WHEN 'C-' THEN 1.7
                WHEN 'D+' THEN 1.3 WHEN 'D'  THEN 1.0 WHEN 'D-' THEN 0.7
                WHEN 'F'  THEN 0.0
                ELSE NULL END) /
            NULLIF(SUM(CASE WHEN TRIM(t.grade) IN ('A+','A','A-','B+','B','B-','C+','C','C-','D+','D','D-','F') THEN c.credits ELSE 0 END), 0),
            2
        ) AS computed_gpa
    FROM student s
    JOIN takes t  ON s.ID = t.ID
    JOIN course c ON t.course_id = c.course_id
    GROUP BY s.ID, s.name, s.dept_name
)
SELECT sg.ID, sg.name, sg.dept_name, sg.graded_credits, sg.computed_gpa
FROM student_gpa sg
JOIN academic_policy p ON p.policy_code = 'SCHOL_EXCELLENT'
WHERE sg.graded_credits >= p.min_credits
  AND sg.computed_gpa >= p.min_gpa
ORDER BY sg.computed_gpa DESC, sg.graded_credits DESC, sg.ID ASC
LIMIT 15;

-- 7. Q06 (Linh): Thong ke GPA trung binh theo khoa (GROUP BY)
WITH student_gpa AS (
    SELECT
        s.ID,
        s.dept_name,
        SUM(CASE WHEN TRIM(t.grade) IN ('A+','A','A-','B+','B','B-','C+','C','C-','D+','D','D-','F') THEN c.credits ELSE 0 END) AS graded_credits,
        SUM(c.credits * CASE TRIM(t.grade)
            WHEN 'A+' THEN 4.0 WHEN 'A'  THEN 4.0 WHEN 'A-' THEN 3.7
            WHEN 'B+' THEN 3.3 WHEN 'B'  THEN 3.0 WHEN 'B-' THEN 2.7
            WHEN 'C+' THEN 2.3 WHEN 'C'  THEN 2.0 WHEN 'C-' THEN 1.7
            WHEN 'D+' THEN 1.3 WHEN 'D'  THEN 1.0 WHEN 'D-' THEN 0.7
            WHEN 'F'  THEN 0.0
            ELSE NULL END) /
        NULLIF(SUM(CASE WHEN TRIM(t.grade) IN ('A+','A','A-','B+','B','B-','C+','C','C-','D+','D','D-','F') THEN c.credits ELSE 0 END), 0) AS gpa
    FROM student s
    JOIN takes t  ON s.ID = t.ID
    JOIN course c ON t.course_id = c.course_id
    GROUP BY s.ID, s.dept_name
)
SELECT
    d.dept_name,
    COUNT(sg.ID) AS so_sv_co_diem,
    ROUND(AVG(sg.gpa), 2) AS gpa_tb_khoa,
    SUM(CASE WHEN sg.gpa <= 2.50 AND sg.graded_credits >= 6 THEN 1 ELSE 0 END) AS so_sv_canh_bao,
    SUM(CASE WHEN sg.gpa >= 3.60 AND sg.graded_credits >= 12 THEN 1 ELSE 0 END) AS so_sv_hoc_bong
FROM department d
LEFT JOIN student_gpa sg ON d.dept_name = sg.dept_name
GROUP BY d.dept_name
ORDER BY d.dept_name;
