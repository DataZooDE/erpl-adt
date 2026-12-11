#include <erpl_adt/adt/classic_engine.hpp>

#include <cmrc/cmrc.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <sstream>

CMRC_DECLARE(erpl_abap);

namespace erpl_adt {

namespace {

constexpr const char* kEngineResource = "zcl_erpl_classic_engine.abap";
constexpr const char* kTemplateClass = "zcl_erpl_classic_engine";
constexpr const char* kOpsMarker = "\"@@OPS@@";
constexpr size_t kChunk = 200;
constexpr const char* kFailedPrefix = "@FAILED ";

void ReplaceAll(std::string& text, const std::string& from, const std::string& to);

// The engine class: the base file plus every per-type part
// (engine_<type>.abap, sorted by name). A part holds its definitions after
// the line "@@DEFINITIONS and its implementations after "@@IMPLEMENTATIONS.
std::string ComposeEngineTemplate() {
    auto fs = cmrc::erpl_abap::get_filesystem();
    auto base_file = fs.open(kEngineResource);
    std::string base(base_file.begin(), base_file.end());

    std::vector<std::string> parts;
    for (const auto& entry : fs.iterate_directory("")) {
        const auto& name = entry.filename();
        if (entry.is_file() && name.rfind("engine_", 0) == 0) {
            parts.push_back(name);
        }
    }
    std::sort(parts.begin(), parts.end());

    std::string definitions;
    std::string implementations;
    for (const auto& name : parts) {
        auto file = fs.open(name);
        std::string text(file.begin(), file.end());
        const std::string def_marker = "\"@@DEFINITIONS\n";
        const std::string impl_marker = "\"@@IMPLEMENTATIONS\n";
        auto def = text.find(def_marker);
        auto impl = text.find(impl_marker);
        if (def == std::string::npos || impl == std::string::npos || impl < def) {
            continue;  // malformed part: caught by the unit test on composition
        }
        definitions += text.substr(def + def_marker.size(), impl - def - def_marker.size());
        implementations += text.substr(impl + impl_marker.size());
    }
    ReplaceAll(base, "    \"@@TYPE_DEFINITIONS@@\n", definitions);
    ReplaceAll(base, "  \"@@TYPE_IMPLEMENTATIONS@@\n", implementations);
    return base;
}

const std::string& EngineTemplate() {
    static const std::string text = ComposeEngineTemplate();
    return text;
}

std::string ToLower(std::string s) {
    for (auto& c : s) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

void ReplaceAll(std::string& text, const std::string& from, const std::string& to) {
    size_t pos = 0;
    while ((pos = text.find(from, pos)) != std::string::npos) {
        text.replace(pos, from.size(), to);
        pos += to.size();
    }
}

Error EngineError(const std::string& message, const std::string& output) {
    Error err;
    err.operation = "ClassicEngine";
    err.endpoint = "classrun";
    err.message = message;
    err.sap_error = output.size() > 4000 ? output.substr(0, 4000) : output;
    err.category = ErrorCategory::Internal;
    return err;
}

// Splits "a b c rest of text" into the first `n` words and the remainder.
std::vector<std::string> SplitWords(const std::string& line, size_t n) {
    std::vector<std::string> parts;
    size_t pos = 0;
    while (parts.size() < n && pos < line.size()) {
        auto space = line.find(' ', pos);
        if (space == std::string::npos) {
            parts.push_back(line.substr(pos));
            pos = line.size();
            break;
        }
        parts.push_back(line.substr(pos, space - pos));
        pos = space + 1;
    }
    parts.push_back(pos < line.size() ? line.substr(pos) : std::string());
    return parts;
}

}  // namespace

std::string AbapQuote(const std::string& value) {
    std::string out = "'";
    for (char c : value) {
        out += c;
        if (c == '\'') {
            out += '\'';
        }
    }
    out += "'";
    return out;
}

EngineOp SystemInfoOp() {
    return {"system_info( ).", ""};
}

EngineOp GuardedOp(const EngineOp& op, const std::string& owner,
                   const std::vector<std::string>& required) {
    std::string needed;
    for (const auto& r : required) {
        needed += (needed.empty() ? "" : ",") + r;
    }
    return {"IF op_guard( op_owner = " + AbapQuote(owner) + " requires = " + AbapQuote(needed) +
                " ) = abap_true.\n      " + op.call + "\n    ENDIF.",
            op.payload};
}

std::string DynproWorkingName(const std::string& program, const std::string& screen) {
    std::string name = program;
    if (name.size() < 40) {
        name.append(40 - name.size(), ' ');
    }
    return name + screen;
}

EngineOp ActivateObjectsOp(const std::vector<WorkingObject>& objects) {
    std::string lines;
    for (const auto& o : objects) {
        lines += o.owner + "\t" + o.object + "\t" + o.obj_name + "\n";
    }
    return {"activate_objects( ).", lines};
}

namespace {

// ABAP text string literal: `...` with backquotes doubled.
std::string AbapStringLiteral(const std::string& value) {
    std::string out = "`";
    for (char c : value) {
        out += c;
        if (c == '`') {
            out += '`';
        }
    }
    out += "`";
    return out;
}

// The statements of operation number `number` (1-based) inside RUN_OPS.
std::string RenderOp(size_t number, const EngineOp& op) {
    std::ostringstream body;
    body << "op = '" << number << "'.\n";
    if (!op.payload.empty()) {
        body << "    CLEAR chunks.\n";
        const auto b64 = EncodeBase64(op.payload);
        for (size_t off = 0; off < b64.size(); off += kChunk) {
            body << "    APPEND `" << b64.substr(off, kChunk) << "` TO chunks.\n";
        }
    }
    // Each operation in its own TRY: an exception fails it, not the run.
    body << "    TRY.\n"
         << "    " << op.call << "\n"
         << "      CATCH cx_root INTO op_exc.\n"
         << "        emit( kind = 'ERR' text = op_exc->get_text( ) ).\n"
         << "        emit_rc( 99 ).\n"
         << "    ENDTRY.\n"
         << "    op_done( ).\n    ";
    return body.str();
}

}  // namespace

size_t CountAbapLiterals(const std::string& source) {
    size_t count = 0;
    std::istringstream lines(source);
    std::string line;
    while (std::getline(lines, line)) {
        if (!line.empty() && line[0] == '*') {
            continue;  // comment line
        }
        char open = 0;
        for (size_t i = 0; i < line.size(); ++i) {
            const char c = line[i];
            if (open != 0) {
                if (open == '|' && c == '\\') {
                    ++i;  // escaped character in a string template
                } else if (c == open) {
                    if (open != '|' && i + 1 < line.size() && line[i + 1] == open) {
                        ++i;  // doubled quote inside the literal
                    } else {
                        open = 0;
                    }
                }
            } else if (c == '"') {
                break;  // comment to the end of the line
            } else if (c == '\'' || c == '`' || c == '|') {
                open = c;
                ++count;
            }
        }
    }
    return count;
}

size_t EngineOpLiterals(const EngineOp& op) {
    return CountAbapLiterals(RenderOp(1, op));
}

std::string BuildEngineSource(const std::string& class_name, const std::vector<EngineOp>& ops,
                              const std::string& batch_id, const EngineRunLink& link) {
    std::ostringstream body;
    if (!batch_id.empty()) {
        body << "out->write( '@BATCH " << batch_id << "' ).\n    ";
    }
    for (const auto& owner : link.failed_owners) {
        body << "INSERT " << AbapStringLiteral(owner) << " INTO TABLE failed.\n    ";
    }
    for (size_t i = 0; i < ops.size(); ++i) {
        body << RenderOp(i + 1, ops[i]);
    }
    if (link.commit) {
        // The next part runs in another request: its writes must be durable.
        body << "COMMIT WORK AND WAIT.\n    ";
    }

    std::string source = EngineTemplate();
    ReplaceAll(source, kTemplateClass, ToLower(class_name));
    ReplaceAll(source, kOpsMarker, body.str());
    return source;
}

std::vector<std::string> ParseFailedOwners(const std::string& output) {
    std::vector<std::string> owners;
    std::istringstream stream(output);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.rfind(kFailedPrefix, 0) == 0 && line.size() > std::string(kFailedPrefix).size()) {
            owners.push_back(line.substr(std::string(kFailedPrefix).size()));
        }
    }
    return owners;
}

