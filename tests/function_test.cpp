#include "function.hpp"
#include "factory.hpp"

#include <gtest/gtest.h>

#include <array>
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

TEST(Factory, CreatesIdentity) {
    const TFunctionFactory factory;
    const auto function = factory.Create("ident");
    for (double x : {-3.0, 0.0, 2.5}) {
        EXPECT_DOUBLE_EQ(function(x), x);
        EXPECT_DOUBLE_EQ(function.GetDeriv(x), 1.0);
    }
    EXPECT_EQ(function.ToString(), "x");
}

TEST(Factory, CreatesConstant) {
    const TFunctionFactory factory;
    const auto function = factory.Create("const", -2.5);
    for (double x : {-3.0, 0.0, 2.5}) {
        EXPECT_DOUBLE_EQ(function(x), -2.5);
        EXPECT_DOUBLE_EQ(function.GetDeriv(x), 0.0);
    }
    EXPECT_EQ(function.ToString(), "-2.5");
}

TEST(Factory, CreatesIntegerPowerFromIntegerArgument) {
    const TFunctionFactory factory;
    const auto function = factory.Create("power", 3);
    EXPECT_DOUBLE_EQ(function(-2.0), -8.0);
    EXPECT_DOUBLE_EQ(function(0.0), 0.0);
    EXPECT_DOUBLE_EQ(function(2.0), 8.0);
    EXPECT_DOUBLE_EQ(function.GetDeriv(-2.0), 12.0);
    EXPECT_DOUBLE_EQ(function.GetDeriv(0.0), 0.0);
    EXPECT_DOUBLE_EQ(function.GetDeriv(2.0), 12.0);
    EXPECT_EQ(function.ToString(), "x^(3)");
}

TEST(Factory, CreatesFractionalAndNegativePowers) {
    const TFunctionFactory factory;
    const auto square_root = factory.Create("power", 0.5);
    EXPECT_NEAR(square_root(4.0), 2.0, 1e-12);
    EXPECT_NEAR(square_root.GetDeriv(4.0), 0.25, 1e-12);
    EXPECT_TRUE(std::isnan(square_root(-1.0)));
    EXPECT_TRUE(std::isnan(square_root.GetDeriv(-1.0)));
    EXPECT_TRUE(std::isinf(square_root.GetDeriv(0.0)));
    EXPECT_EQ(square_root.ToString(), "x^(0.5)");

    const auto inverse = factory.Create("power", -1.0);
    EXPECT_NEAR(inverse(2.0), 0.5, 1e-12);
    EXPECT_NEAR(inverse.GetDeriv(2.0), -0.25, 1e-12);
    EXPECT_TRUE(std::isinf(inverse(0.0)));
}

TEST(Factory, ZeroPowerHasZeroDerivativeAtZero) {
    const TFunctionFactory factory;
    const auto function = factory.Create("power", 0.0);
    for (double x : {-2.0, 0.0, 2.0}) {
        EXPECT_DOUBLE_EQ(function(x), 1.0);
        EXPECT_DOUBLE_EQ(function.GetDeriv(x), 0.0);
    }
}

TEST(Factory, CreatesExponential) {
    const TFunctionFactory factory;
    const auto function = factory.Create("exp");
    const double e = 2.718281828459045;
    EXPECT_NEAR(function(-1.0), 1.0 / e, 1e-12);
    EXPECT_DOUBLE_EQ(function(0.0), 1.0);
    EXPECT_NEAR(function(1.0), e, 1e-12);
    EXPECT_NEAR(function.GetDeriv(-1.0), 1.0 / e, 1e-12);
    EXPECT_DOUBLE_EQ(function.GetDeriv(0.0), 1.0);
    EXPECT_NEAR(function.GetDeriv(1.0), e, 1e-12);
    EXPECT_EQ(function.ToString(), "exp(x)");
}

TEST(Factory, CreatesPolynomialWithCoefficientsInAscendingOrder) {
    const TFunctionFactory factory;
    const auto function = factory.Create("polynomial", {7, 0, 3, 15});
    EXPECT_DOUBLE_EQ(function(-1.0), -5.0);
    EXPECT_DOUBLE_EQ(function(0.0), 7.0);
    EXPECT_DOUBLE_EQ(function(2.0), 139.0);
    EXPECT_DOUBLE_EQ(function.GetDeriv(-1.0), 39.0);
    EXPECT_DOUBLE_EQ(function.GetDeriv(0.0), 0.0);
    EXPECT_DOUBLE_EQ(function.GetDeriv(2.0), 192.0);
    EXPECT_DOUBLE_EQ(function.GetDeriv(3.0), 423.0);
    EXPECT_EQ(function.ToString(), "7 + 3*x^2 + 15*x^3");
}

