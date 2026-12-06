#pragma once

#include <fstream>
#include <string>

#include "FalxValue.h"

namespace falx::runtime {

/// An open file handle made by `fio.open`. Text only; reads and writes UTF-8 bytes as they are.
class FalxFile final : public FalxValue {
public:
    FalxFile(std::string path, std::fstream stream, const bool readable, const bool writable)
        : m_path(std::move(path)), m_stream(std::move(stream)), m_readable(readable), m_writable(writable) {}

    [[nodiscard]] const std::string& path() const { return m_path; }
    [[nodiscard]] std::fstream& stream() { return m_stream; }
    [[nodiscard]] bool readable() const { return m_readable; }
    [[nodiscard]] bool writable() const { return m_writable; }
    [[nodiscard]] bool isOpen() const { return m_stream.is_open(); }
    void close() { m_stream.close(); }

    [[nodiscard]] std::string getTypeName() const override { return "file"; }
    [[nodiscard]] std::string asString() const override { return "<file>"; }
    [[nodiscard]] bool equalsValue(const ValuePtr& other) const override { return other.get() == this; }

private:
    std::string m_path;
    std::fstream m_stream;
    bool m_readable;
    bool m_writable;
};

} // namespace falx::runtime
