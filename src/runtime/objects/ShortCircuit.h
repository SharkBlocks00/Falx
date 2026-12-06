#pragma once

#include "../RuntimeFwd.h"

namespace falx::runtime {

[[nodiscard]] ValuePtr nullShortCircuit();
[[nodiscard]] bool isNullShortCircuit(const ValuePtr& value);

} // namespace falx::runtime
