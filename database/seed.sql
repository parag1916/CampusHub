
USE campushub_fresh;

-- 1. Departments
INSERT INTO departments (department_name, department_code)
VALUES
('Computer Science and Engineering', 'CSE'),
('Information Technology', 'IT'),
('Artificial Intelligence and Data Science', 'AIDS'),
('Electronics and Telecommunication', 'ENTC');

-- 2. Subjects
INSERT INTO subjects
(subject_code, subject_name, semester, department_id, credits)
VALUES
('CS501', 'Data Structures', 5, 1, 4),
('CS502', 'Database Management Systems', 5, 1, 4),
('CS503', 'Artificial Intelligence', 5, 1, 3),
('CS504', 'Computer Networks', 5, 1, 3),
('CS601', 'Machine Learning', 6, 1, 4),
('IT501', 'Web Technology', 5, 2, 4),
('AI501', 'Introduction to AI', 5, 3, 4);

-- 3. Verify departments
SELECT * FROM departments;

-- 4. Verify subjects
SELECT * FROM subjects;
