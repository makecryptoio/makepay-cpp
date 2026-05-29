#include <cassert>
#include <string>

#include <makepay/client.hpp>

int main() {
    makepay::Config config;
    config.base_url = "https://example.makepay.test/";
    config.key_id = "key_id";
    config.key_secret = "key_secret";

    makepay::HttpRequest captured;
    makepay::Client client(config, [&](const makepay::HttpRequest& request) {
        captured = request;
        return makepay::HttpResponse{
            200,
            R"({"paymentLink":{"uid":"plink_test","url":"https://pay.example/plink_test"}})"
        };
    });

    makepay::PaymentLinkPayload payload;
    payload.title = "C++ test";
    payload.amount = "12.00";
    payload.currency = "USD";
    payload.return_url = "https://example.com/return";
    payload.metadata = {{"source", "cpp-test"}};

    const auto link = client.create_payment_link(payload);
    assert(link.uid == "plink_test");
    assert(link.url == "https://pay.example/plink_test");
    assert(captured.method == "POST");
    assert(captured.url == "https://example.makepay.test/api/partner/v1/makepay/payment-links");
    assert(captured.headers.at("X-MakeCrypto-Key-Id") == "key_id");
    assert(captured.body.find("\"sendPaymentRequestEmail\":false") != std::string::npos);

    const std::string raw_body = R"({"type":"payment.succeeded"})";
    const long timestamp = 1700000000;
    const auto signature = makepay::detail::hmac_sha256_hex("webhook_secret", std::to_string(timestamp) + "." + raw_body);
    assert(makepay::WebhookVerifier::verify(raw_body, "t=" + std::to_string(timestamp) + ",v1=" + signature, "webhook_secret", timestamp));
    assert(!makepay::WebhookVerifier::verify(raw_body, "t=" + std::to_string(timestamp) + ",v1=" + signature, "wrong_secret", timestamp));

    return 0;
}

