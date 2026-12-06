// `falx test`: runs every tests/**/*.flx in this process, each under a one second timeout.
//
//   tests/success, tests/programs   must run without error; stdout must equal the .out snapshot beside the file
//   tests/failure                   first line `// Expects: E####` names the diagnostic that must be raised,
//                                   optionally `// Expects-Location: line:col`

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <fstream>
#include <iostream>
#include <map>
#include <mutex>
#include <sstream>
#include <thread>

#include "../diagnostics/DiagnosticFactory.h"
#include "../diagnostics/DiagnosticRegistry.h"
#include "../diagnostics/exceptions/AllExceptions.h"
#include "../lexer/Lexer.h"
#include "../parser/Parser.h"
#include "../runtime/interpreter/Interpreter.h"
#include "../types/TypeChecker.h"
#include "Runner.h"

namespace falx::cli {

namespace fs = std::filesystem;

namespace {

constexpr auto kTimeout = std::chrono::seconds(1);

constexpr const char* RESET = "\x1b[0m";
constexpr const char* BOLD = "\x1b[1m";
constexpr const char* GREEN = "\x1b[32m";
constexpr const char* RED = "\x1b[31m";
constexpr const char* CYAN = "\x1b[36m";

struct TestResult {
    bool success{true};
    bool timedOut{false};
    std::string exceptionName;
    std::string message;
    std::optional<std::pair<int, int>> location;
    std::string output;
};

std::string readFile(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    std::ostringstream buffer;
    buffer << file.rdbuf();
    std::string text = buffer.str();
    // Like Python's read_text: files saved on Windows (CRLF) compare equal to LF output.
    std::string normalised;
    normalised.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r') {
            normalised.push_back('\n');
            if (i + 1 < text.size() && text[i + 1] == '\n') { ++i; }
        } else {
            normalised.push_back(text[i]);
        }
    }
    return normalised;
}

/// Cancels the running test after `kTimeout` unless it finishes first.
class Watchdog {
public:
    explicit Watchdog(std::atomic<bool>& flag) : m_thread([this, &flag] {
        std::unique_lock lock(m_mutex);
        if (!m_cv.wait_for(lock, kTimeout, [this] { return m_done; })) { flag = true; }
    }) {}

    ~Watchdog() {
        { const std::lock_guard lock(m_mutex); m_done = true; }
        m_cv.notify_all();
        m_thread.join();
    }

private:
    std::mutex m_mutex;
    std::condition_variable m_cv;
    bool m_done{false};
    std::thread m_thread;
};

TestResult executeTest(const fs::path& path) {
    TestResult result;
    std::ostringstream sink;
    std::istringstream emptyInput;
    std::atomic<bool> cancelled{false};

    try {
        const Watchdog watchdog(cancelled);

        const std::string source = readFile(path);
        const auto tokens = lexer::Lexer(source, path.filename().string()).lex();
        const auto statements = parser::Parser(tokens).parse();

        types::TypeChecker(path.parent_path(), fs::absolute(path)).check(statements);

        runtime::Interpreter interpreter(path.parent_path());
        interpreter.setOutput(sink);
        interpreter.setInput(emptyInput);
        interpreter.setCancellationFlag(&cancelled);
        interpreter.interpret(statements);
    } catch (const runtime::ExecutionCancelled&) {
        result.success = false;
        result.timedOut = true;
    } catch (const diagnostics::FalxException& e) {
        result.success = false;
        result.exceptionName = diagnostics::exceptionName(e);
        result.message = e.getMessage();
        if (e.getLocation()) { result.location = {e.getLocation()->getLine(), e.getLocation()->getColumn()}; }
    } catch (const std::exception& e) {
        result.success = false;
        result.exceptionName = "std::exception";
        result.message = e.what();
    }
    result.output = sink.str();
    return result;
}

std::optional<std::string> expectedCode(const std::string& source) {
    std::istringstream lines(source);
    std::string first;
    std::getline(lines, first);
    if (!first.empty() && first.back() == '\r') { first.pop_back(); }
    const std::string marker = "// Expects:";
    if (!first.starts_with(marker)) { return std::nullopt; }
    std::istringstream rest(first.substr(marker.size()));
    std::string code;
    rest >> code;
    return code;
}

std::optional<std::pair<int, int>> expectedLocation(const std::string& source) {
    std::istringstream lines(source);
    std::string line;
    const std::string marker = "// Expects-Location:";
    while (std::getline(lines, line)) {
        if (!line.starts_with(marker)) { continue; }
        const std::string text = line.substr(marker.size());
        const auto colon = text.find(':');
        if (colon == std::string::npos) { return std::nullopt; }
        try { return std::make_pair(std::stoi(text.substr(0, colon)), std::stoi(text.substr(colon + 1))); }
        catch (const std::exception&) { return std::nullopt; }
    }
    return std::nullopt;
}

/// Like the Python implementation, a code maps to the *last* registered exception that uses it.
std::map<std::string, std::string> codeToExceptionName() {
    std::map<std::string, std::string> names;
    for (const auto* definition : diagnostics::DiagnosticRegistry::allDefinitions()) {
        names[std::string(diagnostics::toString(definition->code))] = definition->name;
    }
    return names;
}

