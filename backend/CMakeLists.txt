cmake_minimum_required(VERSION 3.20)

project(CampusHubBackend LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Drogon CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)

add_executable(CampusHubBackend
    main.cpp

    controllers/HealthController.cpp
    controllers/StudentController.cpp
    controllers/AuthController.cpp
    controllers/AuthFilter.cpp
    controllers/AcademicController.cpp
    controllers/AttendanceController.cpp
    controllers/ProjectController.cpp
    controllers/ActivitiesController.cpp
    controllers/FacultyController.cpp
    controllers/ProfileController.cpp
)

target_include_directories(CampusHubBackend PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(CampusHubBackend PRIVATE
    Drogon::Drogon
    OpenSSL::Crypto
)

target_compile_options(CampusHubBackend PRIVATE
    -Wall
    -Wextra
)
