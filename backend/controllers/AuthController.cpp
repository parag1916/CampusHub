
#include "AuthController.h"

#include <openssl/evp.h>
#include <openssl/crypto.h>
#include <openssl/hmac.h>

#include <array>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

using namespace drogon;

namespace
{
    bool hexToBytes(
        const std::string& hex,
        std::vector<unsigned char>& bytes
    )
    {
        if (hex.size() % 2 != 0)
            return false;

        bytes.clear();

        for (size_t i = 0; i < hex.size(); i += 2)
        {
            try
            {
                unsigned int value =
                    std::stoul(hex.substr(i, 2), nullptr, 16);

                bytes.push_back(
                    static_cast<unsigned char>(value)
                );
            }
            catch (...)
            {
                return false;
            }
        }

        return true;
    }

    bool verifyPassword(
        const std::string& password,
        const std::string& storedHash
    )
    {
        const std::string prefix = "pbkdf2_sha256$";

        if (storedHash.rfind(prefix, 0) != 0)
            return false;

        size_t first = storedHash.find('$', prefix.size());

        if (first == std::string::npos)
            return false;

        size_t second = storedHash.find('$', first + 1);

        if (second == std::string::npos ||
            storedHash.find('$', second + 1) != std::string::npos)
            return false;

        int iterations;

        try
        {
            std::string iterationText =
                storedHash.substr(
                    prefix.size(),
                    first - prefix.size()
                );

            size_t used = 0;
            iterations = std::stoi(iterationText, &used);

            if (used != iterationText.size())
                return false;
        }
        catch (...)
        {
            return false;
        }

        if (iterations < 1 || iterations > 5000000)
            return false;

        std::vector<unsigned char> salt;
        std::vector<unsigned char> expectedHash;

        if (!hexToBytes(
                storedHash.substr(
                    first + 1,
                    second - first - 1
                ), salt) ||
            !hexToBytes(
                storedHash.substr(second + 1),
                expectedHash))
        {
            return false;
        }

        if (salt.size() != 16 || expectedHash.size() != 32)
            return false;

        std::array<unsigned char, 32> calculatedHash{};

        if (PKCS5_PBKDF2_HMAC(
                password.c_str(),
                static_cast<int>(password.size()),
                salt.data(),
                static_cast<int>(salt.size()),
                iterations,
                EVP_sha256(),
                static_cast<int>(calculatedHash.size()),
                calculatedHash.data()
            ) != 1)
        {
            return false;
        }

        return CRYPTO_memcmp(
            calculatedHash.data(),
            expectedHash.data(),
            calculatedHash.size()
        ) == 0;
    }

    std::string base64Url(
        const unsigned char* data,
        size_t length
    )
    {
        std::string encoded(4 * ((length + 2) / 3), '\0');

        int result = EVP_EncodeBlock(
            reinterpret_cast<unsigned char*>(&encoded[0]),
            data,
            static_cast<int>(length)
        );

        if (result < 0)
            return "";

        encoded.resize(result);

        for (char& c : encoded)
        {
            if (c == '+') c = '-';
            else if (c == '/') c = '_';
        }

        while (!encoded.empty() && encoded.back() == '=')
            encoded.pop_back();

        return encoded;
    }

