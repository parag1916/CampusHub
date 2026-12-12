
#include <drogon/drogon.h>

#include <string>

int main()
{
    // Handle browser CORS preflight requests.
    drogon::app().registerSyncAdvice(
        [](const drogon::HttpRequestPtr &request)
            -> drogon::HttpResponsePtr
        {
            if (request->method() != drogon::HttpMethod::Options)
            {
                return {};
            }

            auto response = drogon::HttpResponse::newHttpResponse();

            const std::string allowedOrigin =
                "http://localhost:5500";

            const auto &origin = request->getHeader("Origin");
            const auto &method =
                request->getHeader("Access-Control-Request-Method");

            if (origin != allowedOrigin || method.empty())
            {
                response->setStatusCode(
                    drogon::k403Forbidden
                );
                return response;
            }

            if (method != "POST" && method != "GET")
            {
                response->setStatusCode(
                    drogon::k405MethodNotAllowed
                );
                return response;
            }

            response->addHeader(
                "Access-Control-Allow-Origin", allowedOrigin
            );
            response->addHeader(
                "Access-Control-Allow-Methods",
                "GET, POST, OPTIONS"
            );
            response->addHeader(
                "Access-Control-Allow-Headers",
                "Content-Type, Authorization"
            );

            return response;
        });

    // Add CORS headers to normal API responses.
    drogon::app().registerPostHandlingAdvice(
        [](const drogon::HttpRequestPtr &request,
           const drogon::HttpResponsePtr &response)
        {
            if (request->getHeader("Origin") ==
                "http://localhost:5500")
            {
                response->addHeader(
                    "Access-Control-Allow-Origin",
                    "http://localhost:5500"
                );
                response->addHeader("Vary", "Origin");
            }
        });

    drogon::app()
        .loadConfigFile("backend/config/config.local.json")
        .run();

    return 0;
}
