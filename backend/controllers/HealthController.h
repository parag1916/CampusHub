
#pragma once

#include <drogon/HttpController.h>

class HealthController
    : public drogon::HttpController<HealthController>
{
public:
    METHOD_LIST_BEGIN

    ADD_METHOD_TO(
        HealthController::health,
        "/api/health",
        drogon::Get
    );

    ADD_METHOD_TO(
        HealthController::database,
        "/api/db-health",
        drogon::Get
    );

    METHOD_LIST_END

    void health(
        const drogon::HttpRequestPtr& request,
        std::function<void(
            const drogon::HttpResponsePtr&
        )>&& callback
    );

    void database(
        const drogon::HttpRequestPtr& request,
        std::function<void(
            const drogon::HttpResponsePtr&
        )>&& callback
    );
};
