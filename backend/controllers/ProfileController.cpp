#include "ProfileController.h"

#include <drogon/drogon.h>
#include <json/json.h>

#include <memory>
#include <string>

using namespace drogon;

void ProfileController::getProfile(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback)
{
    // AuthFilter stores userId as a string.
    int userId = std::stoi(
        req->attributes()->get<std::string>("userId")
    );

    auto cb = std::make_shared<
        std::function<void(const HttpResponsePtr &)>>(
            std::move(callback)
        );

    app().getDbClient()->execSqlAsync(
        "SELECT s.student_id, s.full_name, s.prn, "
        "COALESCE(s.phone, '') AS phone, "
        "COALESCE(s.department_id, 0) AS department_id, "
        "COALESCE(s.admission_year, 0) AS admission_year, "
        "COALESCE(s.current_semester, 0) AS current_semester, "
        "u.email "
        "FROM students s "
        "JOIN users u ON s.user_id = u.user_id "
        "WHERE s.user_id = ? LIMIT 1",

        [cb](const orm::Result &result) {
            Json::Value response;

            if (result.empty()) {
                response["status"] = "error";
                response["message"] = "Student profile not found";

                auto out = HttpResponse::newHttpJsonResponse(response);
                out->setStatusCode(k404NotFound);
                (*cb)(out);
                return;
            }

            const auto &row = result[0];

            response["status"] = "success";
            response["data"]["student_id"] =
                row["student_id"].as<int>();
            response["data"]["full_name"] =
                row["full_name"].as<std::string>();
            response["data"]["prn"] =
                row["prn"].as<std::string>();
            response["data"]["phone"] =
                row["phone"].as<std::string>();
            response["data"]["department_id"] =
                row["department_id"].as<int>();
            response["data"]["admission_year"] =
                row["admission_year"].as<int>();
            response["data"]["current_semester"] =
                row["current_semester"].as<int>();
            response["data"]["email"] =
                row["email"].as<std::string>();

            (*cb)(HttpResponse::newHttpJsonResponse(response));
        },

        [cb](const orm::DrogonDbException &e) {
            LOG_ERROR << "Profile query error: "
                      << e.base().what();

            Json::Value error;
            error["status"] = "error";
            error["message"] = "Unable to load profile";

            auto out = HttpResponse::newHttpJsonResponse(error);
            out->setStatusCode(k500InternalServerError);
            (*cb)(out);
        },

        userId
    );
}

void ProfileController::updateProfile(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback)
{
    // AuthFilter stores userId as a string.
    int userId = std::stoi(
        req->attributes()->get<std::string>("userId")
    );

    auto json = req->getJsonObject();

    if (!json ||
        !json->isMember("full_name") ||
        !(*json)["full_name"].isString()) {

        Json::Value error;
        error["status"] = "error";
        error["message"] = "Full name is required";

        auto out = HttpResponse::newHttpJsonResponse(error);
        out->setStatusCode(k400BadRequest);
        callback(out);
        return;
    }

    std::string name = (*json)["full_name"].asString();
    std::string phone = json->get("phone", "").asString();
    int year = json->get("admission_year", 0).asInt();
    int semester = json->get("current_semester", 0).asInt();

    if (name.empty() ||
        name.size() > 120 ||
        phone.size() > 20 ||
        year < 0 ||
        year > 2100 ||
        semester < 0 ||
        semester > 12) {

        Json::Value error;
        error["status"] = "error";
        error["message"] = "Please enter valid profile details";

        auto out = HttpResponse::newHttpJsonResponse(error);
        out->setStatusCode(k400BadRequest);
        callback(out);
        return;
    }

    auto cb = std::make_shared<
        std::function<void(const HttpResponsePtr &)>>(
            std::move(callback)
        );

    app().getDbClient()->execSqlAsync(
        "UPDATE students SET "
        "full_name = ?, "
        "phone = NULLIF(?, ''), "
        "admission_year = NULLIF(?, 0), "
        "current_semester = NULLIF(?, 0) "
        "WHERE user_id = ?",

        [cb](const orm::Result &) {
            Json::Value response;
            response["status"] = "success";
            response["message"] = "Profile updated successfully";

            (*cb)(HttpResponse::newHttpJsonResponse(response));
        },

        [cb](const orm::DrogonDbException &e) {
            LOG_ERROR << "Profile update error: "
                      << e.base().what();

            Json::Value error;
            error["status"] = "error";
            error["message"] = "Unable to update profile";

            auto out = HttpResponse::newHttpJsonResponse(error);
            out->setStatusCode(k500InternalServerError);
            (*cb)(out);
        },

        name, phone, year, semester, userId
    );
}
