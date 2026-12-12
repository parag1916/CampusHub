
#include "HealthController.h"

using namespace drogon;

void HealthController::health(
    const HttpRequestPtr&,
    std::function<void(const HttpResponsePtr&)>&& callback)
{
    Json::Value response;
    response["status"] = "success";
    response["message"] = "CampusHub API is running";

    callback(HttpResponse::newHttpJsonResponse(response));
}

void HealthController::database(
    const HttpRequestPtr&,
    std::function<void(const HttpResponsePtr&)>&& callback)
{
    auto db = app().getDbClient();

    db->execSqlAsync(
        "SELECT DATABASE() AS database_name, "
        "COUNT(*) AS table_count "
        "FROM information_schema.tables "
        "WHERE table_schema = DATABASE()",

        [callback](const orm::Result& result) {
            Json::Value response;
            response["status"] = "success";
            response["database"] =
                result[0]["database_name"].as<std::string>();
            response["table_count"] =
                result[0]["table_count"].as<int>();

            callback(HttpResponse::newHttpJsonResponse(response));
        },

        [callback](const orm::DrogonDbException& error) {
            LOG_ERROR << "Database error: " << error.base().what();

            Json::Value response;
            response["status"] = "error";
            response["message"] = "Database connection or query failed";

            auto httpResponse =
                HttpResponse::newHttpJsonResponse(response);

            httpResponse->setStatusCode(k500InternalServerError);
            callback(httpResponse);
        }
    );
}
