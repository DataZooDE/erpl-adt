#include "../../src/adt/negotiate_exchange.hpp"
#include <catch2/catch_test_macros.hpp>
#include <deque>
#include <vector>

using namespace erpl_adt;
using namespace erpl_adt::detail;
namespace {
struct Observations {
    unsigned int destructions = 0;
    std::vector<std::optional<std::string>> inputs;
};
class Context final : public INegotiateSecurityContext {
public:
    Context(Observations& observations, std::deque<SecurityContextStep> steps)
        : observations_(observations), steps_(std::move(steps)) {}
    ~Context() override { ++observations_.destructions; }
    Result<SecurityContextStep, Error> Step(std::optional<std::string_view> token) override {
        observations_.inputs.emplace_back(token ? std::optional<std::string>(*token) : std::nullopt);
        REQUIRE_FALSE(steps_.empty());
        auto step = std::move(steps_.front());
        steps_.pop_front();
        return Result<SecurityContextStep, Error>::Ok(std::move(step));
    }
private:
    Observations& observations_;
    std::deque<SecurityContextStep> steps_;
};
SecurityContextStep Continue(std::string token = "client") {
    SecurityContextStep step;
    step.output_token = std::move(token);
    return step;
}
SecurityContextStep Complete(std::string token = {}) {
    SecurityContextStep step;
    step.state = SecurityContextState::Complete;
    step.mechanism = SecurityMechanism::Kerberos;
    step.mutual_authenticated = true;
    step.output_token = std::move(token);
    return step;
}
auto Exchange(Observations& observations, std::deque<SecurityContextStep> steps,
              KerberosContextMode mode = KerberosContextMode::MutualSpnego) {
    return NegotiateExchange(std::make_unique<Context>(observations, std::move(steps)), mode);
}
const TransportHeaders bare{{"WWW-Authenticate", "Negotiate"}};
const TransportHeaders server{{"WWW-Authenticate", "Negotiate c2VydmVy"}};
}

TEST_CASE("Negotiate exchanges binary tokens and verifies a final success token", "[negotiate][exchange]") {
    Observations seen;
    auto exchange = Exchange(seen, {Continue(std::string("a\0b", 3)), Complete()});
    const auto first = exchange.Receive(401, bare);
    REQUIRE(first.IsOk());
    CHECK(first.Value().authorization == "Negotiate YQBi");
    CHECK_FALSE(first.Value().authenticated);
    const auto final = exchange.Receive(200, server);
    REQUIRE(final.IsOk());
    CHECK(final.Value().authenticated);
    CHECK(final.Value().mutual_authenticated);
    CHECK(seen.destructions == 1);
    CHECK_FALSE(final.Value().authorization);
    REQUIRE(seen.inputs.size() == 2);
    CHECK_FALSE(seen.inputs[0]);
    CHECK(seen.inputs[1] == "server");
    CHECK(exchange.Receive(200, server).IsErr());
    CHECK(seen.inputs.size() == 2);
}

TEST_CASE("Explicit TLS-authenticated exchange accepts only completed one-token Kerberos", "[negotiate][exchange]") {
    TransportHeaders final_headers;
    SECTION("no final Negotiate header") {}
    SECTION("bare final Negotiate header") { final_headers = bare; }
    Observations seen;
    auto step = Complete("client");
    step.mutual_authenticated = false;
    auto exchange = Exchange(seen, {step}, KerberosContextMode::TlsAuthenticatedKerberos);
    const auto first = exchange.Receive(401, bare);
    REQUIRE(first.IsOk());
    CHECK(first.Value().authorization == "Negotiate Y2xpZW50");
    CHECK_FALSE(first.Value().authenticated);
    const auto final = exchange.Receive(200, final_headers);
    REQUIRE(final.IsOk());
    CHECK(final.Value().authenticated);
    CHECK_FALSE(final.Value().mutual_authenticated);
    CHECK_FALSE(final.Value().authorization);
    CHECK(seen.inputs.size() == 1);
    CHECK(seen.destructions == 1);
    CHECK(exchange.Receive(200, {}).IsErr());
}

