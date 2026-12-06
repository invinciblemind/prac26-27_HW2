#pragma once

#include <functional>
#include <string>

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
