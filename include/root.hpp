#pragma once

#include "function.hpp"

#include <cstddef>

// Minimize f(x)^2 / 2 for exactly iterations steps; return the last approximation.
// x0 must be finite, and step must be positive and finite.
double FindRoot(const TFunction& f, double x0, std::size_t iterations,
                double step = 0.01);
