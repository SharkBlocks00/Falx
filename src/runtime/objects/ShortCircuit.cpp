#include "ShortCircuit.h"

#include "FalxNull.h"

namespace falx::runtime {

ValuePtr nullShortCircuit() {
    static const ValuePtr marker = std::make_shared<FalxNull>();
    return marker;
}

bool isNullShortCircuit(const ValuePtr& value) {
    return value == nullShortCircuit();
}

} // namespace falx::runtime
