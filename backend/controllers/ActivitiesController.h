#pragma once

#include <drogon/HttpController.h>

class ActivitiesController
    : public drogon::HttpController<ActivitiesController>
{
public:
    METHOD_LIST_BEGIN

    ADD_METHOD_TO(
        ActivitiesController::list,
        "/api/activities",
        drogon::Get,
        "AuthFilter"
    );

    ADD_METHOD_TO(
        ActivitiesController::create,
        "/api/activities",
        drogon::Post,
        "AuthFilter"
    );

    METHOD_LIST_END

    void list(
        const drogon::HttpRequestPtr& request,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback
    );

    void create(
        const drogon::HttpRequestPtr& request,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback
    );
};
