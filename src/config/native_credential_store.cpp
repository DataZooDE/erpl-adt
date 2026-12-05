#include <erpl_adt/config/profile_credential_store.hpp>

#ifdef __linux__
#include <dbus/dbus.h>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <new>
#include <vector>

namespace erpl_adt {
namespace {
using Failure = CredentialStoreError;
using Status = Result<void, Failure>;
using Secret = Result<std::string, Failure>;
constexpr std::size_t kMaximumPayloadBytes = 2048;
constexpr const char* kServicePath = "/org/freedesktop/secrets";
constexpr const char* kServiceInterface = "org.freedesktop.Secret.Service";
constexpr const char* kItemInterface = "org.freedesktop.Secret.Item";
constexpr const char* kCollectionInterface = "org.freedesktop.Secret.Collection";
struct MessageDeleter { void operator()(DBusMessage* value) const { dbus_message_unref(value); } };
using Message = std::unique_ptr<DBusMessage, MessageDeleter>;
struct ConnectionDeleter {
    void operator()(DBusConnection* value) const {
        dbus_connection_close(value);
        dbus_connection_unref(value);
    }
};
using Connection = std::unique_ptr<DBusConnection, ConnectionDeleter>;
struct AddressDeleter {
    void operator()(DBusAddressEntry** value) const { dbus_address_entries_free(value); }
};
class BusError {
public:
    BusError() { dbus_error_init(&error_); }
    ~BusError() { dbus_error_free(&error_); }
    BusError(const BusError&) = delete;
    BusError& operator=(const BusError&) = delete;
    DBusError* Get() { return &error_; }
    Failure Classification() const {
        if (!error_.name) return Failure::Unavailable;
        if (std::strcmp(error_.name, "org.freedesktop.Secret.Error.IsLocked") == 0) return Failure::Locked;
        if (std::strcmp(error_.name, DBUS_ERROR_ACCESS_DENIED) == 0) return Failure::Denied;
        if (std::strcmp(error_.name, "org.freedesktop.Secret.Error.NoSuchObject") == 0) return Failure::Missing;
        return Failure::Unavailable;
    }
private:
    DBusError error_{};
};
void RequireMemory(dbus_bool_t success) { if (!success) throw std::bad_alloc(); }
void Text(DBusMessageIter& target, const char* value, int type = DBUS_TYPE_STRING) {
    RequireMemory(dbus_message_iter_append_basic(&target, type, &value));
}
void Container(DBusMessageIter& parent, int type, const char* signature,
               const std::function<void(DBusMessageIter&)>& append) {
    DBusMessageIter child{};
    RequireMemory(dbus_message_iter_open_container(&parent, type, signature, &child));
    append(child);
    RequireMemory(dbus_message_iter_close_container(&parent, &child));
}
void Attributes(DBusMessageIter& parent, const ProfileId& id) {
    Container(parent, DBUS_TYPE_ARRAY, "{ss}", [&](DBusMessageIter& array) {
        const auto attribute = [&](const char* key, const char* value) {
            Container(array, DBUS_TYPE_DICT_ENTRY, nullptr, [&](DBusMessageIter& entry) {
                Text(entry, key); Text(entry, value);
            });
        };
        attribute("application", "erpl-adt");
        attribute("profile_id", id.Value().c_str());
    });
}
std::string ReadText(DBusMessageIter& value) {
    const char* text = nullptr;
    dbus_message_iter_get_basic(&value, &text);
    return text ? std::string(text) : std::string();
}
std::vector<std::string> ReadPaths(DBusMessageIter& array) {
    DBusMessageIter child{};
    dbus_message_iter_recurse(&array, &child);
    std::vector<std::string> paths;
    while (dbus_message_iter_get_arg_type(&child) != DBUS_TYPE_INVALID) {
        paths.push_back(ReadText(child));
        dbus_message_iter_next(&child);
    }
    return paths;
}

class SecretServiceStore final : public IProfileCredentialStore {
public:
    explicit SecretServiceStore(Connection connection) : connection_(std::move(connection)) {}
    Status Initialize() {
        const auto owner = Call("org.freedesktop.DBus", "/org/freedesktop/DBus",
            "org.freedesktop.DBus", "GetNameOwner", "s", [](DBusMessageIter& args) {
                Text(args, "org.freedesktop.secrets");
            });
        if (owner.IsErr()) return Status::Err(owner.Error());
        DBusMessageIter value{};
        dbus_message_iter_init(owner.Value().get(), &value);
        owner_ = ReadText(value);
        // Pin the current service owner. A replacement daemon cannot inherit a
        // partially completed operation, and service activation stays disabled.
        const auto session = Request(kServicePath, kServiceInterface, "OpenSession", "vo",
            [](DBusMessageIter& args) {
                Text(args, "plain");
                Container(args, DBUS_TYPE_VARIANT, "s", [](DBusMessageIter& variant) { Text(variant, ""); });
            });
        if (session.IsErr()) return Status::Err(session.Error());
        dbus_message_iter_init(session.Value().get(), &value);
        DBusMessageIter output{};
        dbus_message_iter_recurse(&value, &output);
        // "plain" has no negotiation output. GNOME Keyring sends an empty
        // string, KDE's ksecretd (KWallet) an empty byte array: both mean none.
        const int type = dbus_message_iter_get_arg_type(&output);
        const bool empty_text = type == DBUS_TYPE_STRING && ReadText(output).empty();
        bool empty_bytes = false;
        if (type == DBUS_TYPE_ARRAY && dbus_message_iter_get_element_type(&output) == DBUS_TYPE_BYTE) {
            DBusMessageIter bytes{};
            dbus_message_iter_recurse(&output, &bytes);
            empty_bytes = dbus_message_iter_get_arg_type(&bytes) == DBUS_TYPE_INVALID;
        }
        if (!empty_text && !empty_bytes) return Status::Err(Failure::Invalid);
        dbus_message_iter_next(&value);
        session_ = ReadText(value);
        if (session_ == "/" || session_.empty()) return Status::Err(Failure::Invalid);
        return Status::Ok();
    }
    Secret Read(const ProfileId& id) override {
        const auto item = Find(id);
        if (item.IsErr()) return Secret::Err(item.Error());
        const auto response = Request(item.Value().c_str(), kItemInterface, "GetSecret", "(oayays)",
            [&](DBusMessageIter& args) { Text(args, session_.c_str(), DBUS_TYPE_OBJECT_PATH); });
        if (response.IsErr()) return Secret::Err(response.Error());
        DBusMessageIter root{}, value{}, array{};
        dbus_message_iter_init(response.Value().get(), &root);
        dbus_message_iter_recurse(&root, &value);
        if (ReadText(value) != session_) return Secret::Err(Failure::Invalid);
        dbus_message_iter_next(&value);
        dbus_message_iter_recurse(&value, &array);
        if (dbus_message_iter_get_arg_type(&array) != DBUS_TYPE_INVALID) return Secret::Err(Failure::Invalid);
        dbus_message_iter_next(&value);
        dbus_message_iter_recurse(&value, &array);
        const unsigned char* bytes = nullptr;
        int size = 0;
        dbus_message_iter_get_fixed_array(&array, &bytes, &size);
        if (size <= 0 || static_cast<std::size_t>(size) > kMaximumPayloadBytes)
            return Secret::Err(Failure::Invalid);
        return Secret::Ok(std::string(reinterpret_cast<const char*>(bytes), static_cast<std::size_t>(size)));
    }
    Status Create(const ProfileId& id, std::string_view payload) override {
        if (payload.empty() || payload.size() > kMaximumPayloadBytes) return Status::Err(Failure::Invalid);
        const auto existing = Find(id);
        if (existing.IsOk()) return Status::Err(Failure::Conflict);
        if (existing.Error() != Failure::Missing) return Status::Err(existing.Error());
        const auto collection = DefaultCollection();
        if (collection.IsErr()) return Status::Err(collection.Error());
        const auto created = Request(collection.Value().c_str(), kCollectionInterface, "CreateItem", "oo",
            [&](DBusMessageIter& args) {
                Container(args, DBUS_TYPE_ARRAY, "{sv}", [&](DBusMessageIter& properties) {
                    Container(properties, DBUS_TYPE_DICT_ENTRY, nullptr, [&](DBusMessageIter& entry) {
                        Text(entry, "org.freedesktop.Secret.Item.Label");
                        Container(entry, DBUS_TYPE_VARIANT, "s", [](DBusMessageIter& value) {
                            Text(value, "erpl-adt connection credential");
                        });
                    });
                    Container(properties, DBUS_TYPE_DICT_ENTRY, nullptr, [&](DBusMessageIter& entry) {
                        Text(entry, "org.freedesktop.Secret.Item.Attributes");
                        Container(entry, DBUS_TYPE_VARIANT, "a{ss}", [&](DBusMessageIter& value) { Attributes(value, id); });
                    });
                });
                Container(args, DBUS_TYPE_STRUCT, nullptr, [&](DBusMessageIter& secret) {
                    Text(secret, session_.c_str(), DBUS_TYPE_OBJECT_PATH);
                    Container(secret, DBUS_TYPE_ARRAY, "y", [](DBusMessageIter&) {});
                    Container(secret, DBUS_TYPE_ARRAY, "y", [&](DBusMessageIter& bytes) {
                        const auto* data = reinterpret_cast<const unsigned char*>(payload.data());
                        RequireMemory(dbus_message_iter_append_fixed_array(&bytes, DBUS_TYPE_BYTE, &data,
                            static_cast<int>(payload.size())));
                    });
                    Text(secret, "application/json");
                });
                const dbus_bool_t replace = false;
                RequireMemory(dbus_message_iter_append_basic(&args, DBUS_TYPE_BOOLEAN, &replace));
            });
        if (created.IsErr()) return Status::Err(created.Error());
        DBusMessageIter value{};
        dbus_message_iter_init(created.Value().get(), &value);
        const auto path = ReadText(value);
        dbus_message_iter_next(&value);
        if (ReadText(value) != "/") return Status::Err(Failure::Denied);
        return path != "/" ? Status::Ok() : Status::Err(Failure::Invalid);
    }
    Status Remove(const ProfileId& id) override {
        const auto item = Find(id);
        if (item.IsErr()) return Status::Err(item.Error());
        const auto response = Request(item.Value().c_str(), kItemInterface, "Delete", "o");
        if (response.IsErr()) return Status::Err(response.Error());
        DBusMessageIter value{};
        dbus_message_iter_init(response.Value().get(), &value);
        return ReadText(value) == "/" ? Status::Ok() : Status::Err(Failure::Denied);
    }
private:
    using Reply = Result<Message, Failure>;
    Reply Call(const char* destination, const char* path, const char* interface, const char* method,
               const char* signature, const std::function<void(DBusMessageIter&)>& append = {}) {
        Message message(dbus_message_new_method_call(destination, path, interface, method));
        if (!message) throw std::bad_alloc();
        dbus_message_set_auto_start(message.get(), false);
        if (append) {
            DBusMessageIter arguments{};
            dbus_message_iter_init_append(message.get(), &arguments);
            append(arguments);
        }
        BusError error;
        Message reply(dbus_connection_send_with_reply_and_block(connection_.get(), message.get(), 5000, error.Get()));
        if (!reply) return Reply::Err(error.Classification());
        if (!dbus_message_has_signature(reply.get(), signature)) return Reply::Err(Failure::Invalid);
        return Reply::Ok(std::move(reply));
    }
    Reply Request(const char* path, const char* interface, const char* method, const char* signature,
                  const std::function<void(DBusMessageIter&)>& append = {}) {
        return Call(owner_.c_str(), path, interface, method, signature, append);
    }
    Secret Find(const ProfileId& id) {
        const auto response = Request(kServicePath, kServiceInterface, "SearchItems", "aoao",
            [&](DBusMessageIter& args) { Attributes(args, id); });
        if (response.IsErr()) return Secret::Err(response.Error());
        DBusMessageIter value{};
        dbus_message_iter_init(response.Value().get(), &value);
        const auto unlocked = ReadPaths(value);
        dbus_message_iter_next(&value);
        const auto locked = ReadPaths(value);
        if (unlocked.size() + locked.size() > 1) return Secret::Err(Failure::Conflict);
        if (!locked.empty()) return Secret::Err(Failure::Locked);
        if (unlocked.empty()) return Secret::Err(Failure::Missing);
        return Secret::Ok(unlocked.front());
    }
    Secret DefaultCollection() {
        const auto response = Request(kServicePath, kServiceInterface, "ReadAlias", "o",
            [](DBusMessageIter& args) { Text(args, "default"); });
        if (response.IsErr()) return Secret::Err(response.Error());
        DBusMessageIter value{};
        dbus_message_iter_init(response.Value().get(), &value);
        const auto path = ReadText(value);
        if (path == "/" || path == "/org/freedesktop/secrets/collection/session")
            return Secret::Err(Failure::Unavailable);
        const auto state = Request(path.c_str(), "org.freedesktop.DBus.Properties", "Get", "v",
            [](DBusMessageIter& args) { Text(args, kCollectionInterface); Text(args, "Locked"); });
        if (state.IsErr()) return Secret::Err(state.Error());
        dbus_message_iter_init(state.Value().get(), &value);
        DBusMessageIter contents{};
        dbus_message_iter_recurse(&value, &contents);
        if (dbus_message_iter_get_arg_type(&contents) != DBUS_TYPE_BOOLEAN) return Secret::Err(Failure::Invalid);
        dbus_bool_t locked = false;
        dbus_message_iter_get_basic(&contents, &locked);
        return locked ? Secret::Err(Failure::Locked) : Secret::Ok(path);
    }
    Connection connection_;
    std::string owner_;
    std::string session_;
};
}

Result<std::unique_ptr<IProfileCredentialStore>, CredentialStoreError>
CreateNativeProfileCredentialStore(const NativeCredentialStoreOptions& options) {
    using Store = Result<std::unique_ptr<IProfileCredentialStore>, CredentialStoreError>;
    if (options.keychain) return Store::Err(Failure::Invalid);
    const auto* address = std::getenv("DBUS_SESSION_BUS_ADDRESS");
    if (!address || std::strncmp(address, "unix:", 5) != 0) return Store::Err(Failure::Unavailable);
    BusError error;
    DBusAddressEntry** raw_entries = nullptr;
    int count = 0;
    const auto parsed = dbus_parse_address(address, &raw_entries, &count, error.Get());
    const std::unique_ptr<DBusAddressEntry*, AddressDeleter> entries(raw_entries);
    if (!parsed || count == 0) return Store::Err(Failure::Unavailable);
    for (int index = 0; index < count; ++index) {
        if (std::strcmp(dbus_address_entry_get_method(entries.get()[index]), "unix") != 0)
            return Store::Err(Failure::Unavailable);
    }
    Connection connection(dbus_connection_open_private(address, error.Get()));
    if (!connection) return Store::Err(error.Classification());
    dbus_connection_set_exit_on_disconnect(connection.get(), false);
    if (!dbus_bus_register(connection.get(), error.Get())) return Store::Err(error.Classification());
    auto store = std::make_unique<SecretServiceStore>(std::move(connection));
    const auto initialized = store->Initialize();
    if (initialized.IsErr()) return Store::Err(initialized.Error());
    return Store::Ok(std::move(store));
}
}
#elif !defined(__APPLE__) && !defined(_WIN32)
namespace erpl_adt {
Result<std::unique_ptr<IProfileCredentialStore>, CredentialStoreError>
CreateNativeProfileCredentialStore(const NativeCredentialStoreOptions&) {
    return Result<std::unique_ptr<IProfileCredentialStore>, CredentialStoreError>::Err(
        CredentialStoreError::Unavailable);
}
}
#endif

#ifndef __APPLE__
namespace erpl_adt {
Result<void, CredentialStoreError> ConfigureNativeCredentialRuntime() {
    return Result<void, CredentialStoreError>::Ok();
}
}
#endif
