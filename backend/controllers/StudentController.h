
#pragma once

#include <drogon/HttpController.h>

class StudentController
    : public drogon::HttpController<StudentController>
{
public:
    METHOD_LIST_BEGIN

   
ADD_METHOD_TO(
    StudentController::list,
    "/api/students",
    drogon::Get,
    "AuthFilter"
);

ADD_METHOD_TO(
    StudentController::getById,
    "/api/students/{1}",
    drogon::Get,
    "AuthFilter"
);


    // Create a student
    ADD_METHOD_TO(
        StudentController::create,
        "/api/students",
        drogon::Post
    );

    METHOD_LIST_END

    void list(
        const drogon::HttpRequestPtr& request,
        std::function<void(
            const drogon::HttpResponsePtr&
        )>&& callback
    );

    void getById(
        const drogon::HttpRequestPtr& request,
        std::function<void(
            const drogon::HttpResponsePtr&
        )>&& callback,
        int studentId
    );

    void create(
        const drogon::HttpRequestPtr& request,
        std::function<void(
            const drogon::HttpResponsePtr&
        )>&& callback
    );
};

