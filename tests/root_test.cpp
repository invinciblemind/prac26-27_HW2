#include "root.hpp"
#include "factory.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

TEST(Root, FindsLinearRootWithDefaultStep) {
    const TFunctionFactory factory;
    const auto f = factory.Create("polynomial", {-6, 2});

    const double root = FindRoot(f, -4.0, 1000);

    EXPECT_NEAR(root, 3.0, 1e-10);
    EXPECT_NEAR(f(root), 0.0, 1e-10);
}

TEST(Root, FindsPositiveAndNegativeRootsOfNonlinearExpression) {
    const TFunctionFactory factory;
    const auto f = factory.Create("power", 2) - factory.Create("const", 2);

    const double positive = FindRoot(f, 1.0, 100, 0.1);
    const double negative = FindRoot(f, -1.0, 100, 0.1);

    EXPECT_NEAR(positive, std::sqrt(2.0), 1e-10);
    EXPECT_NEAR(negative, -std::sqrt(2.0), 1e-10);
    EXPECT_NEAR(f(positive), 0.0, 1e-10);
    EXPECT_NEAR(f(negative), 0.0, 1e-10);
}

TEST(Root, ZeroIterationsReturnsInitialPointWithoutEvaluatingFunction) {
    const TFunction f(
        [](double) -> double { throw std::runtime_error("unexpected value call"); },
        [](double) -> double { throw std::runtime_error("unexpected derivative call"); },
        "throwing");

    EXPECT_DOUBLE_EQ(FindRoot(f, 2.5, 0), 2.5);
}

TEST(Root, OneIterationUsesFunctionValueAndDerivativeAtInitialPoint) {
    const TFunctionFactory factory;
    const auto f = factory.Create("polynomial", {-2, 0, 1});

    // At x=3: f(x)=7 and f'(x)=6, so x_next=3-step*42.
    EXPECT_NEAR(FindRoot(f, 3.0, 1), 2.58, 1e-12);
    EXPECT_NEAR(FindRoot(f, 3.0, 1, 0.1), -1.2, 1e-12);
}

TEST(Root, EvaluatesBothCallablesAtEachCurrentPointForExactlyGivenIterations) {
    std::vector<double> value_points;
    std::vector<double> derivative_points;
    const TFunction f(
        [&value_points](double x) {
            value_points.push_back(x);
            return x - 2.0;
        },
        [&derivative_points](double x) {
            derivative_points.push_back(x);
            return 1.0;
        },
        "x - 2");

    EXPECT_DOUBLE_EQ(FindRoot(f, 0.0, 3, 0.5), 1.75);
    EXPECT_EQ(value_points, (std::vector<double>{0.0, 1.0, 1.5}));
    EXPECT_EQ(derivative_points, (std::vector<double>{0.0, 1.0, 1.5}));
}

TEST(Root, DoesNotStopEarlyWhenStartingAtRoot) {
    int value_calls = 0;
    int derivative_calls = 0;
    const TFunction f(
        [&value_calls](double x) {
            ++value_calls;
            return x;
        },
        [&derivative_calls](double) {
            ++derivative_calls;
            return 1.0;
        },
        "x");

    EXPECT_DOUBLE_EQ(FindRoot(f, 0.0, 5), 0.0);
    EXPECT_EQ(value_calls, 5);
    EXPECT_EQ(derivative_calls, 5);
}

TEST(Root, ReturnsStationaryPointEvenWhenItIsNotRoot) {
    const TFunctionFactory factory;
    const auto f = factory.Create("polynomial", {1, 0, 1});

    const double result = FindRoot(f, 0.0, 10);

    EXPECT_DOUBLE_EQ(result, 0.0);
    EXPECT_DOUBLE_EQ(f(result), 1.0);
}

TEST(Root, RejectsInvalidStepEvenForZeroIterations) {
    const TFunctionFactory factory;
    const auto f = factory.Create("ident");
    const double infinity = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    for (const double step : {0.0, -0.0, -0.01, infinity, -infinity, nan}) {
        SCOPED_TRACE(step);
        EXPECT_THROW(FindRoot(f, 1.0, 1, step), std::logic_error);
        EXPECT_THROW(FindRoot(f, 1.0, 0, step), std::logic_error);
    }
}

TEST(Root, RejectsNonFiniteInitialPointEvenForZeroIterations) {
    const TFunctionFactory factory;
    const auto f = factory.Create("ident");
    const double infinity = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    for (const double x0 : {infinity, -infinity, nan}) {
        SCOPED_TRACE(x0);
        EXPECT_THROW(FindRoot(f, x0, 1), std::logic_error);
        EXPECT_THROW(FindRoot(f, x0, 0), std::logic_error);
    }
}

TEST(Root, PreservesNonFiniteComputationResults) {
    const TFunctionFactory factory;
    const auto f = factory.Create("power", 0.5);

    EXPECT_TRUE(std::isnan(FindRoot(f, -1.0, 2)));
}

TEST(Root, PropagatesExceptionsFromValueAndDerivative) {
    const TFunction throwing_value(
        [](double) -> double { throw std::runtime_error("value failed"); },
        [](double) { return 1.0; }, "throwing value");
    const TFunction throwing_derivative(
        [](double) { return 1.0; },
        [](double) -> double { throw std::runtime_error("derivative failed"); },
        "throwing derivative");

    EXPECT_THROW(FindRoot(throwing_value, 0.0, 1), std::runtime_error);
    EXPECT_THROW(FindRoot(throwing_derivative, 0.0, 1), std::runtime_error);
}
