#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "../FalxException.h"


namespace falx::diagnostics {

class IOErrorException : public FalxException {
public:
    using FalxException::FalxException;
};

} // namespace falx::diagnostics