TEST_CASE("Explicit TLS authentication never accepts incomplete or non-Kerberos contexts", "[negotiate][exchange]") {
    auto other = Complete("client"); other.mechanism = SecurityMechanism::Other;
    auto unknown = Complete("client"); unknown.mechanism = SecurityMechanism::Unknown;
    auto delegated = Complete("client"); delegated.mutual_authenticated = false; delegated.delegated = true;
    auto empty = Complete(); empty.mutual_authenticated = false;
    for (const auto& invalid : {other, unknown, delegated, empty, Continue(), Complete("client")}) {
        Observations seen;
        auto exchange = Exchange(seen, {invalid}, KerberosContextMode::TlsAuthenticatedKerberos);
        CHECK(exchange.Receive(401, bare).IsErr());
        CHECK(seen.destructions == 1);
        CHECK(exchange.Receive(200, {}).IsErr());
    }
}

TEST_CASE("Explicit TLS authentication rejects subsequent challenges and unexpected proofs", "[negotiate][exchange]") {
    for (const int status : {401, 302, 407, 500, 200}) {
        Observations seen;
        auto step = Complete("client"); step.mutual_authenticated = false;
        auto exchange = Exchange(seen, {step}, KerberosContextMode::TlsAuthenticatedKerberos);
        REQUIRE(exchange.Receive(401, bare).IsOk());
        CHECK(exchange.Receive(status, status == 401 ? bare : server).IsErr());
        CHECK(seen.inputs.size() == 1);
        CHECK(seen.destructions == 1);
        CHECK(exchange.Receive(200, {}).IsErr());
    }
}

TEST_CASE("Negotiate supports bounded multi-round exchanges", "[negotiate][exchange]") {
    Observations seen;
    auto exchange = Exchange(seen, {Continue(), Continue(), Complete("last")});
    REQUIRE(exchange.Receive(401, bare).IsOk());
    REQUIRE(exchange.Receive(401, server).IsOk());
    const auto last = exchange.Receive(401, server);
    REQUIRE(last.IsOk());
    CHECK(last.Value().authorization == "Negotiate bGFzdA==");
    const auto final = exchange.Receive(204, {});
    REQUIRE(final.IsOk());
    CHECK(final.Value().authenticated);
    CHECK(seen.inputs.size() == 3);
}

TEST_CASE("Negotiate rejects unsolicited success and non-origin challenges without using credentials", "[negotiate][exchange]") {
    for (const int status : {200, 204, 301, 302, 307, 407, 403, 500}) {
        Observations seen;
        auto exchange = Exchange(seen, {});
        CHECK(exchange.Receive(status, server).IsErr());
        CHECK(seen.inputs.empty());
        CHECK(exchange.Receive(401, bare).IsErr());
        CHECK(seen.inputs.empty());
    }
    for (const TransportHeaders& headers : {TransportHeaders{},
            TransportHeaders{{"Proxy-Authenticate", "Negotiate"}},
            TransportHeaders{{"WWW-Authenticate", "Basic realm=\"SAP\""}},
            TransportHeaders{{"WWW-Authenticate", "Negotiate TlRMTVNTUAABAAAA"}}}) {
        Observations seen;
        auto exchange = Exchange(seen, {});
        CHECK(exchange.Receive(401, headers).IsErr());
        CHECK(seen.inputs.empty());
    }
}

TEST_CASE("Negotiate requires mutual Kerberos without delegation", "[negotiate][exchange]") {
    auto other = Complete(); other.mechanism = SecurityMechanism::Other;
    auto unknown = Complete(); unknown.mechanism = SecurityMechanism::Unknown;
    auto unilateral = Complete(); unilateral.mutual_authenticated = false;
    auto delegated = Complete(); delegated.delegated = true;
    for (const auto& invalid : {other, unknown, unilateral, delegated, Continue(), Complete("unsent")}) {
        Observations seen;
        auto exchange = Exchange(seen, {Continue(), invalid});
        REQUIRE(exchange.Receive(401, bare).IsOk());
        CHECK(exchange.Receive(200, server).IsErr());
        CHECK(exchange.Receive(401, bare).IsErr());
        CHECK(seen.inputs.size() == 2);
    }
}

