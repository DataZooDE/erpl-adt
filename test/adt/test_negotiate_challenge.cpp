#include "../../src/adt/negotiate_challenge.hpp"
#include <catch2/catch_test_macros.hpp>

using namespace erpl_adt;
using namespace erpl_adt::detail;

TEST_CASE("Negotiate selects origin challenges without matching realms or proxy headers", "[negotiate]") {
    auto result = ParseNegotiateChallenge({
        {"Proxy-Authenticate", "Negotiate YWJj"},
        {"WWW-Authenticate", "Basic realm=\"a, Negotiate YWJj\""},
        {"wWw-AuThEnTiCaTe", "nEgOtIaTe"}});
    REQUIRE(result.IsOk());
    REQUIRE(result.Value().has_value());
    CHECK_FALSE(result.Value()->token.has_value());
    auto absent = ParseNegotiateChallenge({{"WWW-Authenticate", "NegotiateOther YWJj, Basic realm=\"test\""}});
    REQUIRE(absent.IsOk());
    CHECK_FALSE(absent.Value().has_value());
}

TEST_CASE("Negotiate parses final tokens and combined challenges", "[negotiate]") {
    for (const auto& value : {"Negotiate YWJj", "Basic realm=\"a, b\", Negotiate YWJj", "Negotiate YWJj, Basic realm=\"test\""}) {
        auto result = ParseNegotiateChallenge({{"WWW-Authenticate", value}});
        REQUIRE(result.IsOk());
        REQUIRE(result.Value().has_value());
        REQUIRE(result.Value()->token.has_value());
        CHECK(*result.Value()->token == "YWJj");
    }
}

TEST_CASE("Negotiate rejects ambiguous or malformed challenges without reflecting tokens", "[negotiate]") {
    for (const auto& value : {"Negotiate YR==", "Negotiate YQ=", "Negotiate =YWJj", "Negotiate YW Jj", "Negotiate YWJj\r\nX: bad", "Negotiate YWJj, Negotiate", "Basic realm=\"unterminated", "Negotiate YWJj=", "Negotiate TlRMTVNTUAABAAAA"}) {
        auto result = ParseNegotiateChallenge({{"WWW-Authenticate", value}});
        REQUIRE(result.IsErr());
        CHECK(result.Error().category == ErrorCategory::Authentication);
        CHECK(result.Error().message.find("YWJj") == std::string::npos);
        CHECK(result.Error().message.find("TlRMTVNT") == std::string::npos);
    }
    CHECK(ParseNegotiateChallenge({{"WWW-Authenticate", "Negotiate"}, {"WWW-Authenticate", "Negotiate YWJj"}}).IsErr());
    CHECK(ParseNegotiateChallenge({{"WWW-Authenticate", "Negotiate " + std::string(65540, 'A')}}).IsErr());
}

TEST_CASE("Negotiate distinguishes auth parameters from new challenges", "[negotiate]") {
    auto parameters = ParseNegotiateChallenge({{"WWW-Authenticate", "Custom a=b, negotiate = x"}});
    REQUIRE(parameters.IsOk());
    CHECK_FALSE(parameters.Value());
    CHECK(ParseNegotiateChallenge({{"WWW-Authenticate", "Negotiate YWJj, foo=bar"}}).IsErr());
    auto another_scheme = ParseNegotiateChallenge({{"WWW-Authenticate", "Negotiate YWJj, Custom"}});
    REQUIRE(another_scheme.IsOk());
    REQUIRE(another_scheme.Value());
    CHECK(another_scheme.Value()->token == "YWJj");
}

TEST_CASE("Negotiate enforces size bounds and explicit duplicate policy", "[negotiate]") {
    auto boundary = ParseNegotiateChallenge({{"WWW-Authenticate", "Negotiate " + std::string(65536, 'A')}});
    REQUIRE(boundary.IsOk());
    REQUIRE(boundary.Value());
    CHECK(boundary.Value()->token->size() == 65536);
    CHECK(ParseNegotiateChallenge({{"WWW-Authenticate", "Basic realm=\"" + std::string(70000, 'A') + "\""},
                                  {"WWW-Authenticate", "Custom realm=\"" + std::string(70000, 'B') + "\""}}).IsErr());
    CHECK(ParseNegotiateChallenge({{"WWW-Authenticate", "Negotiate"}, {"WWW-Authenticate", "Negotiate"}}).IsErr());
}

TEST_CASE("Negotiate handles quoted escapes and rejects hidden control bytes", "[negotiate]") {
    auto quoted = ParseNegotiateChallenge({{"WWW-Authenticate", "Basic realm=\"a\\\", Negotiate YWJj\""}});
    REQUIRE(quoted.IsOk());
    CHECK_FALSE(quoted.Value());
    CHECK(ParseNegotiateChallenge({{"WWW-Authenticate", "Basic realm=\"a\\"}}).IsErr());
    CHECK(ParseNegotiateChallenge({{"WWW-Authenticate", std::string("Negotiate YWJj\0hidden", 21)}}).IsErr());
    auto other = ParseNegotiateChallenge({{"WWW-Authenticate", "Basic realm=\"caf\xc3\xa9\", NTLM"}});
    REQUIRE(other.IsOk());
    CHECK_FALSE(other.Value());
    auto empty = ParseNegotiateChallenge({});
    REQUIRE(empty.IsOk());
    CHECK_FALSE(empty.Value());
}
