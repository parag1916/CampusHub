#pragma once
#include <drogon/HttpController.h>

class ProjectController : public drogon::HttpController<ProjectController>
{
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(ProjectController::list, "/api/projects", drogon::Get, "AuthFilter");
    ADD_METHOD_TO(ProjectController::create, "/api/projects", drogon::Post, "AuthFilter");
    METHOD_LIST_END

    void list(
        const drogon::HttpRequestPtr& request,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void create(
        const drogon::HttpRequestPtr& request,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
};
