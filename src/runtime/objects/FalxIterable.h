#pragma once

#include "../RuntimeFwd.h"

namespace falx::runtime {

/// Mixin for values that `foreach` can loop over.
class FalxIterable {
public:
    virtual ~FalxIterable() = default;

    /// A snapshot of the elements, so the loop body may mutate the container safely.
    [[nodiscard]] virtual ValueList iterate() const = 0;
};

} // namespace falx::runtime
