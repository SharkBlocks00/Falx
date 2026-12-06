#pragma once

#include "../RuntimeFwd.h"

namespace falx::runtime {

/// Marker returned by a `?.` / `?[` link whose receiver was null. Chain links pass it along
/// unchanged and the enclosing OptionalChainExpression turns it into `null`.
/// It never escapes into user code.
[[nodiscard]] ValuePtr nullShortCircuit();
[[nodiscard]] bool isNullShortCircuit(const ValuePtr& value);

} // namespace falx::runtime
