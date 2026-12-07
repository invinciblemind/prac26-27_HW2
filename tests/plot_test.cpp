#include "plot.hpp"
#include "factory.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <locale>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

using Point = std::pair<double, double>;
using Polyline = std::vector<Point>;

std::vector<Polyline> ReadPolylines(const std::string& svg) {
    const std::regex pattern("<polyline[^>]* points=\"([^\"]*)\"");
    std::vector<Polyline> lines;
    for (auto it = std::sregex_iterator(svg.begin(), svg.end(), pattern);
         it != std::sregex_iterator(); ++it) {
        std::string coordinates = (*it)[1].str();
        std::replace(coordinates.begin(), coordinates.end(), ',', ' ');
        std::istringstream input(coordinates);
        input.imbue(std::locale::classic());
        Polyline points;
        double x, y;
        while (input >> x >> y) {
            points.emplace_back(x, y);
        }
        lines.push_back(points);
    }
    return lines;
}

std::size_t CountElements(const std::string& svg, const std::string& tag) {
    std::size_t count = 0;
    std::size_t position = 0;
    while ((position = svg.find("<" + tag + " ", position)) != std::string::npos) {
        ++count;
        ++position;
    }
    return count;
}

class Plot : public testing::Test {
protected:
    void SetUp() override {
        directory_ = std::filesystem::temp_directory_path() /
            ("functions-plot-test-" + std::to_string(
                std::chrono::steady_clock::now().time_since_epoch().count()));
        owns_directory_ = std::filesystem::create_directory(directory_);
        ASSERT_TRUE(owns_directory_);
    }

    void TearDown() override {
        if (owns_directory_) {
            std::error_code error;
            std::filesystem::remove_all(directory_, error);
        }
    }

    std::string Path(const std::string& name = "plot.svg") const {
        return (directory_ / name).string();
    }

    std::string Read(const std::string& name = "plot.svg") const {
        std::ifstream input(Path(name), std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(input),
                           std::istreambuf_iterator<char>());
    }

    TFunctionFactory factory_;
    std::filesystem::path directory_;
    bool owns_directory_ = false;
};

TEST_F(Plot, SamplesExactlyNUniformPointsIncludingBothEndpointsWithoutDerivative) {
    std::vector<double> arguments;
    const TFunction f(
        [&arguments](double x) {
            arguments.push_back(x);
            return x;
        },
        [](double) -> double { throw std::runtime_error("derivative must not be used"); },
        "x");

    PlotSvg(f, -1.0, 2.0, 7, Path());

    const std::vector<double> expected{-1.0, -0.5, 0.0, 0.5, 1.0, 1.5, 2.0};
    ASSERT_EQ(arguments.size(), expected.size());
    EXPECT_DOUBLE_EQ(arguments.front(), -1.0);
    EXPECT_DOUBLE_EQ(arguments.back(), 2.0);
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        EXPECT_NEAR(arguments[i], expected[i], 1e-14);
    }
    const auto lines = ReadPolylines(Read());
    ASSERT_EQ(lines.size(), 1u);
    EXPECT_EQ(lines.front().size(), 7u);
}

TEST_F(Plot, UsesDefaultDimensionsAndSupportsTwoEndpointSamples) {
    PlotSvg(factory_.Create("ident"), -1.0, 1.0, 2, Path());
    const auto svg = Read();
    EXPECT_NE(svg.find("width=\"800\" height=\"600\""), std::string::npos);
    const std::vector<Polyline> expected{{{20.0, 580.0}, {780.0, 20.0}}};
    EXPECT_EQ(ReadPolylines(svg), expected);
}

TEST_F(Plot, ScalesXAndSampledYRangeToImageWithMargins) {
    PlotSvg(factory_.Create("ident"), -2.0, 2.0, 5, Path(), {100, 100, 1e6});
    const std::vector<Polyline> expected{
        {{20, 80}, {35, 65}, {50, 50}, {65, 35}, {80, 20}}};
    EXPECT_EQ(ReadPolylines(Read()), expected);
}

TEST_F(Plot, CentersConstantFunctionsWithoutDividingByZero) {
    for (double value : {0.0, -0.5, 10000.0}) {
        SCOPED_TRACE(value);
        PlotSvg(factory_.Create("const", value), 0.0, 2.0, 3, Path(), {100, 100, 1e6});
        const std::vector<Polyline> expected{{{20, 50}, {50, 50}, {80, 50}}};
        EXPECT_EQ(ReadPolylines(Read()), expected);
    }
}

