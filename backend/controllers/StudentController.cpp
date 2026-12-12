
#include "StudentController.h"

#include <openssl/evp.h>
#include <openssl/rand.h>

#include <array>
#include <string>
#include <stdexcept>

using namespace drogon;

// ==========================================
// PASSWORD HASHING
// PBKDF2-HMAC-SHA256
// ==========================================

static std::string toHex(
    const unsigned char* data,
    size_t length)
{
    const char* digits = "0123456789abcdef";

    std::string output;

    for (size_t i = 0; i < length; i++)
    {
        output += digits[data[i] >> 4];
        output += digits[data[i] & 0x0F];
    }

    return output;
}

static std::string hashPassword(
    const std::string& password)
{
    constexpr int iterations = 600000;

    std::array<unsigned char, 16> salt{};
    std::array<unsigned char, 32> hash{};

    if (RAND_bytes(
            salt.data(),
            static_cast<int>(salt.size())) != 1)
    {
        throw std::runtime_error(
            "Salt generation failed"
        );
    }

    if (PKCS5_PBKDF2_HMAC(
            password.c_str(),
            static_cast<int>(password.size()),
            salt.data(),
            static_cast<int>(salt.size()),
            iterations,
            EVP_sha256(),
            static_cast<int>(hash.size()),
            hash.data()) != 1)
    {
        throw std::runtime_error(
            "Password hashing failed"
        );
    }

    return "pbkdf2_sha256$" +
           std::to_string(iterations) + "$" +
           toHex(salt.data(), salt.size()) + "$" +
           toHex(hash.data(), hash.size());
}

// ==========================================
// GET ALL STUDENTS
// GET /api/students
// ==========================================

void StudentController::list(
    const HttpRequestPtr&,
    std::function<void(const HttpResponsePtr&)>&& callback)
{
    auto db = app().getDbClient();

    db->execSqlAsync(
        "SELECT student_id, user_id, prn, full_name, "
        "COALESCE(phone, '') AS phone, "
        "COALESCE(department_id, 0) AS department_id, "
        "COALESCE(admission_year, 0) AS admission_year, "
        "COALESCE(current_semester, 0) AS current_semester "
        "FROM students ORDER BY student_id",

        [callback](const orm::Result& result)
        {
            Json::Value students(Json::arrayValue);

            for (const auto& row : result)
            {
                Json::Value student;

                student["student_id"] =
                    row["student_id"].as<int>();

                student["user_id"] =
                    row["user_id"].as<int>();

                student["prn"] =
                    row["prn"].as<std::string>();

                student["full_name"] =
                    row["full_name"].as<std::string>();

                student["phone"] =
                    row["phone"].as<std::string>();

                student["department_id"] =
                    row["department_id"].as<int>();

                student["admission_year"] =
                    row["admission_year"].as<int>();

                student["current_semester"] =
                    row["current_semester"].as<int>();

                students.append(student);
            }

            Json::Value response;

            response["status"] = "success";
            response["count"] =
                static_cast<int>(students.size());

            response["data"] = students;

            callback(
                HttpResponse::newHttpJsonResponse(response)
            );
        },

        [callback](const orm::DrogonDbException& error)
        {
            LOG_ERROR << "Student query error: "
                      << error.base().what();

            Json::Value response;

            response["status"] = "error";
            response["message"] =
                "Unable to fetch students";

            auto httpResponse =
                HttpResponse::newHttpJsonResponse(response);

            httpResponse->setStatusCode(
                k500InternalServerError
            );

            callback(httpResponse);
        }
    );
}

// ==========================================
// GET STUDENT BY ID
// GET /api/students/{id}
// ==========================================

void StudentController::getById(
    const HttpRequestPtr&,
    std::function<void(const HttpResponsePtr&)>&& callback,
    int studentId)
{
    auto db = app().getDbClient();

    db->execSqlAsync(
        "SELECT student_id, user_id, prn, full_name, "
        "COALESCE(phone, '') AS phone, "
        "COALESCE(department_id, 0) AS department_id, "
        "COALESCE(admission_year, 0) AS admission_year, "
        "COALESCE(current_semester, 0) AS current_semester "
        "FROM students WHERE student_id = ? LIMIT 1",

        [callback](const orm::Result& result)
        {
            if (result.size() == 0)
            {
                Json::Value response;

                response["status"] = "error";
                response["message"] = "Student not found";

                auto httpResponse =
                    HttpResponse::newHttpJsonResponse(response);

                httpResponse->setStatusCode(k404NotFound);

                callback(httpResponse);
                return;
            }

            const auto& row = result[0];

            Json::Value student;

            student["student_id"] =
                row["student_id"].as<int>();

            student["user_id"] =
                row["user_id"].as<int>();

            student["prn"] =
                row["prn"].as<std::string>();

            student["full_name"] =
                row["full_name"].as<std::string>();

            student["phone"] =
                row["phone"].as<std::string>();

            student["department_id"] =
                row["department_id"].as<int>();

            student["admission_year"] =
                row["admission_year"].as<int>();

            student["current_semester"] =
                row["current_semester"].as<int>();

            Json::Value response;

            response["status"] = "success";
            response["data"] = student;

            callback(
                HttpResponse::newHttpJsonResponse(response)
            );
        },

        [callback](const orm::DrogonDbException& error)
        {
            LOG_ERROR << "Student query error: "
                      << error.base().what();

            Json::Value response;

            response["status"] = "error";
            response["message"] =
                "Unable to fetch student";

            auto httpResponse =
                HttpResponse::newHttpJsonResponse(response);

            httpResponse->setStatusCode(
                k500InternalServerError
            );

            callback(httpResponse);
        },

        studentId
    );
}

