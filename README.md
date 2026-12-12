# CampusHub – College Management System

CampusHub is a full-stack college management web application designed to manage student academic records, attendance, projects, activities, faculty information and student profiles through a centralized dashboard.

The application uses a C++ backend built with the Drogon framework, a MySQL relational database and a JavaScript-based frontend.

## Features

- **Authentication:** Student login and JWT-based authentication.
- **Dashboard:** Displays academic performance, attendance, projects and activities.
- **Academics:** View examination marks and subject details.
- **Attendance:** Track subject-wise and overall attendance.
- **Projects:** Add and manage student project records.
- **Activities:** Record extracurricular and college activities.
- **Faculty:** View faculty information.
- **Student Profile:** View and update personal and academic information.

## Technology Stack

| Component | Technology |
|---|---|
| Backend | C++ |
| Backend Framework | Drogon |
| Database | MySQL |
| Frontend | HTML, CSS, JavaScript |
| Authentication | JSON Web Token (JWT) |
| Password Security | PBKDF2 with OpenSSL |
| Build System | CMake |
| Version Control | Git and GitHub |

## Project Architecture

The application follows a frontend-backend-database architecture.

1. The frontend sends HTTP requests to the backend.
2. The C++ backend processes requests through REST API controllers.
3. Authentication middleware validates JWT tokens for protected endpoints.
4. The backend communicates with MySQL to retrieve or modify records.
5. JSON responses are returned to the frontend.

## Project Structure

```text
CampusHub/
├── backend/
│   ├── config/
│   ├── controllers/
│   ├── main.cpp
│   └── CMakeLists.txt
│
├── database/
│   ├── schema.sql
│   └── seed.sql
│
├── frontend/
│   ├── css/
│   │   └── style.css
│   ├── js/
│   │   └── app.js
│   ├── pages/
│   └── index.html
│
├── .gitignore
└── README.md
```

## Database

CampusHub uses MySQL with relational tables for:

- Users
- Students
- Faculty
- Departments
- Subjects
- Enrollments
- Marks
- Attendance
- Projects
- Activities

Database setup scripts are available in the `database/` directory.

## Authentication and Security

- JWT-based authentication for protected API endpoints.
- Password hashing using PBKDF2 and OpenSSL.
- AuthFilter middleware for validating access tokens.
- Prepared database queries through Drogon ORM.
- Local configuration and credentials excluded from version control.

## Running the Project

### 1. Clone the repository

```bash
git clone https://github.com/parag1916/CampusHub.git
cd CampusHub
```

### 2. Set up the database

Create the MySQL database and execute:

```bash
mysql -u root -p < database/schema.sql
mysql -u root -p < database/seed.sql
```

### 3. Configure the backend

Create a local configuration file using the example:

```bash
cp backend/config/config.example.json backend/config/config.local.json
```

Update the local configuration with your MySQL credentials.

Do not commit `config.local.json` or expose your database password.

### 4. Build the backend

Configure CMake with your installed Drogon, MariaDB Connector/C and OpenSSL dependencies.

Example for the development environment:

```bash
cmake -S backend -B backend/build \
-DCMAKE_PREFIX_PATH="$HOME/local/drogon-mysql;/usr/local/opt/mariadb-connector-c;/usr/local/opt/openssl@3" \
-DCMAKE_BUILD_TYPE=Release

cmake --build backend/build -j2
```

### 5. Start the backend

Set a JWT secret and start the backend:

```bash
export CAMPUSHUB_JWT_SECRET="$(openssl rand -hex 32)"
./backend/build/CampusHubBackend
```

### 6. Start the frontend

Open another terminal window:

```bash
python3 -m http.server 5500 --directory frontend
```

Open the application:

```text
http://localhost:5500
```

## API Overview

| Method | Endpoint | Purpose |
|---|---|---|
| GET | `/api/health` | Check backend status |
| GET | `/api/db-health` | Check database connection |
| POST | `/api/login` | Student login |
| GET | `/api/students` | Retrieve student records |
| POST | `/api/students` | Register a student |
| GET | `/api/academics` | Retrieve academic records |
| GET | `/api/attendance` | Retrieve attendance |
| GET / POST | `/api/projects` | Retrieve and add projects |
| GET / POST | `/api/activities` | Retrieve and add activities |
| GET | `/api/faculty` | Retrieve faculty records |
| GET / PUT | `/api/profile` | Retrieve and update profile |

Protected endpoints require a valid JWT in the Authorization header.

## Future Improvements

- Faculty and administrator dashboards.
- Role-based access control.
- Timetable and examination scheduling.
- Notifications and announcements.
- File uploads for academic documents.
- Deployment to a cloud hosting platform.
- Automated testing and API documentation.

## Author

**Parag Patil**

Computer Science and Engineering

GitHub: https://github.com/parag1916

---

*CampusHub is an academic software development project built to explore full-stack development, C++, REST APIs, database management and authentication.*