TEST(Factory, SupportsConstantLinearAndZeroPolynomials) {
    const TFunctionFactory factory;
    const auto constant = factory.Create("polynomial", {5});
    EXPECT_DOUBLE_EQ(constant(-3.0), 5.0);
    EXPECT_DOUBLE_EQ(constant.GetDeriv(-3.0), 0.0);
    EXPECT_DOUBLE_EQ(constant.GetDeriv(0.0), 0.0);
    EXPECT_EQ(constant.ToString(), "5");

    const auto linear = factory.Create("polynomial", {-2, -3, 0});
    EXPECT_DOUBLE_EQ(linear(2.0), -8.0);
    EXPECT_DOUBLE_EQ(linear.GetDeriv(2.0), -3.0);
    EXPECT_DOUBLE_EQ(linear.GetDeriv(0.0), -3.0);
    EXPECT_EQ(linear.ToString(), "-2 - 3*x");

    const auto zero = factory.Create("polynomial", {0, 0, 0});
    EXPECT_DOUBLE_EQ(zero(2.0), 0.0);
    EXPECT_DOUBLE_EQ(zero.GetDeriv(2.0), 0.0);
    EXPECT_EQ(zero.ToString(), "0");
}

TEST(Factory, FunctionsOwnParametersAndOutliveFactory) {
    const auto function = [] {
        const TFunctionFactory factory;
        TFunctionFactory::Parameters params = std::vector<double>{1.5, -2.0, 0.5};
        const auto result = factory.Create("polynomial", params);
        std::get<std::vector<double>>(params).assign({100.0});
        return result;
    }();
    EXPECT_DOUBLE_EQ(function(3.0), 0.0);
    EXPECT_DOUBLE_EQ(function.GetDeriv(3.0), 1.0);
    EXPECT_EQ(function.ToString(), "1.5 - 2*x + 0.5*x^2");
}

TEST(Factory, RejectsUnknownNames) {
    const TFunctionFactory factory;
    for (const std::string type : {"", "sin", "Power"}) {
        EXPECT_THROW(factory.Create(type), std::logic_error);
    }
}

TEST(Factory, RejectsWrongParameterKinds) {
    const TFunctionFactory factory;
    const TFunctionFactory::Parameters none = std::monostate{};
    const TFunctionFactory::Parameters scalar = 2.0;
    const TFunctionFactory::Parameters coefficients = std::vector<double>{1.0};
    for (const std::string type : {"ident", "exp"}) {
        SCOPED_TRACE(type);
        EXPECT_THROW(factory.Create(type, scalar), std::logic_error);
        EXPECT_THROW(factory.Create(type, coefficients), std::logic_error);
    }
    for (const std::string type : {"const", "power"}) {
        SCOPED_TRACE(type);
        EXPECT_THROW(factory.Create(type, none), std::logic_error);
        EXPECT_THROW(factory.Create(type, coefficients), std::logic_error);
        EXPECT_THROW(factory.Create(type, {2.0}), std::logic_error);
    }
    EXPECT_THROW(factory.Create("polynomial", none), std::logic_error);
    EXPECT_THROW(factory.Create("polynomial", scalar), std::logic_error);
}

TEST(Factory, RejectsEmptyPolynomials) {
    const TFunctionFactory factory;
    EXPECT_THROW(factory.Create("polynomial", {}), std::logic_error);
    EXPECT_THROW(factory.Create("polynomial", std::vector<double>{}), std::logic_error);
}

TEST(Factory, RejectsNonFiniteParameters) {
    const TFunctionFactory factory;
    const double infinity = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    for (double invalid : {infinity, -infinity, nan}) {
        for (const std::string type : {"const", "power"}) {
            SCOPED_TRACE(type);
            EXPECT_THROW(factory.Create(type, invalid), std::logic_error);
        }
        EXPECT_THROW(factory.Create("polynomial", {invalid, 1.0}), std::logic_error);
        EXPECT_THROW(factory.Create("polynomial", {1.0, invalid}), std::logic_error);
    }
}

