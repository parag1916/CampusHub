
#pragma once

#include <drogon/HttpController.h>

class AcademicController
    : public drogon::HttpController<AcademicController>
{
public:
    METHOD_LIST_BEGIN

    ADD_METHOD_TO(
        AcademicController::list,
        "/api/academics",
        drogon::Get,
        "AuthFilter"
    );

    METHOD_LIST_END

    void list(
        const drogon::HttpRequestPtr& request,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback
    );
};
