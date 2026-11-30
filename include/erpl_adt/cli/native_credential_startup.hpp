#pragma once
namespace erpl_adt {
struct CommandArgs;
// Resolve references only, before background threads or provider loading.
// Unrelated authentication modes must retain their OS interaction policy.
[[nodiscard]] bool NeedsNativeCredentialStartup(const CommandArgs& arguments);
}