TEST_F(Plot, SplitsAtNaNInfinityAndValuesBeyondEitherThresholdSign) {
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    for (double invalid : {nan, inf, -inf, 2.0, -2.0}) {
        const TFunction f(
            [invalid](double x) { return x == 2.0 ? invalid : 0.0; },
            [](double) { return 0.0; }, "gap");
        PlotSvg(f, 0.0, 4.0, 5, Path(), {100, 100, 1.0});
        const auto svg = Read();
        const std::vector<Polyline> expected{
            {{20, 50}, {35, 50}}, {{65, 50}, {80, 50}}};
        EXPECT_EQ(ReadPolylines(svg), expected);
        EXPECT_EQ(CountElements(svg, "circle"), 0u);
    }
}

TEST_F(Plot, AcceptsValuesExactlyAtThreshold) {
    PlotSvg(factory_.Create("ident"), -1.0, 1.0, 3, Path(), {100, 100, 1.0});
    const std::vector<Polyline> expected{{{20, 80}, {50, 50}, {80, 20}}};
    EXPECT_EQ(ReadPolylines(Read()), expected);
}

TEST_F(Plot, DrawsIsolatedValidSampleAsCircle) {
    const TFunction f(
        [](double x) {
            return x == 0.0 ? 3.0 : std::numeric_limits<double>::quiet_NaN();
        },
        [](double) { return 0.0; }, "isolated");
    PlotSvg(f, -1.0, 1.0, 3, Path(), {100, 100, 1e6});
    const auto svg = Read();
    EXPECT_TRUE(ReadPolylines(svg).empty());
    EXPECT_EQ(CountElements(svg, "circle"), 1u);
    EXPECT_NE(svg.find("cx=\"50.000000\" cy=\"50.000000\""), std::string::npos);
}

TEST_F(Plot, SupportsSeveralIsolatedRunsAndInvalidEndpoints) {
    const TFunction f(
        [](double x) {
            return x == 1.0 || x == 3.0 ? x : std::numeric_limits<double>::infinity();
        },
        [](double) { return 0.0; }, "isolated runs");
    PlotSvg(f, 0.0, 4.0, 5, Path(), {100, 100, 1e6});
    const auto svg = Read();
    EXPECT_TRUE(ReadPolylines(svg).empty());
    EXPECT_EQ(CountElements(svg, "circle"), 2u);
    EXPECT_NE(svg.find("cx=\"35.000000\" cy=\"80.000000\""), std::string::npos);
    EXPECT_NE(svg.find("cx=\"65.000000\" cy=\"20.000000\""), std::string::npos);
}

TEST_F(Plot, WritesFrameAndMessageWhenNoSamplesAreValid) {
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    for (double invalid : {nan, inf, -inf, 2.0}) {
        const TFunction f([invalid](double) { return invalid; },
                          [](double) { return 0.0; }, "invalid");
        PlotSvg(f, 0.0, 1.0, 3, Path(), {100, 100, 1.0});
        const auto svg = Read();
        EXPECT_EQ(CountElements(svg, "rect"), 1u);
        EXPECT_NE(svg.find("No valid samples"), std::string::npos);
        EXPECT_NE(svg.find("</svg>\n"), std::string::npos);
        EXPECT_EQ(CountElements(svg, "polyline"), 0u);
        EXPECT_EQ(CountElements(svg, "circle"), 0u);
    }
}

TEST_F(Plot, PlotsExpressionWithoutConnectingAcrossSampledPole) {
    const auto f = factory_.Create("const", 1) / factory_.Create("ident");
    PlotSvg(f, -1.0, 1.0, 5, Path(), {100, 100, 1e6});
    const std::vector<Polyline> expected{
        {{20, 65}, {35, 80}}, {{65, 20}, {80, 35}}};
    EXPECT_EQ(ReadPolylines(Read()), expected);
}

TEST_F(Plot, HandlesVeryLargeFiniteBoundsAndYRanges) {
    const double limit = std::numeric_limits<double>::max();
    std::vector<double> arguments;
    const TFunction f(
        [&arguments](double x) {
            arguments.push_back(x);
            return x;
        }, [](double) { return 1.0; }, "x");
    PlotSvg(f, -limit, limit, 3, Path(), {100, 100, limit});
    EXPECT_EQ(arguments, (std::vector<double>{-limit, 0.0, limit}));
    const std::vector<Polyline> expected{{{20, 80}, {50, 50}, {80, 20}}};
    EXPECT_EQ(ReadPolylines(Read()), expected);

    PlotSvg(factory_.Create("const", limit), 0.0, 1.0, 2, Path(), {100, 100, limit});
    EXPECT_EQ(ReadPolylines(Read()), (std::vector<Polyline>{{{20, 50}, {80, 50}}}));
}

