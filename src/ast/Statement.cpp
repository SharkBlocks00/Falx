#include "Statement.h"

#include <ostream>

namespace falx::ast {

std::ostream& operator<<(std::ostream& os, const Statement& statement) {
    statement.print(os);
    return os;
}

} // namespace falx::ast
