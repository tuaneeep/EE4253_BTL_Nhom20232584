-- EE4253 - BTL Nhom 01 - De 10: Canh bao hoc tap va xet hoc bong theo quy tac
-- Tep 04: Schema mo rong (KHONG thay doi cau truc, khoa hay kieu du lieu cac bang core).

USE university_btl_nhom20232584;

-- Bang 1: academic_policy
-- Luu cac nguong / quy tac canh bao hoc tap va xet hoc bong.
CREATE TABLE IF NOT EXISTS academic_policy (
    policy_id    INT AUTO_INCREMENT PRIMARY KEY,
    policy_code  VARCHAR(20) NOT NULL,
    policy_name  VARCHAR(100) NOT NULL,
    policy_type  ENUM('WARNING', 'SCHOLARSHIP') NOT NULL,
    min_gpa      DECIMAL(3,2) NULL,
    max_gpa      DECIMAL(3,2) NULL,
    min_credits  INT NOT NULL DEFAULT 0,
    is_active    TINYINT(1) NOT NULL DEFAULT 1,
    description  VARCHAR(255) NULL,
    updated_at   TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
                 ON UPDATE CURRENT_TIMESTAMP,
    UNIQUE KEY uq_policy_code (policy_code),
    CONSTRAINT chk_min_gpa_range CHECK (min_gpa IS NULL OR (min_gpa >= 0.00 AND min_gpa <= 4.00)),
    CONSTRAINT chk_max_gpa_range CHECK (max_gpa IS NULL OR (max_gpa >= 0.00 AND max_gpa <= 4.00)),
    CONSTRAINT chk_gpa_order CHECK (min_gpa IS NULL OR max_gpa IS NULL OR min_gpa <= max_gpa),
    CONSTRAINT chk_min_credits CHECK (min_credits >= 0),
    CONSTRAINT chk_is_active CHECK (is_active IN (0, 1))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- Bang 2: student_assessment
-- Luu ket qua tung dot danh gia (chay bang transaction COMMIT / ROLLBACK).
CREATE TABLE IF NOT EXISTS student_assessment (
    assessment_id  INT AUTO_INCREMENT PRIMARY KEY,
    batch_code     VARCHAR(30) NOT NULL,
    student_id     VARCHAR(5) NOT NULL,
    policy_id      INT NOT NULL,
    computed_gpa   DECIMAL(3,2) NOT NULL,
    graded_credits INT NOT NULL,
    course_count   INT NOT NULL,
    result_status  ENUM('WARNING', 'SCHOLARSHIP', 'NORMAL') NOT NULL,
    evaluated_at   TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY uq_batch_student_policy (batch_code, student_id, policy_id),
    CONSTRAINT fk_assessment_student
        FOREIGN KEY (student_id) REFERENCES student(ID)
        ON DELETE CASCADE,
    CONSTRAINT fk_assessment_policy
        FOREIGN KEY (policy_id) REFERENCES academic_policy(policy_id)
        ON DELETE RESTRICT,
    CONSTRAINT chk_computed_gpa CHECK (computed_gpa >= 0.00 AND computed_gpa <= 4.00),
    CONSTRAINT chk_graded_credits CHECK (graded_credits >= 0),
    CONSTRAINT chk_course_count CHECK (course_count >= 0)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
