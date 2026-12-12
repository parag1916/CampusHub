# CampusHub – Technical Documentation & Interview Preparation

## 1. Project Overview

**CampusHub** is a full-stack college management web application developed using C++, Drogon, MySQL, HTML, CSS, and JavaScript.

The application provides students with a centralized platform to access their academic records, attendance, projects, extracurricular activities, faculty information, and personal profile.

### Main objectives

- Centralize student-related academic information.
- Provide secure student authentication.
- Retrieve information from a relational database.
- Connect a C++ backend with a web-based frontend.
- Implement REST APIs for communication between application layers.

---

## 2. Technology Stack

| Technology | Purpose |
|---|---|
| C++20 | Backend programming language |
| Drogon 1.9.14 | C++ web framework |
| MySQL 9.5 | Relational database |
| HTML | Webpage structure |
| CSS | User interface styling |
| JavaScript | Frontend logic and API communication |
| OpenSSL | Cryptographic operations |
| JWT | Authentication tokens |
| PBKDF2 | Password hashing |
| CMake | Build configuration |
| Git | Version control |
| GitHub | Source code hosting |

### Why these technologies?

**C++:** Used to develop the backend and handle application logic.

**Drogon:** Provides HTTP routing, controllers, middleware/filter functionality, and asynchronous database operations.

**MySQL:** Stores structured information such as students, users, marks, attendance, and projects.

**JavaScript:** Handles frontend interactions and communicates with backend APIs.

**JWT:** Allows authenticated users to access protected resources.

---

## 3. Project Architecture

CampusHub follows a frontend–backend–database architecture.

```text
                STUDENT
                   |
                   v
             FRONTEND
          HTML + CSS + JS
                   |
                   | HTTP Requests
                   | JSON Responses
                   v
            C++ BACKEND
               DROGON
                   |
          +--------+--------+
          |        |        |
          v        v        v
      Controllers  Auth   Database
                   Filter  Operations
                             |
                             v
                         MYSQL DB
                             |
                             v
                      JSON Response
                             |
                             v