// ==========================================
// CREATE STUDENT
// POST /api/students
// ==========================================

void StudentController::create(
    const HttpRequestPtr& request,
    std::function<void(const HttpResponsePtr&)>&& callback)
{
    auto json = request->getJsonObject();

    // Validate required fields
    if (!json ||
        !(*json).isMember("full_name") ||
        !(*json).isMember("email") ||
        !(*json).isMember("prn") ||
        !(*json).isMember("password") ||
        !(*json)["full_name"].isString() ||
        !(*json)["email"].isString() ||
        !(*json)["prn"].isString() ||
        !(*json)["password"].isString())
    {
        Json::Value response;

        response["status"] = "error";
        response["message"] =
            "Valid full_name, email, prn and password are required";

        auto httpResponse =
            HttpResponse::newHttpJsonResponse(response);

        httpResponse->setStatusCode(k400BadRequest);

        callback(httpResponse);
        return;
    }

    std::string name =
        (*json)["full_name"].asString();

    std::string email =
        (*json)["email"].asString();

    std::string prn =
        (*json)["prn"].asString();

    std::string password =
        (*json)["password"].asString();

    std::string phone =
        (*json).get("phone", "").asString();

    int departmentId =
        (*json).get("department_id", 0).asInt();

    int admissionYear =
        (*json).get("admission_year", 0).asInt();

    int semester =
        (*json).get("current_semester", 0).asInt();

    // Validate input
    if (name.empty() ||
        email.empty() ||
        prn.empty() ||
        password.size() < 8 ||
        password.size() > 128)
    {
        Json::Value response;

        response["status"] = "error";
        response["message"] =
            "Invalid input. Password must contain 8-128 characters.";

        auto httpResponse =
            HttpResponse::newHttpJsonResponse(response);

        httpResponse->setStatusCode(k400BadRequest);

        callback(httpResponse);
        return;
    }

    // Generate secure password hash
    std::string passwordHash;

    try
    {
        passwordHash = hashPassword(password);
    }
    catch (const std::exception& error)
    {
        LOG_ERROR << "Password hashing error: "
                  << error.what();

        Json::Value response;

        response["status"] = "error";
        response["message"] =
            "Unable to process registration";

        auto httpResponse =
            HttpResponse::newHttpJsonResponse(response);

        httpResponse->setStatusCode(
            k500InternalServerError
        );

        callback(httpResponse);
        return;
    }

    auto db = app().getDbClient();

    // Start database transaction
    db->newTransactionAsync(
        [=](const std::shared_ptr<orm::Transaction>& trans)
        {
            if (!trans)
            {
                Json::Value response;

                response["status"] = "error";
                response["message"] =
                    "Unable to start database transaction";

                auto httpResponse =
                    HttpResponse::newHttpJsonResponse(response);

                httpResponse->setStatusCode(
                    k500InternalServerError
                );

                callback(httpResponse);
                return;
            }

            // Respond only after transaction completion
            trans->setCommitCallback(
                [callback](bool committed)
                {
                    Json::Value response;

                    if (committed)
                    {
                        response["status"] = "success";
                        response["message"] =
                            "Student registered successfully";

                        callback(
                            HttpResponse::newHttpJsonResponse(response)
                        );
                    }
                    else
                    {
                        response["status"] = "error";
                        response["message"] =
                            "Student registration failed";

                        auto httpResponse =
                            HttpResponse::newHttpJsonResponse(response);

                        httpResponse->setStatusCode(
                            k500InternalServerError
                        );

                        callback(httpResponse);
                    }
                }
            );

            // First create user account
            trans->execSqlAsync(
                "INSERT INTO users "
                "(role, password_hash, email) "
                "VALUES ('student', ?, ?)",

                [=](const orm::Result& userResult)
                {
                    int userId =
                        static_cast<int>(userResult.insertId());

                    // Then create student profile
                    trans->execSqlAsync(
                        "INSERT INTO students "
                        "(user_id, prn, full_name, phone, "
                        "department_id, admission_year, "
                        "current_semester) "
                        "VALUES (?, ?, ?, ?, NULLIF(?, 0), "
                        "NULLIF(?, 0), NULLIF(?, 0))",

                        [](const orm::Result&)
                        {
                            // Transaction commits on completion.
                        },

                        [=](const orm::DrogonDbException& error)
                        {
                            LOG_ERROR << "Student insert error: "
                                      << error.base().what();

                            trans->rollback();
                        },

                        userId,
                        prn,
                        name,
                        phone,
                        departmentId,
                        admissionYear,
                        semester
                    );
                },

                [=](const orm::DrogonDbException& error)
                {
                    LOG_ERROR << "User insert error: "
                              << error.base().what();

                    trans->rollback();
                },

                passwordHash,
                email
            );
        }
    );
}

