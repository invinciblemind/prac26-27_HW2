#include "root.hpp"

#include <cmath>
#include <stdexcept>

double FindRoot(const TFunction& f, double x0, std::size_t iterations, double step) {
    if (!std::isfinite(x0)) {
        throw std::logic_error("Initial point must be finite");
    }
    if (!std::isfinite(step) || step <= 0.0) {
        throw std::logic_error("Gradient descent step must be positive and finite");
    }

    double x = x0;
    for (std::size_t i = 0; i < iterations; ++i) {
        x -= step * f(x) * f.GetDeriv(x);
    }
    return x;
}
