#pragma once

#include <drogon/HttpController.h>

using namespace drogon;

class FacultyController : public HttpController<FacultyController>
{
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(FacultyController::getFaculty,
                  "/api/faculty", Get,
                  "AuthFilter");
    METHOD_LIST_END

    void getFaculty(const HttpRequestPtr &req,
                    std::function<void(const HttpResponsePtr &)> &&callback);
};
