#include <erpl_adt/workflow/log_events.hpp>

#include <erpl_adt/adt/dumps.hpp>
#include <erpl_adt/adt/log_time.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iterator>
#include <limits>
#include <utility>

namespace erpl_adt {

namespace {

constexpr std::int64_t kUnknownTime = std::numeric_limits<std::int64_t>::max();

// "app:28724:3" -> {"28724", 3}; nullopt for any other id.
std::optional<std::pair<std::string, int>> AppMessage(const std::string& id) {
    if (id.rfind("app:", 0) != 0) return std::nullopt;
    const std::size_t first = 3;
    const auto last = id.rfind(':');
    if (last <= first + 1) return std::nullopt;
    const auto number = id.substr(last + 1);
    if (number.empty() || number.size() > 9 ||
        number.find_first_not_of("0123456789") != std::string::npos) {
        return std::nullopt;
    }
    return std::pair{id.substr(first + 1, last - first - 1), std::stoi(number)};
}

}  // namespace

const std::vector<std::string>& LogSources() {
    static const std::vector<std::string> sources = {"app", "jobs", "gateway", "dumps"};
    return sources;
}

void LogState::Add(const std::string& id, const std::string& time) {
    const std::int64_t seconds = time.empty() ? kUnknownTime : UtcSeconds(time);
    if (const auto message = AppMessage(id)) {
        auto& seen = app_messages.emplace(message->first, Seen{message->second, seconds}).first->second;
        seen.message = std::max(seen.message, message->second);
        seen.time = std::max(seen.time, seconds);
    } else {
        ids.emplace(id, seconds);
    }
}

void LogState::Forget(const std::string& source, const std::string& time) {
    const auto prefix = source + ":";
    const std::int64_t before = UtcSeconds(time);
    for (auto it = ids.begin(); it != ids.end();) {
        const bool drop = it->second < before && it->first.rfind(prefix, 0) == 0;
        it = drop ? ids.erase(it) : std::next(it);
    }
}

std::vector<std::pair<std::string, std::string>> LogState::IdsSince(
    const std::string& since) const {
    const std::int64_t from = UtcSeconds(since);
    const auto text = [](std::int64_t time) {
        return time == kUnknownTime
                   ? std::string()
                   : DumpTime(std::chrono::system_clock::time_point(std::chrono::seconds(time)));
    };
    std::vector<std::pair<std::string, std::string>> recent;
    for (const auto& [log, seen] : app_messages) {
        if (seen.time >= from) {
            recent.emplace_back("app:" + log + ":" + std::to_string(seen.message), text(seen.time));
        }
    }
    for (const auto& [id, time] : ids) {
        if (time >= from) recent.emplace_back(id, text(time));
    }
    std::sort(recent.begin(), recent.end());
    return recent;
}

bool LogState::Has(const LogEvent& event) const {
    const auto message = AppMessage(event.id);
    if (!message) return ids.count(event.id) != 0;
    const auto at = app_messages.find(message->first);
    return at != app_messages.end() && at->second.message >= message->second;
}

void LogState::Merge(LogState earlier) {
    ids.merge(earlier.ids);
    for (const auto& [log, before] : earlier.app_messages) {
        auto& seen = app_messages.emplace(log, before).first->second;
        seen.message = std::max(seen.message, before.message);
        seen.time = std::max(seen.time, before.time);
    }
    if (!earlier.checkpoint) return;
    if (!checkpoint) {
        checkpoint = std::move(earlier.checkpoint);
        return;
    }
    for (auto& [source, from] : earlier.checkpoint->sources) {
        const auto known = checkpoint->sources.find(source);
        if (known == checkpoint->sources.end()) {
            checkpoint->sources[source] = std::move(from);
        } else if (from.position > known->second.position) {
            known->second = std::move(from);  // the later one also has the logs to retry
        }
    }
}

nlohmann::json LogEventToJson(const LogEvent& event) {
    nlohmann::json json = {{"record", "event"},     {"source", event.source},
                           {"id", event.id},        {"time", nullptr},
                           {"severity", event.severity}, {"user", event.user},
                           {"object", event.object}, {"text", event.text},
                           {"system", event.system}, {"details", event.details}};
    if (!event.time.empty()) json["time"] = event.time;
    return json;
}

nlohmann::json LogCheckpointToJson(const LogCheckpoint& checkpoint) {
    nlohmann::json sources = nlohmann::json::object();
    for (const auto& [name, at] : checkpoint.sources) {
        nlohmann::json retry = nlohmann::json::array();
        for (const auto& log : at.retry) {
            retry.push_back(
                {{"log", log.log}, {"tries", log.tries}, {"not_before", log.not_before}});
        }
        sources[name] = {
            {"start", at.start}, {"position", at.position}, {"retry", std::move(retry)}};
    }
    nlohmann::json json = {{"record", "checkpoint"},        {"format", kLogFormatVersion},
                           {"system", checkpoint.system},   {"messages", checkpoint.messages},
                           {"written", checkpoint.written}, {"sources", std::move(sources)}};
    if (!checkpoint.carried.empty()) {
        auto& carried = json["carried"] = nlohmann::json::object();
        for (const auto& [id, time] : checkpoint.carried) carried[id] = time;
    }
    return json;
}

Result<LogCheckpoint, std::string> LogCheckpointFromJson(const nlohmann::json& json) {
    using R = Result<LogCheckpoint, std::string>;
    if (!json.is_object() || json.value("record", nlohmann::json()) != "checkpoint" || !json.contains("format") ||
        !json["format"].is_number_integer()) {
        return R::Err("it is not a log export");
    }
    if (json["format"] != kLogFormatVersion) {
        return R::Err("it has format version " + json["format"].dump() +
                      ", this erpl-adt knows version " + std::to_string(kLogFormatVersion));
    }
    LogCheckpoint checkpoint;
    const auto text = [](const nlohmann::json& object, const char* key) {
        const auto at = object.find(key);
        return at != object.end() && at->is_string() ? at->get<std::string>() : std::string();
    };
    checkpoint.system = text(json, "system");
    checkpoint.written = text(json, "written");
    const auto messages = json.find("messages");
    const auto sources = json.find("sources");
    if (checkpoint.system.empty() || messages == json.end() || !messages->is_boolean() ||
        sources == json.end() || !sources->is_object()) {
        return R::Err("its checkpoint is damaged");
    }
    checkpoint.messages = messages->get<bool>();
    if (const auto carried = json.find("carried"); carried != json.end()) {
        if (!carried->is_object()) return R::Err("its checkpoint is damaged");
        for (const auto& [id, value] : carried->items()) {
            const auto time = value.is_string() ? value.get<std::string>() : "?";
            if (!time.empty() && !IsLogTime(time)) return R::Err("its checkpoint is damaged");
            checkpoint.carried.emplace_back(id, time);
        }
    }
    for (const auto& [name, at] : sources->items()) {
        const auto& known = LogSources();
        LogPosition position;
        if (at.is_object()) {
            position.start = text(at, "start");
            position.position = text(at, "position");
            for (const auto& log : at.value("retry", nlohmann::json::array())) {
                const auto tries = log.is_object() ? log.value("tries", nlohmann::json())
                                                   : nlohmann::json();
                LogRetry retry;
                if (tries.is_number_integer()) {
                    retry = {text(log, "log"), tries.get<int>(), text(log, "not_before")};
                }
                if (retry.log.empty() || !IsLogTime(retry.not_before)) {
                    return R::Err("its checkpoint is damaged");
                }
                position.retry.push_back(std::move(retry));
            }
        }
        if (!IsLogTime(position.position) || !IsLogTime(position.start) ||
            std::find(known.begin(), known.end(), name) == known.end()) {
            return R::Err("its checkpoint is damaged");
        }
        checkpoint.sources[name] = std::move(position);
    }
    return R::Ok(std::move(checkpoint));
}

}  // namespace erpl_adt
