#include "basic_functions.hpp"

#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

void RequireNoParameters(const basic_functions::Parameters& params) {
    if (!std::holds_alternative<std::monostate>(params)) {
        throw std::logic_error("This function does not accept parameters");
    }
}

double RequireScalar(const basic_functions::Parameters& params) {
    const auto* value = std::get_if<double>(&params);
    if (value == nullptr || !std::isfinite(*value)) {
        throw std::logic_error("Expected a finite scalar parameter");
    }
    return *value;
}

std::string FormatNumber(double value) {
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream << std::setprecision(std::numeric_limits<double>::max_digits10) << value;
    return stream.str();
}

std::string FormatPolynomial(const std::vector<double>& coefficients) {
    std::string result;
    for (std::size_t i = 0; i < coefficients.size(); ++i) {
        const double coefficient = coefficients[i];
        if (coefficient == 0.0) {
            continue;
        }
        if (result.empty()) {
            if (coefficient < 0.0) {
                result += "-";
            }
        } else {
            result += coefficient < 0.0 ? " - " : " + ";
        }
        result += FormatNumber(std::abs(coefficient));
        if (i > 0) {
            result += "*x";
        }
        if (i > 1) {
            result += "^" + std::to_string(i);
        }
    }
    return result.empty() ? "0" : result;
}

}  // namespace

namespace basic_functions {

TFunction CreateIdentity(const Parameters& params) {
    RequireNoParameters(params);
    return TFunction([](double x) { return x; }, [](double) { return 1.0; }, "x");
}

TFunction CreateConstant(const Parameters& params) {
    const double value = RequireScalar(params);
    return TFunction([value](double) { return value; }, [](double) { return 0.0; },
                     FormatNumber(value));
}

TFunction CreatePower(const Parameters& params) {
    const double power = RequireScalar(params);
    return TFunction(
        [power](double x) { return std::pow(x, power); },
        [power](double x) {
            return power == 0.0 ? 0.0 : power * std::pow(x, power - 1.0);
        },
        "x^(" + FormatNumber(power) + ")");
}

TFunction CreateExponential(const Parameters& params) {
    RequireNoParameters(params);
    return TFunction([](double x) { return std::exp(x); },
                     [](double x) { return std::exp(x); }, "exp(x)");
}

TFunction CreatePolynomial(const Parameters& params) {
    const auto* coefficients = std::get_if<std::vector<double>>(&params);
    if (coefficients == nullptr || coefficients->empty()) {
        throw std::logic_error("Expected a non-empty vector of polynomial coefficients");
    }
    for (const double coefficient : *coefficients) {
        if (!std::isfinite(coefficient)) {
            throw std::logic_error("Polynomial coefficients must be finite");
        }
    }
    return TFunction(
        [coefficients = *coefficients](double x) {
            double result = coefficients.back();
            for (std::size_t i = coefficients.size() - 1; i > 0; --i) {
                result = result * x + coefficients[i - 1];
            }
            return result;
        },
        [coefficients = *coefficients](double x) {
            if (coefficients.size() == 1) {
                return 0.0;
            }
            const std::size_t degree = coefficients.size() - 1;
            double result = static_cast<double>(degree) * coefficients.back();
            for (std::size_t i = degree; i > 1; --i) {
                result = result * x + static_cast<double>(i - 1) * coefficients[i - 1];
            }
            return result;
        },
        FormatPolynomial(*coefficients));
}

}  // namespace basic_functions
