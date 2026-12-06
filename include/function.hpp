#pragma once

#include <functional>
#include <stdexcept>
#include <string>
#include <type_traits>

class TFunction {
public:
    using Evaluator = std::function<double(double)>;

    TFunction(Evaluator value, Evaluator derivative, std::string representation);

    double operator()(double x) const;
    double GetDeriv(double x) const;
    std::string ToString() const;

private:
    Evaluator value_;
    Evaluator derivative_;
    std::string representation_;
};

TFunction operator+(const TFunction& left, const TFunction& right);
TFunction operator-(const TFunction& left, const TFunction& right);
TFunction operator*(const TFunction& left, const TFunction& right);
TFunction operator/(const TFunction& left, const TFunction& right);

namespace function_detail {

// Enable the fallback only when exactly one operand is a TFunction.
template <typename Left, typename Right>
using EnableUnsupportedOperands = std::enable_if_t<
    std::is_same_v<std::decay_t<Left>, TFunction> !=
        std::is_same_v<std::decay_t<Right>, TFunction>,
    int>;

}  // namespace function_detail

template <typename Left, typename Right,
          function_detail::EnableUnsupportedOperands<Left, Right> = 0>
TFunction operator+(const Left&, const Right&) {
    throw std::logic_error("Operator + requires two TFunction operands");
}

template <typename Left, typename Right,
          function_detail::EnableUnsupportedOperands<Left, Right> = 0>
TFunction operator-(const Left&, const Right&) {
    throw std::logic_error("Operator - requires two TFunction operands");
}

template <typename Left, typename Right,
          function_detail::EnableUnsupportedOperands<Left, Right> = 0>
TFunction operator*(const Left&, const Right&) {
    throw std::logic_error("Operator * requires two TFunction operands");
}

template <typename Left, typename Right,
          function_detail::EnableUnsupportedOperands<Left, Right> = 0>
TFunction operator/(const Left&, const Right&) {
    throw std::logic_error("Operator / requires two TFunction operands");
}
