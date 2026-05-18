#ifndef MATHFUNCTIONS_H
#define MATHFUNCTIONS_H

class MathFunctions
{
public:
    // Базовые константы
    static const double PI;
    static const double E;
    static const double EPS; // точность для рядов

    // Тригонометрические (аргумент в радианах)
    static double sin(double x);
    static double cos(double x);
    static double tan(double x);
    static double cot(double x); // котангенс

    // Обратные тригонометрические
    static double asin(double x);
    static double acos(double x);
    static double atan(double x);

    // Гиперболические
    static double sinh(double x);
    static double cosh(double x);
    static double tanh(double x);

    // Экспонента и логарифмы
    static double exp(double x);
    static double ln(double x);      // натуральный логарифм
    static double log10(double x);   // десятичный логарифм
    static double log(double base, double x); // логарифм по произвольному основанию

    // Степень и корень
    static double pow(double base, double exponent); // для a^b
    static double sqrt(double x);    // квадратный корень (через pow или Ньютон)
    static double root(double x, int n); // корень n-й степени

private:
    // Вспомогательные функции
    static double factorial(int n);
    static double power_int(double x, int n); // целочисленная степень
    static double ln_series(double x);        // ряд для ln(1+x)
};

#endif // MATHFUNCTIONS_H
