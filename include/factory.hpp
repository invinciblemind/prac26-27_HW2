#pragma once

#include "function.hpp"

#include <functional>
#include <initializer_list>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

class TFunctionFactory {
public:
    using Parameters = std::variant<std::monostate, double, std::vector<double>>;
    using Creator = std::function<TFunction(const Parameters&)>;

    TFunctionFactory();

    TFunction Create(const std::string& type, const Parameters& params = {}) const;
    TFunction Create(const std::string& type, double parameter) const;
    TFunction Create(const std::string& type,
                     std::initializer_list<double> coefficients) const;

private:
    std::unordered_map<std::string, Creator> creators_;
};
