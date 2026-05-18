#include "mathfunctions.h"
#include <cmath>

const double MathFunctions::PI = 3.14159265358979323846;
const double MathFunctions::E = 2.71828182845904523536;
const double MathFunctions::EPS = 1e-12; // не используется, но оставим

// Просто обёртки над стандартными функциями
double MathFunctions::sin(double x) { return std::sin(x); }
double MathFunctions::cos(double x) { return std::cos(x); }
double MathFunctions::tan(double x) { return std::tan(x); }
double MathFunctions::cot(double x) { return 1.0 / std::tan(x); }
double MathFunctions::asin(double x) { return std::asin(x); }
double MathFunctions::acos(double x) { return std::acos(x); }
double MathFunctions::atan(double x) { return std::atan(x); }
double MathFunctions::sinh(double x) { return std::sinh(x); }
double MathFunctions::cosh(double x) { return std::cosh(x); }
double MathFunctions::tanh(double x) { return std::tanh(x); }
double MathFunctions::exp(double x) { return std::exp(x); }
double MathFunctions::ln(double x) { return std::log(x); }
double MathFunctions::log10(double x) { return std::log10(x); }
double MathFunctions::log(double base, double x) { return std::log(x) / std::log(base); }
double MathFunctions::pow(double base, double exponent) { return std::pow(base, exponent); }
double MathFunctions::sqrt(double x) { return std::sqrt(x); }
double MathFunctions::root(double x, int n) { return std::pow(x, 1.0 / n); }

// Вспомогательные функции оставим как есть (не используются)
double MathFunctions::factorial(int n) { return 1.0; }
double MathFunctions::power_int(double x, int n) { return std::pow(x, n); }
double MathFunctions::ln_series(double x) { return 0.0; }
