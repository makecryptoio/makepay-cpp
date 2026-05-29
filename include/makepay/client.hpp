#pragma once

#include <chrono>
#include <cctype>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>

#include <openssl/hmac.h>
#include <openssl/evp.h>
#include <nlohmann/json.hpp>

namespace makepay {

using Json = nlohmann::json;

struct HttpRequest {
    std::string method;
    std::string url;
    std::map<std::string, std::string> headers;
    std::string body;
};

struct HttpResponse {
    int status = 0;
    std::string body;
};

using Transport = std::function<HttpResponse(const HttpRequest&)>;

struct Config {
    std::string base_url = "https://www.makecrypto.io";
    std::string key_id;
    std::string key_secret;
};

struct PaymentLinkPayload {
    std::string title;
    std::string amount;
    std::string currency = "USD";
    std::string return_url;
    std::string success_url;
    std::string failure_url;
    Json metadata = Json::object();
};

struct PaymentLink {
    std::string uid;
    std::string url;
    Json raw = Json::object();
};

class Error : public std::runtime_error {
public:
    explicit Error(const std::string& message) : std::runtime_error(message) {}
};

namespace detail {

inline std::string trim_trailing_slashes(std::string value) {
    while (!value.empty() && value.back() == '/') {
        value.pop_back();
    }
    return value;
}

inline Json payload_to_json(const PaymentLinkPayload& payload) {
    Json value = {
        {"title", payload.title},
        {"amount", payload.amount},
        {"currency", payload.currency.empty() ? "USD" : payload.currency},
    };
    if (!payload.return_url.empty()) value["returnUrl"] = payload.return_url;
    if (!payload.success_url.empty()) value["successUrl"] = payload.success_url;
    if (!payload.failure_url.empty()) value["failureUrl"] = payload.failure_url;
    if (!payload.metadata.is_null() && !payload.metadata.empty()) value["metadata"] = payload.metadata;
    return value;
}

inline std::string to_hex(const unsigned char* data, unsigned int length) {
    static constexpr char chars[] = "0123456789abcdef";
    std::string output;
    output.reserve(length * 2);
    for (unsigned int i = 0; i < length; ++i) {
        output.push_back(chars[(data[i] >> 4) & 0x0F]);
        output.push_back(chars[data[i] & 0x0F]);
    }
    return output;
}

inline std::string hmac_sha256_hex(const std::string& secret, const std::string& payload) {
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int digest_length = 0;
    HMAC(
        EVP_sha256(),
        secret.data(),
        static_cast<int>(secret.size()),
        reinterpret_cast<const unsigned char*>(payload.data()),
        payload.size(),
        digest,
        &digest_length
    );
    return to_hex(digest, digest_length);
}

inline std::map<std::string, std::string> parse_signature_header(const std::string& header) {
    std::map<std::string, std::string> parts;
    std::size_t start = 0;
    while (start < header.size()) {
        const auto comma = header.find(',', start);
        const auto token = header.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
        const auto equals = token.find('=');
        if (equals != std::string::npos) {
            parts[token.substr(0, equals)] = token.substr(equals + 1);
        }
        if (comma == std::string::npos) break;
        start = comma + 1;
        while (start < header.size() && std::isspace(static_cast<unsigned char>(header[start]))) ++start;
    }
    return parts;
}

inline bool constant_time_equals(const std::string& expected, const std::string& actual) {
    if (expected.size() != actual.size()) return false;
    unsigned char diff = 0;
    for (std::size_t i = 0; i < expected.size(); ++i) {
        diff |= static_cast<unsigned char>(expected[i] ^ actual[i]);
    }
    return diff == 0;
}

} // namespace detail

class Client {
public:
    Client(Config config, Transport transport)
        : config_(std::move(config)), transport_(std::move(transport)) {
        if (!transport_) throw Error("MakePay transport is required.");
    }

    PaymentLink create_payment_link(const PaymentLinkPayload& payload) const {
        if (config_.key_id.empty() || config_.key_secret.empty()) {
            throw Error("MakePay key_id and key_secret are required.");
        }

        const Json body = {
            {"status", "active"},
            {"sendPaymentRequestEmail", false},
            {"payload", detail::payload_to_json(payload)},
        };

        HttpRequest request;
        request.method = "POST";
        request.url = detail::trim_trailing_slashes(config_.base_url) + "/api/partner/v1/makepay/payment-links";
        request.headers = {
            {"accept", "application/json"},
            {"content-type", "application/json"},
            {"X-MakeCrypto-Key-Id", config_.key_id},
            {"X-MakeCrypto-Key-Secret", config_.key_secret},
        };
        request.body = body.dump();

        const auto response = transport_(request);
        Json decoded = response.body.empty() ? Json::object() : Json::parse(response.body);
        if (response.status < 200 || response.status >= 300) {
            throw Error("MakePay returned HTTP " + std::to_string(response.status) + ": " + decoded.dump());
        }

        const Json payment_link = decoded.contains("paymentLink") ? decoded.at("paymentLink") : decoded;
        PaymentLink result;
        result.uid = payment_link.value("uid", std::string{});
        if (result.uid.empty()) result.uid = payment_link.value("id", std::string{});
        result.url = payment_link.value("url", std::string{});
        if (result.url.empty()) result.url = payment_link.value("checkoutUrl", std::string{});
        if (result.url.empty()) result.url = payment_link.value("paymentUrl", std::string{});
        result.raw = decoded;
        return result;
    }

private:
    Config config_;
    Transport transport_;
};

class WebhookVerifier {
public:
    static bool verify(
        const std::string& raw_body,
        const std::string& signature_header,
        const std::string& secret,
        long now_seconds = current_time_seconds(),
        long tolerance_seconds = 300
    ) {
        if (raw_body.empty() || signature_header.empty() || secret.empty()) return false;
        const auto parts = detail::parse_signature_header(signature_header);
        const auto timestamp_it = parts.find("t");
        const auto signature_it = parts.find("v1");
        if (timestamp_it == parts.end() || signature_it == parts.end()) return false;

        long timestamp = 0;
        try {
            timestamp = std::stol(timestamp_it->second);
        } catch (...) {
            return false;
        }

        const long delta = now_seconds > timestamp ? now_seconds - timestamp : timestamp - now_seconds;
        if (delta > tolerance_seconds) return false;

        const std::string signed_payload = std::to_string(timestamp) + "." + raw_body;
        const std::string expected = detail::hmac_sha256_hex(secret, signed_payload);
        return detail::constant_time_equals(expected, signature_it->second);
    }

private:
    static long current_time_seconds() {
        return std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count();
    }
};

} // namespace makepay
