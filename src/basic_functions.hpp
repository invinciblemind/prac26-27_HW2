#pragma once

#include "function.hpp"

#include <variant>
#include <vector>

namespace basic_functions {

using Parameters = std::variant<std::monostate, double, std::vector<double>>;

TFunction CreateIdentity(const Parameters& params);
TFunction CreateConstant(const Parameters& params);
TFunction CreatePower(const Parameters& params);
TFunction CreateExponential(const Parameters& params);
TFunction CreatePolynomial(const Parameters& params);

}  // namespace basic_functions
