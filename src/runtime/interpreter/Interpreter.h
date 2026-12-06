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

class Interpreter {
public:
    static constexpr int kMaxRecursionDepth = 500;

    explicit Interpreter(std::filesystem::path projectDirectory = std::filesystem::current_path());
    ~Interpreter();
    Interpreter(const Interpreter&) = delete;
    Interpreter& operator=(const Interpreter&) = delete;

    void interpret(const std::vector<std::shared_ptr<ast::Statement>>& program, const std::optional<std::filesystem::path>& file = std::nullopt);

    void execute(const std::vector<std::shared_ptr<ast::Statement>>& program, const EnvPtr& environment, const EnvPtr& exports = nullptr);

    [[nodiscard]] const EnvPtr& globals() const {
        return m_globals;
    }
    [[nodiscard]] ModuleLoader& moduleLoader() {
        return *m_moduleLoader;
    }

    [[nodiscard]] const std::optional<std::filesystem::path>& currentFile() const {
        return m_currentFile;
    }
    void setCurrentFile(std::optional<std::filesystem::path> file) {
        m_currentFile = std::move(file);
    }

    [[nodiscard]] std::ostream& out() const { return *m_out; }
    [[nodiscard]] std::istream& in() const { return *m_in; }
    void setOutput(std::ostream& stream) { m_out = &stream; }
    void setInput(std::istream& stream) { m_in = &stream; }


    class CallFrame {
    public:
        explicit CallFrame(Interpreter& interpreter);
        ~CallFrame();
        CallFrame(const CallFrame&) = delete;
        CallFrame& operator=(const CallFrame&) = delete;
    private:
        Interpreter& m_interpreter;
    };


    void setCancellationFlag(const std::atomic<bool>* flag) {
        m_cancel = flag;
    }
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


class ExecutionCancelled final : public std::exception {
public:
    [[nodiscard]] const char* what() const noexcept override {
        return "execution cancelled";
    }
};

} // namespace falx::runtime
