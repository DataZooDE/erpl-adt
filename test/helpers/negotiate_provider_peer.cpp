// Test-only subprocess protocol. Tokens travel only through private parent pipes.
#include "../../src/adt/gss_negotiate_context.hpp"
#include <nlohmann/json.hpp>
#include <iostream>
#include <string>

namespace {
std::string Hex(const std::string& bytes) {
    constexpr char digits[] = "0123456789abcdef";
    std::string result;
    for (const unsigned char byte : bytes) {
        result += digits[byte >> 4]; result += digits[byte & 15];
    }
    return result;
}
std::string Unhex(const std::string& value) {
    if (value.size() % 2 != 0 || value.size() > 98304) throw std::invalid_argument("Invalid test frame");
    std::string result;
    for (std::size_t i = 0; i < value.size(); i += 2) {
        result += static_cast<char>(std::stoul(value.substr(i, 2), nullptr, 16));
    }
    return result;
}
}
int main(int argc, char** argv) {
    using namespace erpl_adt::detail;
    if (argc != 3 && argc != 4) return 2;
    if (argc == 4 && std::string(argv[3]) != "tls") return 2;
    const auto mode = argc == 4 ? KerberosContextMode::TlsAuthenticatedKerberos : KerberosContextMode::MutualSpnego;
    const auto binding = Unhex(argv[2]);
    auto context = CreateGssNegotiateContext(argv[1], binding, mode);
    if (context.IsErr()) {
        std::cout << nlohmann::json{{"error", context.Error().message}}.dump() << std::endl;
        return 1;
    }
    std::cout << "{\"ready\":true}" << std::endl;
    std::string line;
    while (std::getline(std::cin, line)) {
        try {
            auto command = nlohmann::json::parse(line);
            if (command.value("reset", false)) {
                context = decltype(context)::Err(erpl_adt::Error{}); // Drop library before re-opening.
                context = CreateGssNegotiateContext(argv[1], binding, mode);
                std::cout << (context.IsOk() ? nlohmann::json{{"ready", true}}
                    : nlohmann::json{{"error", context.Error().message}}).dump() << std::endl;
                continue;
            }
            if (context.IsErr()) {
                std::cout << "{\"error\":\"No usable context\"}" << std::endl;
                continue;
            }
            std::optional<std::string> input;
            if (!command.at("token").is_null()) input = Unhex(command.at("token").get<std::string>());
            auto result = context.Value()->Step(input ? std::optional<std::string_view>(*input) : std::nullopt);
            if (result.IsErr()) {
                std::cout << nlohmann::json{{"error", result.Error().message}}.dump() << std::endl;
                continue;
            }
            const auto& step = result.Value();
            std::cout << nlohmann::json{
                {"complete", step.state == SecurityContextState::Complete},
                {"kerberos", step.mechanism == SecurityMechanism::Kerberos},
                {"mutual", step.mutual_authenticated}, {"delegated", step.delegated},
                {"token", Hex(step.output_token)}}.dump() << std::endl;
        } catch (const std::exception&) {
            std::cout << "{\"error\":\"Invalid test frame\"}" << std::endl;
            return 2;
        }
    }
}