TEST_CASE("Negotiate rejects missing final tokens and challenge restarts", "[negotiate][exchange]") {
    for (const int status : {200, 401}) {
        Observations seen;
        auto exchange = Exchange(seen, {Continue()});
        REQUIRE(exchange.Receive(401, bare).IsOk());
        CHECK(exchange.Receive(status, bare).IsErr());
        CHECK(seen.inputs.size() == 1);
    }
    Observations seen;
    auto exchange = Exchange(seen, {Continue(), Complete("last")});
    REQUIRE(exchange.Receive(401, bare).IsOk());
    REQUIRE(exchange.Receive(401, server).IsOk());
    CHECK(exchange.Receive(401, server).IsErr());
    CHECK(seen.inputs.size() == 2);
}

TEST_CASE("Negotiate bounds token generation and handshake rounds", "[negotiate][exchange]") {
    for (const auto& token : {std::string{}, std::string(49153, 'x'), std::string("NTLMSSP\0", 8)}) {
        Observations seen;
        auto exchange = Exchange(seen, {Continue(token)});
        CHECK(exchange.Receive(401, bare).IsErr());
        CHECK(exchange.Receive(401, bare).IsErr());
        CHECK(seen.inputs.size() == 1);
    }
    Observations seen;
    auto exchange = Exchange(seen, {Continue(), Continue(), Continue(), Continue(), Continue()});
    REQUIRE(exchange.Receive(401, bare).IsOk());
    for (int i = 0; i < 3; ++i) REQUIRE(exchange.Receive(401, server).IsOk());
    CHECK(exchange.Receive(401, server).IsErr());
    CHECK(seen.inputs.size() == 4);
}

TEST_CASE("Negotiate refuses an initial server token before producing a client token", "[negotiate][exchange]") {
    Observations seen;
    auto exchange = Exchange(seen, {});
    CHECK(exchange.Receive(401, server).IsErr());
    CHECK(seen.inputs.empty());
}

TEST_CASE("Negotiate decodes padded and binary server tokens", "[negotiate][exchange]") {
    for (const auto& pair : {std::pair<std::string, std::string>{"YQ==", "a"},
                            {"YWI=", "ab"}, {"YQBi", std::string("a\0b", 3)}}) {
        Observations seen;
        auto exchange = Exchange(seen, {Continue(), Complete()});
        REQUIRE(exchange.Receive(401, bare).IsOk());
        REQUIRE(exchange.Receive(200, {{"WWW-Authenticate", "Negotiate " + pair.first}}).IsOk());
        REQUIRE(seen.inputs.size() == 2);
        CHECK(seen.inputs[1] == pair.second);
    }
}

TEST_CASE("Negotiate accepts its exact token bound and final completion after four rounds", "[negotiate][exchange]") {
    Observations seen;
    auto exchange = Exchange(seen, {Continue(std::string(49152, 'a')), Continue(), Continue(), Continue(), Complete()});
    const auto first = exchange.Receive(401, bare);
    REQUIRE(first.IsOk());
    REQUIRE(first.Value().authorization);
    CHECK(first.Value().authorization->size() == 65546);
    for (int i = 0; i < 3; ++i) REQUIRE(exchange.Receive(401, server).IsOk());
    const auto final = exchange.Receive(200, server);
    REQUIRE(final.IsOk());
    CHECK(final.Value().authenticated);
}

