#pragma once

#include <drogon/HttpController.h>

class AttendanceController
    : public drogon::HttpController<AttendanceController>
{
public:
    METHOD_LIST_BEGIN

    ADD_METHOD_TO(
        AttendanceController::list,
        "/api/attendance",
        drogon::Get,
        "AuthFilter"
    );

    METHOD_LIST_END

    void list(
        const drogon::HttpRequestPtr& request,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback
    );
};
