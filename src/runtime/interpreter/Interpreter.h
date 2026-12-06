#pragma once

#include <atomic>
#include <filesystem>
#include <iosfwd>
#include <memory>
#include <optional>
#include <vector>

#include "../RuntimeFwd.h"

namespace falx::ast {
class Statement;
}

namespace falx::runtime {

class ModuleLoader;

/// Runs a parsed program. Evaluation itself lives on the AST nodes; the
/// interpreter owns the state they share: globals, module loader, I/O
/// streams, recursion depth and the file currently being executed.
class Interpreter {
public:
    static constexpr int kMaxRecursionDepth = 500;

    explicit Interpreter(std::filesystem::path projectDirectory = std::filesystem::current_path());
    ~Interpreter();
    Interpreter(const Interpreter&) = delete;
    Interpreter& operator=(const Interpreter&) = delete;

    /// Executes `program` in the global scope. `file` is the script's path (used to resolve relative paths).
    void interpret(const std::vector<std::shared_ptr<ast::Statement>>& program, const std::optional<std::filesystem::path>& file = std::nullopt);

    /// Executes `program` in `environment`. When `exports` is given, `export`ed declarations are also defined there.
    void execute(const std::vector<std::shared_ptr<ast::Statement>>& program, const EnvPtr& environment, const EnvPtr& exports = nullptr);

    [[nodiscard]] const EnvPtr& globals() const { return m_globals; }
    [[nodiscard]] ModuleLoader& moduleLoader() { return *m_moduleLoader; }

    [[nodiscard]] const std::optional<std::filesystem::path>& currentFile() const { return m_currentFile; }
    void setCurrentFile(std::optional<std::filesystem::path> file) { m_currentFile = std::move(file); }

    // --- I/O (redirectable so tests and embedders can capture output) ---
    [[nodiscard]] std::ostream& out() const { return *m_out; }
    [[nodiscard]] std::istream& in() const { return *m_in; }
    void setOutput(std::ostream& stream) { m_out = &stream; }
    void setInput(std::istream& stream) { m_in = &stream; }

    // --- call depth ---
    /// RAII guard for one Falx call frame; throws RecursionDepthExceededException past the limit.
    class CallFrame {
    public:
        explicit CallFrame(Interpreter& interpreter);
        ~CallFrame();
        CallFrame(const CallFrame&) = delete;
        CallFrame& operator=(const CallFrame&) = delete;
    private:
        Interpreter& m_interpreter;
    };

    // --- cooperative cancellation (used by the test runner's timeout) ---
    void setCancellationFlag(const std::atomic<bool>* flag) { m_cancel = flag; }
    /// Throws ExecutionCancelled if cancellation was requested.
    void checkCancelled() const;

private:

    EnvPtr m_globals;
    std::unique_ptr<ModuleLoader> m_moduleLoader;
    std::optional<std::filesystem::path> m_currentFile;
    std::ostream* m_out;
    std::istream* m_in;
    int m_depth{0};
    const std::atomic<bool>* m_cancel{nullptr};
};

/// Thrown (not a FalxException) when a run is cancelled from outside, e.g. a test timeout.
class ExecutionCancelled final : public std::exception {
public:
    [[nodiscard]] const char* what() const noexcept override { return "execution cancelled"; }
};

} // namespace falx::runtime