Result<std::vector<EngineOpResult>, Error> ParseEngineOutput(const std::string& output,
                                                             size_t op_count,
                                                             const std::string& batch_id) {
    std::vector<EngineOpResult> results(op_count);
    bool finished = false;
    bool this_batch = batch_id.empty();

    std::istringstream stream(output);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line == "@END") {
            finished = true;
            continue;
        }
        if (line.rfind(kFailedPrefix, 0) == 0) {
            continue;  // run state, read by ParseFailedOwners
        }
        if (line.rfind("@BATCH ", 0) == 0) {
            this_batch = line.substr(7) == batch_id;
            continue;
        }
        if (line.size() < 2 || line[0] != '@') {
            continue;  // console noise
        }
        auto words = SplitWords(line.substr(1), 2);
        if (words.size() < 3) {
            continue;
        }
        const auto& kind = words[1];
        const auto& rest = words[2];
        if (kind == "EXC") {
            return Result<std::vector<EngineOpResult>, Error>::Err(EngineError(
                "The SAP helper class raised an exception: " + rest, output));
        }
        size_t index = 0;
        try {
            index = static_cast<size_t>(std::stoul(words[0]));
        } catch (...) {
            continue;
        }
        if (index == 0 || index > op_count) {
            continue;
        }
        auto& r = results[index - 1];
        if (kind == "RC") {
            try {
                r.rc = std::stoi(rest);
            } catch (...) {
                r.rc = 99;
            }
        } else if (kind == "EXISTS") {
            if (rest == "0" || rest == "1") {
                r.exists = rest == "1";  // anything else is no evidence (#133)
            }
        } else if (kind == "META") {
            auto meta = SplitWords(rest, 2);
            r.changed_by = meta[0];
            r.changed_on = meta.size() > 1 ? meta[1] : "";
            r.changed_at = meta.size() > 2 ? meta[2] : "";
        } else if (kind == "DATA") {
            auto data = SplitWords(rest, 1);
            r.data[data[0]] += data.size() > 1 ? data[1] : "";
        } else if (kind == "MSG") {
            auto msg = SplitWords(rest, 3);
            EngineMessage m;
            m.type = msg[0];
            m.id = msg.size() > 1 ? msg[1] : "";
            m.number = msg.size() > 2 ? msg[2] : "";
            m.text = msg.size() > 3 ? msg[3] : "";
            r.messages.push_back(std::move(m));
        } else if (kind == "ERR") {
            r.errors.push_back(rest);
        } else {
            r.values[kind].push_back(rest);
        }
    }

    if (finished && !this_batch) {
        return Result<std::vector<EngineOpResult>, Error>::Err(EngineError(
            "SAP ran an earlier version of the helper class, not the one just activated. Its "
            "output is not a result of this run; what that version did may have been done again.",
            output));
    }
    if (!finished) {
        return Result<std::vector<EngineOpResult>, Error>::Err(EngineError(
            "The SAP helper class did not finish (no @END marker) — it was probably "
            "cancelled by a short dump or timeout. Check ST22 for a dump.",
            output));
    }
    for (size_t i = 0; i < op_count; ++i) {
        if (results[i].rc < 0) {
            return Result<std::vector<EngineOpResult>, Error>::Err(EngineError(
                "The SAP helper class reported no result for operation " +
                    std::to_string(i + 1),
                output));
        }
        for (auto& [tag, b64] : results[i].data) {
            b64 = DecodeBase64(b64);
        }
    }
    return Result<std::vector<EngineOpResult>, Error>::Ok(std::move(results));
}

