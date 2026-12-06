#pragma once

#include "FalxValue.h"

namespace falx::runtime {

class FalxNull final : public FalxValue {
public:
    [[nodiscard]] bool equalsValue(const ValuePtr& other) const override;
    [[nodiscard]] bool isHashable() const override {
        return true;
    }
    [[nodiscard]] std::size_t hash() const override {
        return 0x6e756c6cU;
    }
    [[nodiscard]] std::string getTypeName() const override {
        return "null";
    }
    [[nodiscard]] std::string asString() const override {
        return "null";
    }
};

[[nodiscard]] ValuePtr makeNull();

} // namespace falx::runtime
