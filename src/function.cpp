#include "function.hpp"

#include <utility>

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