namespace {
class FailingContext final : public INegotiateSecurityContext {
public:
    explicit FailingContext(Observations& observations) : observations_(observations) {}
    ~FailingContext() override { ++observations_.destructions; }
    Result<SecurityContextStep, Error> Step(std::optional<std::string_view>) override {
        observations_.inputs.emplace_back(std::nullopt);
        Error error;
        error.category = ErrorCategory::Authentication;
        error.operation = "Negotiate";
        error.message = "No Kerberos credentials available";
        error.hint = "Acquire a Kerberos ticket in the CLI or MCP process identity.";
        return Result<SecurityContextStep, Error>::Err(std::move(error));
    }
private:
    Observations& observations_;
};
}

TEST_CASE("Negotiate releases failed providers and preserves actionable safe diagnostics", "[negotiate][exchange]") {
    Observations seen;
    NegotiateExchange exchange(std::make_unique<FailingContext>(seen));
    const auto result = exchange.Receive(401, bare);
    REQUIRE(result.IsErr());
    CHECK(result.Error().message == "No Kerberos credentials available");
    CHECK(result.Error().http_status == 401);
    REQUIRE(result.Error().hint);
    CHECK_FALSE(result.Error().hint->empty());
    CHECK(seen.destructions == 1);
    CHECK(exchange.Receive(401, bare).IsErr());
    CHECK(seen.inputs.size() == 1);
    NegotiateExchange absent(nullptr);
    CHECK(absent.Receive(401, bare).IsErr());
}

TEST_CASE("Negotiate rejects a known non-Kerberos mechanism before sending a continuation", "[negotiate][exchange]") {
    Observations seen;
    auto non_kerberos = Continue("wrapped-other-mechanism");
    non_kerberos.mechanism = SecurityMechanism::Other;
    auto exchange = Exchange(seen, {Continue(), non_kerberos});
    REQUIRE(exchange.Receive(401, bare).IsOk());
    CHECK(exchange.Receive(401, server).IsErr());
    CHECK(seen.destructions == 1);
    CHECK(exchange.Receive(401, server).IsErr());
}

TEST_CASE("Negotiate reports credential rejection separately from missing mutual authentication", "[negotiate][exchange]") {
    Observations seen;
    auto exchange = Exchange(seen, {Continue()});
    REQUIRE(exchange.Receive(401, bare).IsOk());
    const auto rejected = exchange.Receive(401, bare);
    REQUIRE(rejected.IsErr());
    CHECK(rejected.Error().message.find("rejected") != std::string::npos);
    CHECK(rejected.Error().http_status == 401);
}

TEST_CASE("Negotiate rejects premature completion delegation and malformed continuations", "[negotiate][exchange]") {
    auto delegated = Continue(); delegated.delegated = true;
    for (const auto& step : {Complete(), delegated}) {
        Observations seen;
        auto exchange = Exchange(seen, {step});
        CHECK(exchange.Receive(401, bare).IsErr());
        CHECK(seen.destructions == 1);
    }
    Observations seen;
    auto exchange = Exchange(seen, {Continue(), Complete("last")});
    REQUIRE(exchange.Receive(401, bare).IsOk());
    REQUIRE(exchange.Receive(401, server).IsOk());
    CHECK(exchange.Receive(200, server).IsErr());
    CHECK(seen.inputs.size() == 2);
    for (const auto* token : {"YR==", "TlRMTVNTUAABAAAA"}) {
        Observations inputs;
        auto malformed = Exchange(inputs, {Continue()});
        REQUIRE(malformed.Receive(401, bare).IsOk());
        const auto rejected = malformed.Receive(401, {{"WWW-Authenticate", std::string("Negotiate ") + token}});
        REQUIRE(rejected.IsErr());
        CHECK(rejected.Error().http_status == 401);
        CHECK(inputs.inputs.size() == 1);
        CHECK(inputs.destructions == 1);
    }
}

TEST_CASE("Negotiate cannot complete mutual authentication before receiving server proof", "[negotiate][exchange]") {
    Observations seen;
    auto exchange = Exchange(seen, {Complete("first")});
    CHECK(exchange.Receive(401, bare).IsErr());
    CHECK(seen.destructions == 1);
    CHECK(exchange.Receive(200, {}).IsErr());
}
