#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace falx::runtime {

class FalxValue;
class Environment;
class Interpreter;
class Callable;

using ValuePtr = std::shared_ptr<FalxValue>;
using ValueList = std::vector<ValuePtr>;
using EnvPtr = std::shared_ptr<Environment>;

} // namespace falx::runtime
