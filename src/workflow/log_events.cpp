#include <erpl_adt/workflow/log_events.hpp>

#include <erpl_adt/adt/log_time.hpp>

#include <algorithm>
#include <limits>
#include <utility>

namespace erpl_adt {

namespace {

// "app:28724:3" -> {"28724", 3}
std::optional<std::pair<std::string, int>> AppMessage(const std::string& id) {
    const auto first = id.find(':');
    const auto last = id.rfind(':');
    if (first == std::string::npos || last <= first + 1) return std::nullopt;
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
    const long seconds = time.empty() ? std::numeric_limits<long>::max() : UtcSeconds(time);
    if (id.rfind("app:", 0) != 0) {
        ids.emplace(id, seconds);
        return;
    }
    if (const auto message = AppMessage(id)) {
        auto& seen = app_messages.emplace(message->first, Seen{message->second, seconds}).first->second;
        seen.message = std::max(seen.message, message->second);
        seen.time = std::max(seen.time, seconds);
    }
}

std::vector<std::string> LogState::IdsSince(const std::string& since) const {
    const long from = UtcSeconds(since);
    std::vector<std::string> recent;
    for (const auto& [log, seen] : app_messages) {
        if (seen.time >= from) {
            recent.push_back("app:" + log + ":" + std::to_string(seen.message));
        }
    }
    for (const auto& [id, time] : ids) {
        if (time >= from) recent.push_back(id);
    }
    std::sort(recent.begin(), recent.end());
    return recent;
}

bool LogState::Has(const LogEvent& event) const {
    if (event.source != "app") return ids.count(event.id) != 0;
    const auto message = AppMessage(event.id);
    if (!message) return false;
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
            known->second = std::move(from);  // the later one also has the open logs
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
        sources[name] = {{"start", at.start}, {"position", at.position}, {"open", at.open}};
    }
    nlohmann::json json = {{"record", "checkpoint"},        {"format", kLogFormatVersion},
                           {"system", checkpoint.system},   {"messages", checkpoint.messages},
                           {"written", checkpoint.written}, {"sources", std::move(sources)}};
    if (!checkpoint.before.empty()) json["before"] = checkpoint.before;
    return json;
}

Result<LogCheckpoint, std::string> LogCheckpointFromJson(const nlohmann::json& json) {
    using R = Result<LogCheckpoint, std::string>;
    if (!json.is_object() || json.value("record", "") != "checkpoint" || !json.contains("format") ||
        !json["format"].is_number_integer()) {
        return R::Err("it is not a log export");
    }
    if (json["format"].get<int>() != kLogFormatVersion) {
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
    if (const auto before = json.find("before"); before != json.end() && before->is_array()) {
        for (const auto& id : *before) {
            if (id.is_string()) checkpoint.before.push_back(id.get<std::string>());
        }
    }
    for (const auto& [name, at] : sources->items()) {
        const auto& known = LogSources();
        LogPosition position;
        if (at.is_object()) {
            position.start = text(at, "start");
            position.position = text(at, "position");
            for (const auto& log : at.value("open", nlohmann::json::array())) {
                if (log.is_string()) position.open.push_back(log.get<std::string>());
            }
        }
        if (position.position.empty() || position.start.empty() ||
            std::find(known.begin(), known.end(), name) == known.end()) {
            return R::Err("its checkpoint is damaged");
        }
        checkpoint.sources[name] = std::move(position);
    }
    return R::Ok(std::move(checkpoint));
}

}  // namespace erpl_adt
