#include "Expression.h"

#include <ostream>

namespace falx::ast {

std::ostream& operator<<(std::ostream& os, const Expression& expression) {
    expression.print(os);
    return os;
}

} // namespace falx::ast
