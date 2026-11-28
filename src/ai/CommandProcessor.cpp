#include "ai/CommandProcessor.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>

std::vector<Reply> CommandProcessor::process(const std::string& text) {
    const auto start = std::chrono::steady_clock::now();
    return run(model_.interpret(text), start);
}

std::vector<Reply> CommandProcessor::run(const std::vector<Intent>& intents,
                                         std::chrono::steady_clock::time_point start) {
    std::vector<Reply> replies;
    for (const Intent& intent : intents) {
        const CommandResult result = registry_.dispatch(context_, intent);
        const std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - start;
        replies.push_back({intent.name, intent.clause, result.ok, result.message, elapsed.count()});
    }
    return replies;
}

namespace {

std::string cell(const std::string& value) {
    std::string out = "\"";
    for (char c : value) {
        if (c == '"') out += '"';
        out += c;
    }
    return out + "\"";
}

}  // namespace

void appendLog(const std::string& path, const std::string& transcript, const std::vector<Reply>& replies) {
    const std::filesystem::path file(path);
    std::filesystem::create_directories(file.parent_path());
    const bool isNew = !std::filesystem::exists(file);
    std::ofstream out(file, std::ios::app);
    if (isNew) out << "transcript,intent,parameters,ok,response,ms\n";
    for (const auto& r : replies)
        out << cell(transcript) << ',' << r.intent << ',' << cell(r.clause) << ',' << r.ok << ',' << cell(r.message)
            << ',' << r.milliseconds << '\n';
    if (!out) throw std::runtime_error("No se pudo escribir " + path);
}
