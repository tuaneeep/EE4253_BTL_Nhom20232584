-- EE4253 - BTL Nhom 01 - De 10
-- Tep 05: Du lieu gia lap cho bang academic_policy de kiem thu.
-- Luu y: Bo university_large chi co grade tu C- (1.7) den A+ (4.0),
-- nen cac nguong duoi day duoc thiet ke de tao du ca co ket qua va ca rong.

USE university_btl_nhom20232584;

INSERT INTO academic_policy
    (policy_code, policy_name, policy_type, min_gpa, max_gpa, min_credits, is_active, description)
VALUES
    ('WARN_LOW_GPA', 'Canh bao hoc tap - GPA thap', 'WARNING',
     0.00, 2.50, 6, 1,
     'Sinh vien co GPA tich luy <= 2.50 va toi thieu 6 tin chi da cham diem'),
    ('WARN_STRICT', 'Canh bao muc nghiem ngat (test rong)', 'WARNING',
     0.00, 1.00, 12, 0,
     'Chinh sach test truong hop khong co sinh vien nao vi pham'),
    ('SCHOL_EXCELLENT', 'Hoc bong xuat sac', 'SCHOLARSHIP',
     3.60, 4.00, 12, 1,
     'Sinh vien co GPA tich luy >= 3.60 va toi thieu 12 tin chi da cham diem'),
    ('SCHOL_MERIT', 'Hoc bong khuyen khich', 'SCHOLARSHIP',
     3.30, 4.00, 12, 1,
     'Sinh vien co GPA tich luy >= 3.30 va toi thieu 12 tin chi da cham diem')
AS new
ON DUPLICATE KEY UPDATE
    policy_name = new.policy_name,
    min_gpa     = new.min_gpa,
    max_gpa     = new.max_gpa,
    min_credits = new.min_credits,
    is_active   = new.is_active,
    description = new.description;
