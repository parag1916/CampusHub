
#include "AcademicController.h"
#include <drogon/drogon.h>

using namespace drogon;

void AcademicController::list(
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
        "m.mark_id, "
        "m.exam_type, "
        "m.marks_obtained, "
        "m.total_marks, "
        "COALESCE(DATE_FORMAT(m.exam_date, '%Y-%m-%d'), '') AS exam_date, "
        "s.subject_name, "
        "s.subject_code, "
        "s.semester, "
        "COALESCE(s.credits, 0) AS credits "
        "FROM marks m "
        "INNER JOIN students st ON m.student_id = st.student_id "
        "INNER JOIN subjects s ON m.subject_id = s.subject_id "
        "WHERE st.user_id = ? "
        "ORDER BY s.semester, s.subject_name, "
        "m.exam_date DESC, m.mark_id DESC",

        [callback](const orm::Result& result) {
            Json::Value records(Json::arrayValue);

            for (const auto& row : result) {
                Json::Value item;

                item["mark_id"] = row["mark_id"].as<int>();
                item["subject_name"] =
                    row["subject_name"].as<std::string>();
                item["subject_code"] =
                    row["subject_code"].as<std::string>();
                item["semester"] = row["semester"].as<int>();
                item["credits"] = row["credits"].as<int>();
                item["exam_type"] =
                    row["exam_type"].as<std::string>();
                item["marks_obtained"] =
                    row["marks_obtained"].as<double>();
                item["total_marks"] =
                    row["total_marks"].as<double>();
                item["exam_date"] =
                    row["exam_date"].as<std::string>();

                records.append(item);
            }

            Json::Value response;
            response["status"] = "success";
            response["count"] = static_cast<int>(records.size());
            response["data"] = records;

            callback(HttpResponse::newHttpJsonResponse(response));
        },

        [callback](const orm::DrogonDbException& error) {
            LOG_ERROR << "Academic query error: "
                      << error.base().what();

            Json::Value response;
            response["status"] = "error";
            response["message"] =
                "Unable to fetch academic records";

            auto httpResponse = HttpResponse::newHttpJsonResponse(response);
            httpResponse->setStatusCode(k500InternalServerError);
            callback(httpResponse);
        },

        userId
    );
}
