#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <variant>

#include "../RuntimeFwd.h"

namespace falx::runtime {

/// Falx numbers are 64-bit integers until an operation needs a double.
using Number = std::variant<std::int64_t, double>;

/// Base class of every runtime value.
///
/// Values are handled through `ValuePtr` (shared ownership); the default
/// implementations of the operators throw the matching diagnostic so that
/// subclasses only override what they actually support.
class FalxValue : public std::enable_shared_from_this<FalxValue> {
public:
    FalxValue() = default;
    FalxValue(const FalxValue&) = delete;
    FalxValue& operator=(const FalxValue&) = delete;
    virtual ~FalxValue() = default;

    // --- member access ---
    /// Returns the property or method called `name`.
    [[nodiscard]] virtual ValuePtr get(const std::string& name);
    virtual void set(const std::string& name, const ValuePtr& value);
    [[nodiscard]] virtual ValuePtr index(const ValuePtr& index);
    virtual void indexAssign(const ValuePtr& key, const ValuePtr& value);

    // --- operators ---
    [[nodiscard]] virtual ValuePtr add(const ValuePtr& other);
    [[nodiscard]] virtual ValuePtr minus(const ValuePtr& other);
    [[nodiscard]] virtual ValuePtr multiply(const ValuePtr& other);
    [[nodiscard]] virtual ValuePtr divide(const ValuePtr& other);
    [[nodiscard]] virtual ValuePtr modulo(const ValuePtr& other);
    [[nodiscard]] virtual int compareTo(const ValuePtr& other);

    /// Value equality (`==` in Falx). The default is identity.
    [[nodiscard]] virtual bool equalsValue(const ValuePtr& other) const;

    // --- hashing (only hashable values may be map keys) ---
    [[nodiscard]] virtual bool isHashable() const { return false; }
    [[nodiscard]] virtual std::size_t hash() const;

    [[nodiscard]] virtual std::string getTypeName() const { return "object"; }

    // --- conversions ---
    /// The text `output()` and string concatenation use (Python's `str`).
    [[nodiscard]] virtual std::string asString() const;
    /// The text used when the value is shown inside a container (Python's `repr`).
    [[nodiscard]] virtual std::string repr() const { return asString(); }
    [[nodiscard]] virtual Number asNumber() const;
    [[nodiscard]] virtual std::int64_t asInt() const;
    [[nodiscard]] virtual double asDouble() const;
    [[nodiscard]] virtual bool asBool() const;
};

/// Equality functors so values can live in unordered containers.
struct ValueHash {
    std::size_t operator()(const ValuePtr& value) const { return value->hash(); }
};
struct ValueEqual {
    bool operator()(const ValuePtr& a, const ValuePtr& b) const { return a->equalsValue(b); }
};

} // namespace falx::runtime
