#include <catch2/catch_test_macros.hpp>

#include <erpl_adt/config/mcp_client_config.hpp>

#include <string>

using namespace erpl_adt;

namespace {
McpClientLaunch Codex() {
    McpClientLaunch launch;
    launch.client = "codex";
    launch.name = "erpl-adt";
    launch.executable = R"(C:\Program Files\ERPL\erpl-adt.exe)";
    launch.arguments = {"--profile", "DEV \"main\"", "mcp"};
    launch.forwarded_variables = {"LOCALAPPDATA"};
    return launch;
}
} // namespace

TEST_CASE("Codex table quotes paths and arguments", "[config][mcp_client]") {
    const auto table = CodexServerToml(Codex());
    REQUIRE(table.IsOk());
    CHECK(table.Value() ==
          "[mcp_servers.erpl-adt]\n"
          "command = \"C:\\\\Program Files\\\\ERPL\\\\erpl-adt.exe\"\n"
          "args = [\"--profile\", \"DEV \\\"main\\\"\", \"mcp\"]\n"
          "env_vars = [\"LOCALAPPDATA\"]\n");
}

TEST_CASE("Codex server names must be bare TOML keys", "[config][mcp_client]") {
    auto launch = Codex();
    launch.name = "erpl adt";
    CHECK(CodexServerToml(launch).IsErr());
}

TEST_CASE("Appending to config.toml keeps it and refuses an existing server", "[config][mcp_client]") {
    const std::string existing = "model = \"o3\"\n[mcp_servers.other]\ncommand = \"x\"";
    const auto appended = AppendCodexServer(existing, Codex());
    REQUIRE(appended.IsOk());
    CHECK(appended.Value().rfind(existing + "\n\n[mcp_servers.erpl-adt]\n", 0) == 0);

    CHECK(AppendCodexServer("[mcp_servers.erpl-adt]\ncommand = \"x\"\n", Codex()).IsErr());
    CHECK(AppendCodexServer("  [mcp_servers.\"erpl-adt\"]\n", Codex()).IsErr());
    CHECK(AppendCodexServer("[mcp_servers.erpl-adt.tools.adt_discover]\n", Codex()).IsErr());
    CHECK(AppendCodexServer("mcp_servers.erpl-adt.command = \"x\"\n", Codex()).IsErr());
    // Every valid spelling of the same table is found (crew review F4).
    for (const char* spelling : {"[mcp_servers.erpl-adt ]\n", "[ mcp_servers.erpl-adt]\n",
                                 "[mcp_servers . erpl-adt]\n", "[mcp_servers.'erpl-adt']\n",
                                 "[\"mcp_servers\".\"erpl-adt\"]\n", "\"mcp_servers\".erpl-adt.command = \"x\"\n",
                                 "mcp_servers = { erpl-adt = { command = \"x\" } }\n", "[mcp_servers]\nerpl-adt = {}\n",
                                 "[[mcp_servers.erpl-adt]]\n"}) {
        INFO(spelling);
        CHECK(AppendCodexServer(spelling, Codex()).IsErr());
    }
    // A key named like the server inside another table is not a conflict.
    CHECK(AppendCodexServer("[profiles.x]\nmcp_servers = 1\n", Codex()).IsOk());
    CHECK(AppendCodexServer("[mcp_servers.erpl-adt-old]\n", Codex()).IsOk());
    CHECK(AppendCodexServer("", Codex()).IsOk());
}

TEST_CASE("JSON clients accept agy and reject codex", "[config][mcp_client]") {
    auto launch = Codex();
    CHECK(MergeMcpClientConfig(nlohmann::ordered_json::object(), launch, false).IsErr());
    launch.client = "agy";
    const auto merged = MergeMcpClientConfig(nlohmann::ordered_json::object(), launch, false);
    REQUIRE(merged.IsOk());
    CHECK(merged.Value()["mcpServers"]["erpl-adt"]["args"][1] == "DEV \"main\"");
    CHECK_FALSE(merged.Value()["mcpServers"]["erpl-adt"].contains("type"));
}
