#include "FacultyController.h"
#include <drogon/drogon.h>
#include <json/json.h>
#include <memory>

using namespace drogon;

void FacultyController::getFaculty(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback)
{
    (void)req;

    auto cb = std::make_shared<
        std::function<void(const HttpResponsePtr &)>>(
            std::move(callback));

    app().getDbClient()->execSqlAsync(
        "SELECT faculty_id, employee_code, full_name, phone, "
        "department_id FROM faculty ORDER BY full_name",

        [cb](const orm::Result &result) {
            Json::Value response(Json::arrayValue);

            for (const auto &row : result) {
                Json::Value item;
                item["faculty_id"] = row["faculty_id"].as<int>();
                item["employee_code"] = row["employee_code"].as<std::string>();
                item["full_name"] = row["full_name"].as<std::string>();
                item["phone"] = row["phone"].isNull()
                    ? "" : row["phone"].as<std::string>();
                item["department_id"] = row["department_id"].isNull()
                    ? 0 : row["department_id"].as<int>();
                response.append(item);
            }

            (*cb)(HttpResponse::newHttpJsonResponse(response));
        },

        [cb](const orm::DrogonDbException &e) {
            Json::Value error;
            error["status"] = "error";
            error["message"] = "Could not load faculty";

            auto response = HttpResponse::newHttpJsonResponse(error);
            response->setStatusCode(k500InternalServerError);
            (*cb)(response);

            LOG_ERROR << e.base().what();
        });
}