namespace {

void CheckExpression(const TFunction& expression,
                     const std::array<double, 3>& values,
                     const std::array<double, 3>& derivatives,
                     const std::string& representation) {
    const std::array<double, 3> points{-2.0, 0.0, 2.0};
    for (std::size_t i = 0; i < points.size(); ++i) {
        SCOPED_TRACE(points[i]);
        EXPECT_NEAR(expression(points[i]), values[i], 1e-12);
        EXPECT_NEAR(expression.GetDeriv(points[i]), derivatives[i], 1e-12);
    }
    EXPECT_EQ(expression.ToString(), representation);
}

template <typename Unsupported>
void CheckUnsupportedOperand(const Unsupported& unsupported) {
    const TFunctionFactory factory;
    const auto function = factory.Create("ident");
    EXPECT_THROW(function + unsupported, std::logic_error);
    EXPECT_THROW(unsupported + function, std::logic_error);
    EXPECT_THROW(function - unsupported, std::logic_error);
    EXPECT_THROW(unsupported - function, std::logic_error);
    EXPECT_THROW(function * unsupported, std::logic_error);
    EXPECT_THROW(unsupported * function, std::logic_error);
    EXPECT_THROW(function / unsupported, std::logic_error);
    EXPECT_THROW(unsupported / function, std::logic_error);
}

}  // namespace

TEST(Expression, AddsFunctionsAndDerivatives) {
    const TFunctionFactory factory;
    const auto f = factory.Create("power", 2);
    const auto g = factory.Create("polynomial", {1, 2});
    CheckExpression(f + g, {1.0, 1.0, 9.0}, {-2.0, 2.0, 6.0},
                    "(x^(2)) + (1 + 2*x)");
}

TEST(Expression, SubtractsFunctionsAndDerivatives) {
    const TFunctionFactory factory;
    const auto f = factory.Create("power", 2);
    const auto g = factory.Create("polynomial", {1, 2});
    CheckExpression(f - g, {7.0, -1.0, -1.0}, {-6.0, -2.0, 2.0},
                    "(x^(2)) - (1 + 2*x)");
}

TEST(Expression, AppliesProductRule) {
    const TFunctionFactory factory;
    const auto f = factory.Create("power", 2);
    const auto g = factory.Create("polynomial", {1, 2});
    CheckExpression(f * g, {-12.0, 0.0, 20.0}, {20.0, 0.0, 28.0},
                    "(x^(2)) * (1 + 2*x)");
}

TEST(Expression, AppliesQuotientRule) {
    const TFunctionFactory factory;
    const auto f = factory.Create("power", 2);
    const auto g = factory.Create("polynomial", {1, 2});
    CheckExpression(f / g, {-4.0 / 3.0, 0.0, 0.8}, {4.0 / 9.0, 0.0, 0.48},
                    "(x^(2)) / (1 + 2*x)");
}

TEST(Expression, ComputesNestedExpressionFromTemporaryFunctions) {
    const TFunctionFactory factory;
    const auto expression =
        (factory.Create("ident") + factory.Create("const", 2)) *
        (factory.Create("ident") - factory.Create("const", 1)) /
        (factory.Create("ident") + factory.Create("const", 1));

    // The expression equals x - 2/(x+1) wherever x != -1.
    EXPECT_NEAR(expression(0.0), -2.0, 1e-12);
    EXPECT_NEAR(expression.GetDeriv(0.0), 3.0, 1e-12);
    EXPECT_NEAR(expression(3.0), 2.5, 1e-12);
    EXPECT_NEAR(expression.GetDeriv(3.0), 1.125, 1e-12);
    EXPECT_EQ(expression.ToString(), "(((x) + (2)) * ((x) - (1))) / ((x) + (1))");
}

TEST(Expression, AcceptsAllBasicFunctionTypesAsOperands) {
    const TFunctionFactory factory;
    const auto expression =
        factory.Create("exp") * factory.Create("power", 0.5) +
        factory.Create("polynomial", {1, 2}) - factory.Create("const", 3);

    const double e = 2.718281828459045;
    EXPECT_NEAR(expression(1.0), e, 1e-12);
    EXPECT_NEAR(expression.GetDeriv(1.0), 1.5 * e + 2.0, 1e-12);
}