    std::string createJwt(
        int userId,
        const std::string& role,
        const std::string& secret
    )
    {
        Json::Value header;
        header["alg"] = "HS256";
        header["typ"] = "JWT";

        const std::time_t now = std::time(nullptr);

        Json::Value payload;
        payload["sub"] = std::to_string(userId);
        payload["role"] = role;
        payload["iat"] = static_cast<Json::Int64>(now);
        payload["exp"] = static_cast<Json::Int64>(now + 3600);

        Json::StreamWriterBuilder writer;
        writer["indentation"] = "";

        std::string headerJson =
            Json::writeString(writer, header);

        std::string payloadJson =
            Json::writeString(writer, payload);

        std::string firstPart = base64Url(
            reinterpret_cast<const unsigned char*>(
                headerJson.data()
            ),
            headerJson.size()
        );

        std::string secondPart = base64Url(
            reinterpret_cast<const unsigned char*>(
                payloadJson.data()
            ),
            payloadJson.size()
        );

        std::string message = firstPart + "." + secondPart;

        unsigned char digest[EVP_MAX_MD_SIZE];
        unsigned int digestLength = 0;

        if (!HMAC(
                EVP_sha256(),
                secret.data(),
                static_cast<int>(secret.size()),
                reinterpret_cast<const unsigned char*>(
                    message.data()
                ),
                message.size(),
                digest,
                &digestLength
            ))
        {
            return "";
        }

        return message + "." +
            base64Url(digest, digestLength);
    }

    HttpResponsePtr jsonError(
        const std::string& message,
        HttpStatusCode status
    )
    {
        Json::Value response;
        response["status"] = "error";
        response["message"] = message;

        auto result =
            HttpResponse::newHttpJsonResponse(response);

        result->setStatusCode(status);
        return result;
    }
}

void AuthController::login(
    const HttpRequestPtr& request,
    std::function<void(const HttpResponsePtr&)>&& callback
)
{
    auto json = request->getJsonObject();

    if (!json ||
        !(*json).isMember("email") ||
        !(*json).isMember("password") ||
        !(*json)["email"].isString() ||
        !(*json)["password"].isString())
    {
        callback(jsonError(
            "Email and password are required",
            k400BadRequest
        ));
        return;
    }

    std::string email = (*json)["email"].asString();
    std::string password = (*json)["password"].asString();

    if (email.empty() || password.empty() ||
        email.size() > 150 || password.size() > 128)
    {
        callback(jsonError(
            "Invalid email or password",
            k400BadRequest
        ));
        return;
    }

    const char* secretEnvironment =
        std::getenv("CAMPUSHUB_JWT_SECRET");

    if (!secretEnvironment ||
        std::string(secretEnvironment).size() < 32)
    {
        LOG_ERROR << "JWT secret is missing or too short";

        callback(jsonError(
            "Authentication service is not configured",
            k500InternalServerError
        ));
        return;
    }

    const std::string secret = secretEnvironment;

    auto db = app().getDbClient();

    db->execSqlAsync(
        "SELECT user_id, role, password_hash, is_active "
        "FROM users WHERE email = ? LIMIT 1",

        [callback, password, secret](
            const orm::Result& result
        ) mutable
        {
            if (result.empty())
            {
                callback(jsonError(
                    "Invalid email or password",
                    k401Unauthorized
                ));
                return;
            }

            int userId =
                result[0]["user_id"].as<int>();

            std::string role =
                result[0]["role"].as<std::string>();

            std::string storedHash =
                result[0]["password_hash"].as<std::string>();

            bool active =
                result[0]["is_active"].as<bool>();

            if (!active)
            {
                callback(jsonError(
                    "This account is inactive",
                    k403Forbidden
                ));
                return;
            }

            if (!verifyPassword(password, storedHash))
            {
                callback(jsonError(
                    "Invalid email or password",
                    k401Unauthorized
                ));
                return;
            }

            std::string token =
                createJwt(userId, role, secret);

            if (token.empty())
            {
                callback(jsonError(
                    "Could not generate authentication token",
                    k500InternalServerError
                ));
                return;
            }

            Json::Value response;
            response["status"] = "success";
            response["message"] = "Login successful";
            response["user_id"] = userId;
            response["role"] = role;
            response["token"] = token;
            response["token_type"] = "Bearer";
            response["expires_in"] = 3600;

            callback(
                HttpResponse::newHttpJsonResponse(response)
            );
        },

        [callback](
            const orm::DrogonDbException& error
        ) mutable
        {
            LOG_ERROR << "Login database error: "
                      << error.base().what();

            callback(jsonError(
                "Login could not be completed",
                k500InternalServerError
            ));
        },

        email
    );
}
