#include "AttendanceController.h"
#include <drogon/drogon.h>

using namespace drogon;

void AttendanceController::list(
    const HttpRequestPtr& request,
    std::function<void(const HttpResponsePtr&)>&& callback)
{
    const std::string userId =
        request->attributes()->get<std::string>("userId");

    if (userId.empty()) {
        Json::Value response;
        response["status"] = "error";
        response["message"] = "Invalid user session";

        auto httpResponse = HttpResponse::newHttpJsonResponse(response);
        httpResponse->setStatusCode(k401Unauthorized);
        callback(httpResponse);
        return;
    }

    auto db = app().getDbClient();

    db->execSqlAsync(
        "SELECT "
        "a.attendance_id, "
        "s.subject_name, "
        "s.subject_code, "
        "s.semester, "
        "DATE_FORMAT(a.attendance_date, '%Y-%m-%d') AS attendance_date, "
        "a.status "
        "FROM attendance a "
        "INNER JOIN students st ON a.student_id = st.student_id "
        "INNER JOIN subjects s ON a.subject_id = s.subject_id "
        "WHERE st.user_id = ? "
        "ORDER BY a.attendance_date DESC, a.attendance_id DESC",

        [callback](const orm::Result& result) {
            Json::Value records(Json::arrayValue);

            for (const auto& row : result) {
                Json::Value item;

                item["attendance_id"] =
                    row["attendance_id"].as<int>();

                item["subject_name"] =
                    row["subject_name"].as<std::string>();

                item["subject_code"] =
                    row["subject_code"].as<std::string>();

                item["semester"] =
                    row["semester"].as<int>();

                item["attendance_date"] =
                    row["attendance_date"].as<std::string>();

                item["status"] =
                    row["status"].as<std::string>();

                records.append(item);
            }

            Json::Value response;
            response["status"] = "success";
            response["count"] = static_cast<int>(records.size());
            response["data"] = records;

            callback(HttpResponse::newHttpJsonResponse(response));
        },

        [callback](const orm::DrogonDbException& error) {
            LOG_ERROR << "Attendance query error: "
                      << error.base().what();

            Json::Value response;
            response["status"] = "error";
            response["message"] =
                "Unable to fetch attendance records";

            auto httpResponse = HttpResponse::newHttpJsonResponse(response);
            httpResponse->setStatusCode(k500InternalServerError);
            callback(httpResponse);
        },

        userId
    );
}
