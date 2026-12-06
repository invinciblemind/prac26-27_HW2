#include "function.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

TEST(Function, DispatchesValueAndDerivativeThroughConstInterface) {
    std::vector<double> value_arguments;
    std::vector<double> derivative_arguments;
    const TFunction function(
        [&value_arguments](double x) {
            value_arguments.push_back(x);
            return x * x + 3.0;
        },
        [&derivative_arguments](double x) {
            derivative_arguments.push_back(x);
            return 2.0 * x;
        },
        "x^2 + 3");

    EXPECT_DOUBLE_EQ(function(-2.0), 7.0);
    EXPECT_DOUBLE_EQ(function(0.5), 3.25);
    EXPECT_TRUE(derivative_arguments.empty());
    EXPECT_DOUBLE_EQ(function.GetDeriv(-2.0), -4.0);
    EXPECT_DOUBLE_EQ(function.GetDeriv(0.5), 1.0);
    EXPECT_EQ(value_arguments, (std::vector<double>{-2.0, 0.5}));
    EXPECT_EQ(derivative_arguments, (std::vector<double>{-2.0, 0.5}));
    EXPECT_EQ(function.ToString(), "x^2 + 3");
}

TEST(Function, OwnsTemporaryCallablesAndRepresentation) {
    const TFunction function = [] {
        double coefficient = 3.0;
        std::string representation = "3*x";
        TFunction result(
            [coefficient](double x) { return coefficient * x; },
            [coefficient](double) { return coefficient; },
            representation);
        coefficient = 100.0;
        representation = "changed";
        return result;
    }();

    EXPECT_DOUBLE_EQ(function(2.0), 6.0);
    EXPECT_DOUBLE_EQ(function.GetDeriv(2.0), 3.0);
    EXPECT_EQ(function.ToString(), "3*x");
}

TEST(Function, CopyConstructorCopiesCallableState) {
    const TFunction original(
        [calls = 0](double x) mutable { return x + ++calls; },
        [calls = 0](double) mutable { return 10.0 * ++calls; },
        "stateful");

    EXPECT_DOUBLE_EQ(original(2.0), 3.0);
    EXPECT_DOUBLE_EQ(original.GetDeriv(2.0), 10.0);
    const TFunction copy(original);

    EXPECT_DOUBLE_EQ(original(2.0), 4.0);
    EXPECT_DOUBLE_EQ(copy(2.0), 4.0);
    EXPECT_DOUBLE_EQ(original.GetDeriv(2.0), 20.0);
    EXPECT_DOUBLE_EQ(copy.GetDeriv(2.0), 20.0);
    EXPECT_EQ(copy.ToString(), "stateful");
}

TEST(Function, CopySurvivesReassignmentAndDestructionOfSource) {
    const TFunction copy = [] {
        TFunction source(
            [](double x) { return x * x; },
            [](double x) { return 2.0 * x; },
            "x^2");
        TFunction result(source);
        source = TFunction(
            [](double) { return 0.0; }, [](double) { return 0.0; }, "0");
        EXPECT_DOUBLE_EQ(source(3.0), 0.0);
        return result;
    }();

    EXPECT_DOUBLE_EQ(copy(3.0), 9.0);
    EXPECT_DOUBLE_EQ(copy.GetDeriv(3.0), 6.0);
    EXPECT_EQ(copy.ToString(), "x^2");
}

TEST(Function, CopyAssignmentReplacesValueDerivativeAndRepresentation) {
    TFunction assigned(
        [](double) { return -1.0; }, [](double) { return 0.0; }, "-1");
    {
        const double coefficient = 4.0;
        const TFunction source(
            [coefficient](double x) { return coefficient * x; },
            [coefficient](double) { return coefficient; },
            "4*x");
        assigned = source;
    }

    EXPECT_DOUBLE_EQ(assigned(-2.0), -8.0);
    EXPECT_DOUBLE_EQ(assigned.GetDeriv(-2.0), 4.0);
    EXPECT_EQ(assigned.ToString(), "4*x");

    const TFunction& self = assigned;
    assigned = self;
    EXPECT_DOUBLE_EQ(assigned(-2.0), -8.0);
    EXPECT_DOUBLE_EQ(assigned.GetDeriv(-2.0), 4.0);
    EXPECT_EQ(assigned.ToString(), "4*x");
}

TEST(Function, PreservesNonFiniteResults) {
    const TFunction function(
        [](double) { return std::numeric_limits<double>::quiet_NaN(); },
        [](double) { return std::numeric_limits<double>::infinity(); },
        "non-finite");

    EXPECT_TRUE(std::isnan(function(0.0)));
    EXPECT_EQ(function.GetDeriv(0.0), std::numeric_limits<double>::infinity());
}

TEST(Function, PropagatesExceptionsFromCallables) {
    const TFunction function(
        [](double) -> double { throw std::runtime_error("value failed"); },
        [](double) -> double { throw std::logic_error("derivative failed"); },
        "throwing");

    EXPECT_THROW(function(0.0), std::runtime_error);
    EXPECT_THROW(function.GetDeriv(0.0), std::logic_error);
}