std::optional<fs::path> findTestDirectory(const std::optional<fs::path>& requested) {
    if (requested) { return fs::is_directory(*requested) ? requested : std::nullopt; }
    std::vector<fs::path> candidates{fs::current_path() / "tests"};
#ifdef FALX_TESTS_DIR
    candidates.emplace_back(FALX_TESTS_DIR);
#endif
    for (const auto& candidate : candidates) {
        if (fs::is_directory(candidate / "success") || fs::is_directory(candidate / "failure")) { return candidate; }
    }
    return std::nullopt;
}

} // namespace

int runTests(const std::optional<fs::path>& requestedDirectory, const bool updateSnapshots, const std::optional<std::string>& filter) {
    const auto directory = findTestDirectory(requestedDirectory);
    if (!directory) {
        std::cerr << "falx: cannot find the tests directory (run from the project root or pass --dir <path>)\n";
        return 2;
    }

    std::vector<fs::path> files;
    for (const auto& entry : fs::recursive_directory_iterator(*directory)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".flx") { continue; }
        const fs::path relative = fs::relative(entry.path(), *directory);
        if (std::ranges::any_of(relative, [](const fs::path& part) { return part == "_fixtures"; })) { continue; }
        files.push_back(entry.path());
    }
    std::ranges::sort(files);

    if (filter) {
        std::string needle = *filter;
        std::ranges::transform(needle, needle.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        std::erase_if(files, [&](const fs::path& path) {
            std::string relative = fs::relative(path, *directory).generic_string();
            std::ranges::transform(relative, relative.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return relative.find(needle) == std::string::npos;
        });
    }

    const auto codes = codeToExceptionName();
    int passed = 0;
    int failed = 0;
    const auto suiteStart = std::chrono::steady_clock::now();

    for (const auto& path : files) {
        const fs::path relative = fs::relative(path, *directory);
        const std::string category = relative.begin()->string();

        bool expectSuccess = false;
        if (category == "success" || category == "programs") {
            expectSuccess = true;
        } else if (category != "failure") {
            std::cerr << "falx: unknown test category '" << category << "'\n";
            return 2;
        }

        const std::string source = readFile(path);
        const auto wantedCode = expectedCode(source);
        const auto wantedLocation = expectedLocation(source);

        const auto start = std::chrono::steady_clock::now();
        const TestResult result = executeTest(path);
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();

        const fs::path snapshot = fs::path(path).replace_extension(".out");
        std::optional<std::string> expectedOutput;
        if (fs::exists(snapshot)) { expectedOutput = readFile(snapshot); }

        if (updateSnapshots && expectSuccess && result.success) {
            std::ofstream(snapshot, std::ios::binary) << result.output;
            expectedOutput = result.output;
        }

        const bool outputMatches = expectedOutput && *expectedOutput == result.output;
        const std::string wantedName = wantedCode && codes.contains(*wantedCode) ? codes.at(*wantedCode) : std::string{};
        const bool locationMatches = !wantedLocation || (result.location && *result.location == *wantedLocation);

        bool ok = false;
        if (!result.timedOut) {
            ok = expectSuccess ? (result.success && outputMatches)
                               : (!result.success && result.exceptionName == wantedName && locationMatches);
        }

        std::string label = relative.generic_string();
        if (label.size() < 45) { label.append(45 - label.size(), '-'); }

        if (ok) {
            ++passed;
            std::cout << GREEN << "[PASS]" << RESET << ' ' << label << ' ' << CYAN << '(' << elapsed << " ms)" << RESET << '\n';
            continue;
        }

        ++failed;
        std::cout << RED << "[FAIL]" << RESET << ' ' << label << ' ' << CYAN << '(' << elapsed << " ms)" << RESET << '\n';
        if (result.timedOut) {
            std::cout << "       Test exceeded 1 second timeout\n";
        } else if (expectSuccess) {
            if (!expectedOutput) { std::cout << "       Missing snapshot \n"; }
            else if (result.success) { std::cout << "       Output mismatch\n"; }
            else { std::cout << "       " << result.message << '\n'; }
        } else if (result.success) {
            std::cout << "       Expected an exception but none was thrown\n";
        } else if (result.exceptionName != wantedName) {
            std::cout << "       Expected exception: " << wantedName << "\n       Actual exception:    " << result.exceptionName << '\n';
        } else if (!locationMatches) {
            std::cout << "       Expected location: (" << wantedLocation->first << ", " << wantedLocation->second << ")\n";
            std::cout << "       Actual location:   ";
            if (result.location) { std::cout << '(' << result.location->first << ", " << result.location->second << ")\n"; }
            else { std::cout << "None\n"; }
        } else {
            std::cout << "       Unexpected exception: " << result.exceptionName << '\n';
        }
    }

    const auto suiteTime = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - suiteStart).count();
    std::cout << '\n' << BOLD << std::string(40, '=') << RESET << '\n'
              << "Tests      : " << files.size() << '\n'
              << "Passed     : " << GREEN << passed << RESET << '\n'
              << "Failed     : " << (failed == 0 ? GREEN : RED) << failed << RESET << '\n'
              << "Total Time : " << suiteTime << " ms\n"
              << BOLD << std::string(40, '=') << RESET << "\n\n";

    if (failed == 0) {
        std::cout << GREEN << BOLD << "ALL TESTS PASSED" << RESET << '\n';
        return 0;
    }
    std::cout << RED << BOLD << ' ' << failed << " TEST" << (failed == 1 ? "" : "S") << " FAILED" << RESET << '\n';
    return 1;
}

} // namespace falx::cli
