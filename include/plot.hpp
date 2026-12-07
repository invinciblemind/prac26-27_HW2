#pragma once

#include "function.hpp"

#include <cstddef>
#include <string>

struct PlotOptions {
    int width = 800;
    int height = 600;
    double threshold = 1e6;
};

// Sample N points including a and b. Invalid samples split the plotted curve.
// Throws logic_error for invalid parameters and runtime_error for write failures.
void PlotSvg(const TFunction& f, double a, double b, std::size_t N,
             const std::string& path, const PlotOptions& options = {});