TEST(Expression, AllOperatorsPreserveOperandsAfterReassignmentAndDestruction) {
    const auto expressions = [] {
        const TFunctionFactory factory;
        auto f = factory.Create("power", 2);
        auto g = factory.Create("polynomial", {1, 1});
        const std::vector<TFunction> results{f + g, f - g, f * g, f / g};
        f = factory.Create("const", 100);
        g = factory.Create("const", 200);
        return results;
    }();

    const std::array<double, 4> values{13.0, 5.0, 36.0, 2.25};
    const std::array<double, 4> derivatives{7.0, 5.0, 33.0, 0.9375};
    for (std::size_t i = 0; i < expressions.size(); ++i) {
        SCOPED_TRACE(i);
        EXPECT_NEAR(expressions[i](3.0), values[i], 1e-12);
        EXPECT_NEAR(expressions[i].GetDeriv(3.0), derivatives[i], 1e-12);
    }
}

TEST(Expression, CopiesAndAssignsNestedExpressions) {
    const TFunctionFactory factory;
    auto assigned = factory.Create("const", 0);
    const auto copy = [&] {
        auto expression = (factory.Create("ident") + factory.Create("const", 2)) *
                          factory.Create("power", 2);
        TFunction result(expression);
        assigned = expression;
        expression = factory.Create("const", 100);
        return result;
    }();

    for (const TFunction* expression : std::array<const TFunction*, 2>{&copy, &assigned}) {
        EXPECT_NEAR((*expression)(3.0), 45.0, 1e-12);
        EXPECT_NEAR(expression->GetDeriv(3.0), 39.0, 1e-12);
        EXPECT_EQ(expression->ToString(), "((x) + (2)) * (x^(2))");
    }
}

TEST(Expression, DefersEvaluationUntilValueOrDerivativeIsRequested) {
    int calls = 0;
    const TFunction throwing(
        [&calls](double) -> double {
            ++calls;
            throw std::runtime_error("value failed");
        },
        [&calls](double) -> double {
            ++calls;
            throw std::runtime_error("derivative failed");
        },
        "throwing");
    const TFunctionFactory factory;
    const auto one = factory.Create("const", 1);
    const std::vector<TFunction> expressions{
        throwing + one, throwing - one, throwing * one, throwing / one};
    EXPECT_EQ(calls, 0);
    for (const auto& expression : expressions) {
        EXPECT_THROW(expression(0.0), std::runtime_error);
        EXPECT_THROW(expression.GetDeriv(0.0), std::runtime_error);
    }
    EXPECT_EQ(calls, 8);
}

TEST(Expression, DivisionByZeroPreservesIEEE754Results) {
    const TFunctionFactory factory;
    const auto reciprocal = factory.Create("const", 1) / factory.Create("ident");
    EXPECT_EQ(reciprocal(0.0), std::numeric_limits<double>::infinity());
    EXPECT_EQ(reciprocal.GetDeriv(0.0), -std::numeric_limits<double>::infinity());

    const auto undefined = factory.Create("ident") / factory.Create("ident");
    EXPECT_TRUE(std::isnan(undefined(0.0)));
    EXPECT_TRUE(std::isnan(undefined.GetDeriv(0.0)));
}

TEST(Expression, PropagatesNaNFromPowerDomain) {
    const TFunctionFactory factory;
    const auto expression = factory.Create("power", 0.5) + factory.Create("const", 1);
    EXPECT_TRUE(std::isnan(expression(-1.0)));
    EXPECT_TRUE(std::isnan(expression.GetDeriv(-1.0)));
}

TEST(Expression, RejectsStringLiteralOnEitherSideOfEachOperator) {
    CheckUnsupportedOperand("abc");
}

TEST(Expression, RejectsStringAndPointerOnEitherSideOfEachOperator) {
    CheckUnsupportedOperand(std::string("abc"));
    const char* text = "abc";
    CheckUnsupportedOperand(text);
}

TEST(Expression, RejectsNumbersOnEitherSideOfEachOperator) {
    CheckUnsupportedOperand(2);
    CheckUnsupportedOperand(2.5);
}

TEST(Expression, RejectsOtherUnsupportedTypesOnEitherSideOfEachOperator) {
    struct Unsupported {};
    CheckUnsupportedOperand(Unsupported{});
    CheckUnsupportedOperand(std::vector<double>{1.0, 2.0});
    CheckUnsupportedOperand(nullptr);
}

TEST(Expression, RejectsUnsupportedRvalueOperandsImmediately) {
    const TFunctionFactory factory;
    EXPECT_THROW(factory.Create("ident") + std::string("abc"), std::logic_error);
    EXPECT_THROW(2.0 - factory.Create("ident"), std::logic_error);
    EXPECT_THROW(factory.Create("ident") * 2, std::logic_error);
    EXPECT_THROW(std::string("abc") / factory.Create("ident"), std::logic_error);
}