std::string SummarizeFailure(const EngineOpResult& result) {
    std::string text;
    for (const auto& m : result.messages) {
        if (!text.empty()) {
            text += "; ";
        }
        text += m.text.empty() ? (m.id + "/" + m.number) : m.text;
    }
    for (const auto& e : result.errors) {
        if (!text.empty()) {
            text += "; ";
        }
        text += e;
    }
    if (text.empty()) {
        text = "SAP function module failed with return code " + std::to_string(result.rc);
    }
    return text;
}

std::string EncodeBase64(const std::string& bytes) {
    static constexpr char kAlphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(((bytes.size() + 2) / 3) * 4);
    size_t i = 0;
    for (; i + 2 < bytes.size(); i += 3) {
        const auto b0 = static_cast<unsigned char>(bytes[i]);
        const auto b1 = static_cast<unsigned char>(bytes[i + 1]);
        const auto b2 = static_cast<unsigned char>(bytes[i + 2]);
        out += kAlphabet[b0 >> 2];
        out += kAlphabet[((b0 & 0x03) << 4) | (b1 >> 4)];
        out += kAlphabet[((b1 & 0x0F) << 2) | (b2 >> 6)];
        out += kAlphabet[b2 & 0x3F];
    }
    if (i < bytes.size()) {
        const auto b0 = static_cast<unsigned char>(bytes[i]);
        out += kAlphabet[b0 >> 2];
        if (i + 1 < bytes.size()) {
            const auto b1 = static_cast<unsigned char>(bytes[i + 1]);
            out += kAlphabet[((b0 & 0x03) << 4) | (b1 >> 4)];
            out += kAlphabet[(b1 & 0x0F) << 2];
        } else {
            out += kAlphabet[(b0 & 0x03) << 4];
            out += '=';
        }
        out += '=';
    }
    return out;
}

std::string DecodeBase64(const std::string& text) {
    std::array<int, 256> table{};
    table.fill(-1);
    const std::string alphabet =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    for (size_t i = 0; i < alphabet.size(); ++i) {
        table[static_cast<unsigned char>(alphabet[i])] = static_cast<int>(i);
    }
    std::string out;
    int value = 0;
    int bits = -8;
    for (char c : text) {
        const int d = table[static_cast<unsigned char>(c)];
        if (d < 0) {
            continue;  // padding, whitespace
        }
        value = (value << 6) | d;
        bits += 6;
        if (bits >= 0) {
            out += static_cast<char>((value >> bits) & 0xFF);
            bits -= 8;
        }
    }
    return out;
}

}  // namespace erpl_adt