TEST_F(Plot, RejectsInvalidIntervalsBeforeEvaluatingFunction) {
    int calls = 0;
    const TFunction f([&calls](double x) { ++calls; return x; },
                      [](double) { return 1.0; }, "x");
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const std::vector<Point> intervals{
        {0, 0}, {1, -1}, {-inf, 1}, {0, inf}, {nan, 1}, {0, nan}};
    for (const auto& bounds : intervals) {
        EXPECT_THROW(PlotSvg(f, bounds.first, bounds.second, 2, Path()), std::logic_error);
    }
    EXPECT_EQ(calls, 0);
    EXPECT_FALSE(std::filesystem::exists(Path()));
}

TEST_F(Plot, RejectsTooFewSamples) {
    const auto f = factory_.Create("ident");
    EXPECT_THROW(PlotSvg(f, 0, 1, 0, Path()), std::logic_error);
    EXPECT_THROW(PlotSvg(f, 0, 1, 1, Path()), std::logic_error);
}

TEST_F(Plot, RejectsDimensionsWithoutRoomForMargins) {
    const auto f = factory_.Create("ident");
    for (int size : {-1, 0, 40}) {
        EXPECT_THROW(PlotSvg(f, 0, 1, 2, Path(), (PlotOptions{size, 100, 1e6})),
                     std::logic_error);
        EXPECT_THROW(PlotSvg(f, 0, 1, 2, Path(), (PlotOptions{100, size, 1e6})),
                     std::logic_error);
    }
    EXPECT_NO_THROW(PlotSvg(f, 0, 1, 2, Path(), (PlotOptions{41, 41, 1e6})));
}

TEST_F(Plot, RejectsNonPositiveOrNonFiniteThreshold) {
    const auto f = factory_.Create("ident");
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    for (double threshold : {0.0, -1.0, inf, -inf, nan}) {
        EXPECT_THROW(PlotSvg(f, 0, 1, 2, Path(), (PlotOptions{100, 100, threshold})),
                     std::logic_error);
    }
}

TEST_F(Plot, ReportsFileWriteFailuresAsRuntimeError) {
    const auto f = factory_.Create("ident");
    EXPECT_THROW(PlotSvg(f, 0, 1, 2, Path("missing/plot.svg")), std::runtime_error);
    EXPECT_THROW(PlotSvg(f, 0, 1, 2, directory_.string()), std::runtime_error);
}

TEST_F(Plot, OutputIsByteIdenticalIndependentOfPathAndGlobalLocale) {
    const auto f = factory_.Create("power", 2) - factory_.Create("const", 0.5);
    PlotSvg(f, -1, 2, 7, Path("first.svg"));

    class CommaDecimal : public std::numpunct<char> {
        char do_decimal_point() const override { return ','; }
    };
    struct LocaleGuard {
        std::locale previous = std::locale();
        ~LocaleGuard() { std::locale::global(previous); }
    };
    {
        const LocaleGuard guard;
        std::locale::global(std::locale(std::locale::classic(), new CommaDecimal));
        PlotSvg(f, -1, 2, 7, Path("second.svg"));
    }
    const auto svg = Read("first.svg");
    EXPECT_EQ(svg, Read("second.svg"));
    EXPECT_EQ(svg.find('\r'), std::string::npos);
    EXPECT_EQ(svg.find(directory_.string()), std::string::npos);
    const std::regex fixed_coordinate("[0-9]+\\.[0-9]{6},[0-9]+\\.[0-9]{6}");
    EXPECT_TRUE(std::regex_search(svg, fixed_coordinate));
}

TEST_F(Plot, PropagatesFunctionExceptionWithoutTruncatingExistingOutput) {
    {
        std::ofstream existing(Path());
        existing << "original content";
    }
    const TFunction f(
        [](double) -> double { throw std::logic_error("value failed"); },
        [](double) { return 0.0; }, "throwing");
    EXPECT_THROW(PlotSvg(f, 0, 1, 2, Path()), std::logic_error);
    EXPECT_EQ(Read(), "original content");
}

}  // namespace
