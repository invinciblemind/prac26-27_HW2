#include "plot.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <locale>
#include <stdexcept>
#include <vector>

namespace {

constexpr double kMargin = 20.0;

struct Sample {
    double y;
    bool valid;
};

std::vector<Sample> SampleFunction(const TFunction& f, double a, double b,
                                 std::size_t count, double threshold) {
    std::vector<Sample> samples;
    samples.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(count - 1);
        // Avoid overflow in b-a when the interval spans very large opposite signs.
        double x = a < 0.0 && b > 0.0 ? (1.0 - t) * a + t * b : a + t * (b - a);
        if (i == 0) {
            x = a;
        } else if (i == count - 1) {
            x = b;
        }
        const double y = f(x);
        samples.push_back({y, std::isfinite(y) && std::abs(y) <= threshold});
    }
    return samples;
}

void WriteSvg(std::ostream& out, const std::vector<Sample>& samples,
              const PlotOptions& options) {
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(6);
    const double plot_width = options.width - 2.0 * kMargin;
    const double plot_height = options.height - 2.0 * kMargin;

    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << options.width
        << "\" height=\"" << options.height << "\" viewBox=\"0 0 " << options.width
        << ' ' << options.height << "\">\n";
    out << "  <rect x=\"" << kMargin << "\" y=\"" << kMargin << "\" width=\""
        << plot_width << "\" height=\"" << plot_height
        << "\" fill=\"white\" stroke=\"black\"/>\n";

    const auto first = std::find_if(samples.begin(), samples.end(),
                                    [](const Sample& sample) { return sample.valid; });
    if (first == samples.end()) {
        out << "  <text x=\"" << options.width / 2.0 << "\" y=\""
            << options.height / 2.0
            << "\" text-anchor=\"middle\" font-family=\"sans-serif\" font-size=\"16\">"
               "No valid samples</text>\n</svg>\n";
        return;
    }

    double y_min = first->y;
    double y_max = first->y;
    for (const auto& sample : samples) {
        if (sample.valid) {
            y_min = std::min(y_min, sample.y);
            y_max = std::max(y_max, sample.y);
        }
    }

    const auto screen_x = [&](std::size_t i) {
        return kMargin + plot_width *
            (static_cast<double>(i) / static_cast<double>(samples.size() - 1));
    };
    const auto screen_y = [&](double y) {
        double normalized;
        if (y_min == y_max) {
            // Symmetric range y +/- max(1, |y|*0.05), evaluated relative to its
            // center to avoid overflow in the expanded bounds for large constants.
            const double padding = std::max(1.0, std::abs(y_min) * 0.05);
            normalized = 0.5 + (y - y_min) / (2.0 * padding);
        } else {
            // Scale before subtracting so y_max-y_min cannot overflow.
            const double scale = std::max(std::abs(y_min), std::abs(y_max));
            normalized = (y / scale - y_min / scale) /
                         (y_max / scale - y_min / scale);
        }
        return kMargin + plot_height * (1.0 - std::clamp(normalized, 0.0, 1.0));
    };

    std::size_t begin = 0;
    while (begin < samples.size()) {
        if (!samples[begin].valid) {
            ++begin;
            continue;
        }
        std::size_t end = begin + 1;
        while (end < samples.size() && samples[end].valid) {
            ++end;
        }
        if (end - begin == 1) {
            out << "  <circle cx=\"" << screen_x(begin) << "\" cy=\""
                << screen_y(samples[begin].y)
                << "\" r=\"2.500000\" fill=\"#2563eb\"/>\n";
        } else {
            out << "  <polyline fill=\"none\" stroke=\"#2563eb\" "
                   "stroke-width=\"2\" points=\"";
            for (std::size_t i = begin; i < end; ++i) {
                if (i > begin) {
                    out << ' ';
                }
                out << screen_x(i) << ',' << screen_y(samples[i].y);
            }
            out << "\"/>\n";
        }
        begin = end;
    }
    out << "</svg>\n";
}

}  // namespace

void PlotSvg(const TFunction& f, double a, double b, std::size_t N,
             const std::string& path, const PlotOptions& options) {
    if (!std::isfinite(a) || !std::isfinite(b) || a >= b) {
        throw std::logic_error("Plot interval must have finite bounds with a < b");
    }
    if (N < 2) {
        throw std::logic_error("Plot requires at least two samples");
    }
    if (options.width <= 40 || options.height <= 40) {
        throw std::logic_error("Plot dimensions must be greater than 40");
    }
    if (!std::isfinite(options.threshold) || options.threshold <= 0.0) {
        throw std::logic_error("Plot threshold must be positive and finite");
    }

    const auto samples = SampleFunction(f, a, b, N, options.threshold);
    try {
        std::ofstream out;
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out.open(path, std::ios::out | std::ios::binary | std::ios::trunc);
        WriteSvg(out, samples, options);
        out.close();
    } catch (const std::ios_base::failure&) {
        throw std::runtime_error("Failed to write SVG file: " + path);
    }
}
