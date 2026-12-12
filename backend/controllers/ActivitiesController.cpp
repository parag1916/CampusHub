#include "ActivitiesController.h"

#include <drogon/drogon.h>
#include <json/json.h>

using namespace drogon;

void ActivitiesController::list(
    const HttpRequestPtr& request,
    std::function<void(const HttpResponsePtr&)>&& callback)
{
    const auto userId =
        request->attributes()->get<std::string>("userId");

    app().getDbClient()->execSqlAsync(
        "SELECT a.activity_id, a.title, a.description, "
        "a.activity_type, a.activity_date "
        "FROM activities a "
        "INNER JOIN students s ON a.student_id = s.student_id "
        "WHERE s.user_id = ? "
        "ORDER BY a.activity_id DESC",

        [callback = std::move(callback)](
            const orm::Result& result) mutable
        {
            Json::Value response;
            Json::Value records(Json::arrayValue);

            for (const auto& row : result)
            {
                Json::Value item;

                item["activity_id"] =
                    row["activity_id"].as<int>();

                item["title"] =
                    row["title"].as<std::string>();

                item["description"] =
                    row["description"].isNull()
                    ? "" : row["description"].as<std::string>();

                item["type"] =
                    row["activity_type"].isNull()
                    ? "" : row["activity_type"].as<std::string>();

                item["activity_date"] =
                    row["activity_date"].isNull()
                    ? "" : row["activity_date"].as<std::string>();

                records.append(item);
            }

            response["status"] = "success";
            response["count"] = static_cast<int>(records.size());
            response["data"] = records;

            auto httpResponse =
                HttpResponse::newHttpJsonResponse(response);

            callback(httpResponse);
        },

        [callback = std::move(callback)](
            const orm::DrogonDbException& error) mutable
        {
            LOG_ERROR << "Activities query failed: " << error.base().what();

            Json::Value response;
            response["status"] = "error";
            response["message"] = "Could not load activities.";

            auto httpResponse =
                HttpResponse::newHttpJsonResponse(response);

            httpResponse->setStatusCode(k500InternalServerError);
            callback(httpResponse);
        },

        userId
    );
}

void ActivitiesController::create(
    const HttpRequestPtr& request,
    std::function<void(const HttpResponsePtr&)>&& callback)
{
    auto json = request->getJsonObject();

    if (!json || !json->isMember("title") ||
        !(*json)["title"].isString())
    {
        Json::Value response;
        response["status"] = "error";
        response["message"] = "Activity title is required.";

        auto httpResponse =
            HttpResponse::newHttpJsonResponse(response);

        httpResponse->setStatusCode(k400BadRequest);
        callback(httpResponse);
        return;
    }

    const std::string title = (*json)["title"].asString();
    const std::string description =
        (*json).get("description", "").asString();
    const std::string type =
        (*json).get("type", "Other").asString();

    if (title.empty() || title.size() > 150 ||
        type.size() > 50)
    {
        Json::Value response;
        response["status"] = "error";
        response["message"] = "Invalid activity details.";

        auto httpResponse =
            HttpResponse::newHttpJsonResponse(response);

        httpResponse->setStatusCode(k400BadRequest);
        callback(httpResponse);
        return;
    }

    const auto userId =
        request->attributes()->get<std::string>("userId");

    app().getDbClient()->execSqlAsync(
        "INSERT INTO activities "
        "(student_id, title, description, activity_type) "
        "SELECT student_id, ?, ?, ? "
        "FROM students WHERE user_id = ?",

        [callback = std::move(callback)](
            const orm::Result& result) mutable
        {
            if (result.affectedRows() == 0)
            {
                Json::Value response;
                response["status"] = "error";
                response["message"] = "Student record not found.";

                auto httpResponse =
                    HttpResponse::newHttpJsonResponse(response);

                httpResponse->setStatusCode(k404NotFound);
                callback(httpResponse);
                return;
            }

            Json::Value response;
            response["status"] = "success";
            response["message"] = "Activity saved successfully.";
            response["activity_id"] =
                static_cast<Json::UInt64>(result.insertId());

            auto httpResponse =
                HttpResponse::newHttpJsonResponse(response);

            httpResponse->setStatusCode(k201Created);
            callback(httpResponse);
        },

        [callback = std::move(callback)](
            const orm::DrogonDbException& error) mutable
        {
            LOG_ERROR << "Activity insert failed: "
                      << error.base().what();

            Json::Value response;
            response["status"] = "error";
            response["message"] = "Could not save activity.";

            auto httpResponse =
                HttpResponse::newHttpJsonResponse(response);

            httpResponse->setStatusCode(k500InternalServerError);
            callback(httpResponse);
        },

        title,
        description,
        type,
        userId
    );
}
