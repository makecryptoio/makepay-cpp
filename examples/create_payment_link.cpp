#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include <makepay/client.hpp>

int main() {
    makepay::Config config;
    config.key_id = std::getenv("MAKEPAY_KEY_ID") ? std::getenv("MAKEPAY_KEY_ID") : "";
    config.key_secret = std::getenv("MAKEPAY_KEY_SECRET") ? std::getenv("MAKEPAY_KEY_SECRET") : "";

    makepay::Client client(config, [](const makepay::HttpRequest&) -> makepay::HttpResponse {
        throw std::runtime_error("Provide a libcurl, cpp-httplib, engine, or platform HTTP transport.");
    });

    makepay::PaymentLinkPayload payload;
    payload.title = "Example payment";
    payload.amount = "10.00";
    payload.currency = "USD";
    payload.metadata = {{"source", "cpp-example"}};

    auto link = client.create_payment_link(payload);
    std::cout << link.url << '\n';
}

