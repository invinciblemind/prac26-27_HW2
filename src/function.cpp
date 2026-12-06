#include "function.hpp"

#include <memory>
#include <utility>

namespace {

template <typename Operation, typename Derivative>
TFunction MakeBinaryFunction(const TFunction& left, const TFunction& right,
                             const char* symbol, Operation operation,
                             Derivative derivative) {
    // Both callables share the same immutable copies of the operands.
    const auto left_copy = std::make_shared<const TFunction>(left);
    const auto right_copy = std::make_shared<const TFunction>(right);
    return TFunction(
        [left_copy, right_copy, operation](double x) {
            return operation((*left_copy)(x), (*right_copy)(x));
        },
        [left_copy, right_copy, derivative](double x) {
            return derivative(*left_copy, *right_copy, x);
        },
        "(" + left.ToString() + ") " + symbol + " (" + right.ToString() + ")");
}

}  // namespace

TFunction::TFunction(Evaluator value, Evaluator derivative, std::string representation)
    : value_(std::move(value)),
      derivative_(std::move(derivative)),
      representation_(std::move(representation)) {
}

double TFunction::operator()(double x) const {
    return value_(x);
}

double TFunction::GetDeriv(double x) const {
    return derivative_(x);
}

std::string TFunction::ToString() const {
    return representation_;
}

TFunction operator+(const TFunction& left, const TFunction& right) {
    return MakeBinaryFunction(
        left, right, "+", std::plus<double>{},
        [](const TFunction& f, const TFunction& g, double x) {
            return f.GetDeriv(x) + g.GetDeriv(x);
        });
}

TFunction operator-(const TFunction& left, const TFunction& right) {
    return MakeBinaryFunction(
        left, right, "-", std::minus<double>{},
        [](const TFunction& f, const TFunction& g, double x) {
            return f.GetDeriv(x) - g.GetDeriv(x);
        });
}

TFunction operator*(const TFunction& left, const TFunction& right) {
    return MakeBinaryFunction(
        left, right, "*", std::multiplies<double>{},
        [](const TFunction& f, const TFunction& g, double x) {
            return f.GetDeriv(x) * g(x) + f(x) * g.GetDeriv(x);
        });
}

TFunction operator/(const TFunction& left, const TFunction& right) {
    return MakeBinaryFunction(
        left, right, "/", std::divides<double>{},
        [](const TFunction& f, const TFunction& g, double x) {
            const double denominator = g(x);
            return (f.GetDeriv(x) * denominator - f(x) * g.GetDeriv(x)) /
                   (denominator * denominator);
        });
}
