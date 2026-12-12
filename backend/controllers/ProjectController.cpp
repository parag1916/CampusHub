#include "ProjectController.h"
#include <drogon/drogon.h>

using namespace drogon;

void ProjectController::list(
    const HttpRequestPtr& request,
    std::function<void(const HttpResponsePtr&)>&& callback)
{
    const std::string userId =
        request->attributes()->get<std::string>("userId");

    auto db = app().getDbClient();

    db->execSqlAsync(
        "SELECT p.project_id, p.project_name, "
        "COALESCE(p.description, '') AS description, "
        "COALESCE(p.technologies, '') AS technologies, "
        "COALESCE(p.github_link, '') AS github_link, "
        "COALESCE(p.project_link, '') AS project_link "
        "FROM projects p "
        "INNER JOIN students s ON p.student_id = s.student_id "
        "WHERE s.user_id = ? ORDER BY p.created_at DESC",
        [callback](const orm::Result& result) {
            Json::Value records(Json::arrayValue);

            for (const auto& row : result) {
                Json::Value item;
                item["project_id"] = row["project_id"].as<int>();
                item["project_name"] = row["project_name"].as<std::string>();
                item["description"] = row["description"].as<std::string>();
                item["technologies"] = row["technologies"].as<std::string>();
                item["github_link"] = row["github_link"].as<std::string>();
                item["project_link"] = row["project_link"].as<std::string>();
                records.append(item);
            }

            Json::Value response;
            response["status"] = "success";
            response["count"] = static_cast<int>(records.size());
            response["data"] = records;
            callback(HttpResponse::newHttpJsonResponse(response));
        },
        [callback](const orm::DrogonDbException& error) {
            LOG_ERROR << "Projects query error: " << error.base().what();
            Json::Value response;
            response["status"] = "error";
            response["message"] = "Unable to fetch projects";
            auto httpResponse = HttpResponse::newHttpJsonResponse(response);
            httpResponse->setStatusCode(k500InternalServerError);
            callback(httpResponse);
        },
        userId
    );
}

void ProjectController::create(
    const HttpRequestPtr& request,
    std::function<void(const HttpResponsePtr&)>&& callback)
{
    const std::string userId =
        request->attributes()->get<std::string>("userId");

    auto json = request->getJsonObject();

    if (!json || !(*json).isMember("project_name") ||
        !(*json)["project_name"].isString() ||
        (*json)["project_name"].asString().empty()) {
        Json::Value response;
        response["status"] = "error";
        response["message"] = "Project name is required";
        auto httpResponse = HttpResponse::newHttpJsonResponse(response);
        httpResponse->setStatusCode(k400BadRequest);
        callback(httpResponse);
        return;
    }

    const std::string name = (*json)["project_name"].asString();
    const std::string description =
        (*json).get("description", "").asString();
    const std::string technologies =
        (*json).get("technologies", "").asString();
    const std::string github =
        (*json).get("github_link", "").asString();
    const std::string projectLink =
        (*json).get("project_link", "").asString();

    if (name.size() > 150 || technologies.size() > 255 ||
        github.size() > 255 || projectLink.size() > 255) {
        Json::Value response;
        response["status"] = "error";
        response["message"] = "One or more fields exceed the allowed length";
        auto httpResponse = HttpResponse::newHttpJsonResponse(response);
        httpResponse->setStatusCode(k400BadRequest);
        callback(httpResponse);
        return;
    }

    auto db = app().getDbClient();

    db->execSqlAsync(
        "INSERT INTO projects "
        "(student_id, project_name, description, technologies, github_link, project_link) "
        "SELECT student_id, ?, ?, ?, ?, ? FROM students WHERE user_id = ?",
        [callback](const orm::Result& result) {
            Json::Value response;
            response["status"] = "success";
            response["message"] = "Project added successfully";
            response["project_id"] = static_cast<Json::Int64>(result.insertId());
            auto httpResponse = HttpResponse::newHttpJsonResponse(response);
            httpResponse->setStatusCode(k201Created);
            callback(httpResponse);
        },
        [callback](const orm::DrogonDbException& error) {
            LOG_ERROR << "Project insert error: " << error.base().what();
            Json::Value response;
            response["status"] = "error";
            response["message"] = "Unable to add project";
            auto httpResponse = HttpResponse::newHttpJsonResponse(response);
            httpResponse->setStatusCode(k500InternalServerError);
            callback(httpResponse);
        },
        name, description, technologies, github, projectLink, userId
    );
}
