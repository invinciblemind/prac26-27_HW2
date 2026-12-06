#include "factory.hpp"

#include "basic_functions.hpp"

#include <stdexcept>

TFunctionFactory::TFunctionFactory()
    : creators_{
          {"ident", basic_functions::CreateIdentity},
          {"const", basic_functions::CreateConstant},
          {"power", basic_functions::CreatePower},
          {"exp", basic_functions::CreateExponential},
          {"polynomial", basic_functions::CreatePolynomial},
      } {
}

TFunction TFunctionFactory::Create(const std::string& type,
                                  const Parameters& params) const {
    const auto creator = creators_.find(type);
    if (creator == creators_.end()) {
        throw std::logic_error("Unknown function type: " + type);
    }
    return creator->second(params);
}

TFunction TFunctionFactory::Create(const std::string& type, double parameter) const {
    return Create(type, Parameters{parameter});
}

TFunction TFunctionFactory::Create(
    const std::string& type, std::initializer_list<double> coefficients) const {
    return Create(type, Parameters{std::vector<double>(coefficients)});
}
