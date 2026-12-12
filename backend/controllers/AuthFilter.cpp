
#include "AuthFilter.h"

#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/crypto.h>

#include <json/json.h>

#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>
#include <sstream>

namespace
{
    std::string base64UrlDecode(const std::string& input)
    {
        std::string data = input;

        for (char& c : data)
        {
            if (c == '-')
                c = '+';
            else if (c == '_')
                c = '/';
        }

        while (data.size() % 4 != 0)
            data += '=';

        std::vector<unsigned char> decoded(data.size());

        int length = EVP_DecodeBlock(
            decoded.data(),
            reinterpret_cast<const unsigned char*>(data.data()),
            static_cast<int>(data.size())
        );

        if (length < 0)
            return "";

        int padding = 0;

        if (!data.empty() && data.back() == '=')
            padding++;

        if (data.size() > 1 && data[data.size() - 2] == '=')
            padding++;

        length -= padding;

        if (length < 0)
            return "";

        return std::string(decoded.begin(), decoded.begin() + length);
    }

    bool parseJson(const std::string& input, Json::Value& output)
    {
        Json::CharReaderBuilder builder;
        std::string errors;
        std::istringstream stream(input);

        return Json::parseFromStream(
            builder,
            stream,
            &output,
            &errors
        );
    }

    bool verifyJwt(
        const std::string& token,
        std::string& userId,
        std::string& userRole
    )
    {
        const char* secret = std::getenv("CAMPUSHUB_JWT_SECRET");

        if (!secret || std::string(secret).size() < 32)
            return false;

        size_t firstDot = token.find('.');
        size_t secondDot = token.find('.', firstDot + 1);

        if (firstDot == std::string::npos ||
            secondDot == std::string::npos ||
            token.find('.', secondDot + 1) != std::string::npos)
            return false;

        std::string headerPart = token.substr(0, firstDot);
        std::string payloadPart = token.substr(
            firstDot + 1,
            secondDot - firstDot - 1
        );
        std::string signaturePart = token.substr(secondDot + 1);

        Json::Value header;
        Json::Value payload;

        if (!parseJson(base64UrlDecode(headerPart), header) ||
            !parseJson(base64UrlDecode(payloadPart), payload))
            return false;

        if (!header.isMember("alg") ||
            header["alg"].asString() != "HS256")
            return false;

        std::string signingInput = token.substr(0, secondDot);

        unsigned char expectedSignature[EVP_MAX_MD_SIZE];
        unsigned int signatureLength = 0;

        HMAC(
            EVP_sha256(),
            secret,
            static_cast<int>(std::string(secret).size()),
            reinterpret_cast<const unsigned char*>(signingInput.data()),
            signingInput.size(),
            expectedSignature,
            &signatureLength
        );

        std::string expected(
            reinterpret_cast<char*>(expectedSignature),
            signatureLength
        );

        std::string actual = base64UrlDecode(signaturePart);

        if (actual.size() != expected.size() ||
            CRYPTO_memcmp(
                actual.data(),
                expected.data(),
                expected.size()
            ) != 0)
            return false;

        if (!payload.isMember("sub") ||
            !payload["sub"].isString() ||
            !payload.isMember("role") ||
            !payload["role"].isString() ||
            !payload.isMember("exp") ||
            !payload["exp"].isIntegral())
            return false;

        if (payload["exp"].asInt64() <=
            static_cast<Json::Int64>(std::time(nullptr)))
            return false;

        userId = payload["sub"].asString();
        userRole = payload["role"].asString();

        return !userId.empty() && !userRole.empty();
    }
}

void AuthFilter::doFilter(
    const drogon::HttpRequestPtr& request,
    drogon::FilterCallback&& callback,
    drogon::FilterChainCallback&& chainCallback
)
{
    std::string authorization =
        request->getHeader("Authorization");

    const std::string prefix = "Bearer ";

    if (authorization.compare(0, prefix.size(), prefix) != 0)
    {
        Json::Value response;
        response["status"] = "error";
        response["message"] = "Authorization token required";

        auto httpResponse =
            drogon::HttpResponse::newHttpJsonResponse(response);

        httpResponse->setStatusCode(drogon::k401Unauthorized);
        callback(httpResponse);
        return;
    }

    std::string token = authorization.substr(prefix.size());

    std::string userId;
    std::string userRole;

    if (!verifyJwt(token, userId, userRole))
    {
        Json::Value response;
        response["status"] = "error";
        response["message"] = "Invalid or expired token";

        auto httpResponse =
            drogon::HttpResponse::newHttpJsonResponse(response);

        httpResponse->setStatusCode(drogon::k401Unauthorized);
        callback(httpResponse);
        return;
    }

    request->attributes()->insert("userId", userId);
    request->attributes()->insert("userRole", userRole);

    chainCallback();
}
