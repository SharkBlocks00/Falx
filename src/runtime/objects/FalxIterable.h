#pragma once

#include "../RuntimeFwd.h"

namespace falx::runtime {

class FalxIterable {
public:
    virtual ~FalxIterable() = default;

    [[nodiscard]] virtual ValueList iterate() const = 0;
};

} // namespace falx::runtime
