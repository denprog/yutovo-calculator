/*
 * Yutovo Calculator
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#ifndef __VECTOR_H__
#define __VECTOR_H__

#include "real.h"
#include "rational.h"
#include "complex.h"
#include <algorithm>
#include <vector>

namespace yutovo_calculator
{

Real exp(const Real& num);
Real ln(const Real& num);
Real lg(const Real& num);
Real sqrt(const Real& num);
Real integer(const Real& num);
Real fract(const Real& num);
Real ceil(const Real& num);
Real floor(const Real& num);
Real round(const Real& num);
Real trunc(const Real& num);
Real rad(const Real& num);
Real deg(const Real& num);
Real minute(const Real& num);
Real second(const Real& num);
Real grad(const Real& num);
Real sin(const Real& num);
Real cos(const Real& num);
Real tg(const Real& num);
Real ctg(const Real& num);
Real sec(const Real& num);
Real cosec(const Real& num);
Real arcsin(const Real& num);
Real arccos(const Real& num);
Real arctg(const Real& num);
Real arcctg(const Real& num);
Real arcsec(const Real& num);
Real arccosec(const Real& num);
Real sh(const Real& num);
Real ch(const Real& num);
Real th(const Real& num);
Real cth(const Real& num);
Real sch(const Real& num);
Real csch(const Real& num);
Real arsh(const Real& num);
Real arch(const Real& num);
Real arth(const Real& num);
Real arcth(const Real& num);
Real arsch(const Real& num);
Real arcsch(const Real& num);
Real pow(const Real& num1, const Real& num2);
Real log(const Real& num1, const Real& num2);
Real root(const Real& num1, const Real& num2);
Real pi(const int precision);
Real exp(const int precision);
Real arc_minute(const int precision);
Real arc_second(const int precision);

Complex exp(const Complex& num, int& res_pos);
Complex ln(const Complex& num, int& res_pos);
Complex lg(const Complex& num, int& res_pos);
Complex sqrt(const Complex& num, int& res_pos);
Complex rad(const Complex& num, int& res_pos);
Complex deg(const Complex& num, int& res_pos);
Complex minute(const Complex& num, int& res_pos);
Complex second(const Complex& num, int& res_pos);
Complex grad(const Complex& num, int& res_pos);
Complex sin(const Complex& num, int& res_pos);
Complex cos(const Complex& num, int& res_pos);
Complex tg(const Complex& num, int& res_pos);
Complex ctg(const Complex& num, int& res_pos);
Complex sec(const Complex& num, int& res_pos);
Complex cosec(const Complex& num, int& res_pos);
Complex arcsin(const Complex& num, int& res_pos);
Complex arccos(const Complex& num, int& res_pos);
Complex arctg(const Complex& num, int& res_pos);
Complex arcctg(const Complex& num, int& res_pos);
Complex arcsec(const Complex& num, int& res_pos);
Complex arccosec(const Complex& num, int& res_pos);
Complex sh(const Complex& num, int& res_pos);
Complex ch(const Complex& num, int& res_pos);
Complex th(const Complex& num, int& res_pos);
Complex cth(const Complex& num, int& res_pos);
Complex sch(const Complex& num, int& res_pos);
Complex csch(const Complex& num, int& res_pos);
Complex arsh(const Complex& num, int& res_pos);
Complex arch(const Complex& num, int& res_pos);
Complex arth(const Complex& num, int& res_pos);
Complex arcth(const Complex& num, int& res_pos);
Complex arsch(const Complex& num, int& res_pos);
Complex arcsch(const Complex& num, int& res_pos);
Complex pow(const Complex& num1, const Complex& num2, int& res_pos);
Complex log(const Complex& num1, const Complex& num2, int& res_pos);
Complex root(const Complex& num1, const Complex& num2, int& res_pos);
Complex re(const Complex& num);
Complex im(const Complex& num);
Complex mod(const Complex& num);
Complex arg(const Complex& num);
Complex pi_complex(const int precision, AngleMeasure angle_measure);
Complex exp_complex(const int precision, AngleMeasure angle_measure);

Rational pow(const Rational& num1, const Rational& num2);

//A column vector over one of the number types
template<class Number>
class Vector
{
public:
    Vector()
    {
    }

    explicit Vector(int precision)
    {
        numbers.emplace_back(precision);
    }

    Vector(int precision, int num)
    {
        numbers.emplace_back(precision, num);
    }

    Vector(const std::u32string& num)
    {
        numbers.emplace_back(num);
    }

    Vector(const Number& num)
    {
        numbers.push_back(num);
    }

    Vector(const Vector& source) :
        numbers(source.numbers)
    {
    }

public:
    typedef Number value_type;
    typedef Vector<Number> VectorType;

    Vector<Number>& operator=(const Vector<Number>& num)
    {
        numbers = num.numbers;
        return *this;
    }

    Vector<Number>& operator=(const Number& num)
    {
        numbers.clear();
        numbers.push_back(num);
        return *this;
    }

    Vector<Number>& operator=(const std::u32string& num)
    {
        numbers.clear();
        numbers.emplace_back(num);
        return *this;
    }

    Vector<Number> operator+() const
    {
        return *this;
    }

    Vector<Number> operator-() const
    {
        Vector<Number> res(*this);
        for (auto& element : res.numbers)
            element = -element;
        return res;
    }

    friend Vector<Number> operator+(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        if (num1.numbers.size() == 1 && num1.numbers[0] == 0)
            return num2;
        if (num2.numbers.size() == 1 && num2.numbers[0] == 0)
            return num1;
        if (num1.numbers.size() != num2.numbers.size())
            throw MathException(IncorrectOperation);
        Vector<Number> res(num1);
        for (size_t i = 0; i < num1.numbers.size(); ++i)
            res.numbers[i] += num2.numbers[i];
        return res;
    }

    friend Vector<Number> operator-(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        if (num2.numbers.size() == 1 && num2.numbers[0] == 0)
            return num1;
        if (num1.numbers.size() != num2.numbers.size())
            throw MathException(IncorrectOperation);
        Vector<Number> res(num1);
        for (size_t i = 0; i < num1.numbers.size(); ++i)
            res.numbers[i] -= num2.numbers[i];
        return res;
    }

    friend Vector<Number> operator*(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        if (num1.numbers.size() == 1)
            return VectorScalarProduct(num1.numbers[0], num2);
        if (num2.numbers.size() == 1)
            return VectorScalarProduct(num2.numbers[0], num1);
        return dot(num1, num2);
    }

    friend Vector<Number> operator/(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        if (num2.numbers.size() != 1)
            throw MathException(IncorrectOperation);
        Vector<Number> res(num1);
        for (auto& element : res.numbers)
            element = element / num2.numbers[0];
        return res;
    }

    void operator+=(const Vector<Number>& num)
    {
        *this = *this + num;
    }

    void operator-=(const Vector<Number>& num)
    {
        *this = *this - num;
    }

    void operator*=(const Vector<Number>& num)
    {
        *this = *this * num;
    }

    void operator/=(const Vector<Number>& num)
    {
        *this = *this / num;
    }

public:
    friend bool operator==(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        if (num1.numbers.size() != num2.numbers.size())
            throw MathException(IncorrectOperation);
        for (size_t i = 0; i < num1.numbers.size(); ++i)
        {
            if (num1.numbers[i] != num2.numbers[i])
                return false;
        }
        return true;
    }

    friend bool operator==(const Vector<Number>& num1, const int num2)
    {
        if (num1.numbers.size() != 1)
            throw MathException(IncorrectOperation);
        return num1.numbers[0] == num2;
    }

    friend bool operator!=(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        return !(operator==(num1, num2));
    }

    friend bool operator!=(const Vector<Number>& num1, const int num2)
    {
        return !(operator==(num1, num2));
    }

    friend bool operator>(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        throw MathException(IncorrectComparison);
    }

    friend bool operator>=(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        throw MathException(IncorrectComparison);
    }

    friend bool operator<(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        throw MathException(IncorrectComparison);
    }

    friend bool operator<=(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        throw MathException(IncorrectComparison);
    }

public:
    static int VectorElementToInt(const Number& value)
    {
        if constexpr (std::is_same_v<Number, Complex>)
            return (int)module(value);
        else
            return (int)value;
    }

private:
    static auto VectorElementMagnitude(const Number& value)
    {
        if constexpr (std::is_same_v<Number, Complex>)
            return module(value);
        else
            return abs(value);
    }

    static Number VectorElementFromInt(const Number& sample, int value)
    {
        Number res = sample;
        res = value;
        return res;
    }

    static Vector<Number> VectorFromScalar(const Number& value)
    {
        Vector<Number> res;
        res.numbers.push_back(value);
        return res;
    }

    static Number VectorSumOfSquaredMagnitudes(const Vector<Number>& num)
    {
        Number sum = num.numbers[0] * num.numbers[0];
        for (size_t i = 1; i < num.numbers.size(); ++i)
            sum = sum + num.numbers[i] * num.numbers[i];
        return sum;
    }

    friend Vector<Number> VectorScalarProduct(const Number& scalar, const Vector<Number>& vector)
    {
        Vector<Number> res(vector);
        for (auto& element : res.numbers)
            element = scalar * element;
        return res;
    }

public:
    friend Vector<Number> dot(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        if (num1.numbers.empty() || num1.numbers.size() != num2.numbers.size())
            throw MathException(IncorrectOperation);
        Number sum = VectorElementFromInt(num1.numbers[0], 0);
        for (size_t i = 0; i < num1.numbers.size(); ++i)
            sum = sum + num1.numbers[i] * num2.numbers[i];
        return VectorFromScalar(sum);
    }

    //The cross product of two 3-dimensional vectors
    friend Vector<Number> cross(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        if (num1.numbers.size() != 3 || num2.numbers.size() != 3)
            throw MathException(IncorrectOperation);
        Vector<Number> res;
        res.Add(num1.numbers[1] * num2.numbers[2] - num1.numbers[2] * num2.numbers[1]);
        res.Add(num1.numbers[2] * num2.numbers[0] - num1.numbers[0] * num2.numbers[2]);
        res.Add(num1.numbers[0] * num2.numbers[1] - num1.numbers[1] * num2.numbers[0]);
        return res;
    }

    //The Euclidean norm (the length) of a vector; for rational elements the result must stay exact
    friend Vector<Number> norm(const Vector<Number>& num)
    {
        if (num.numbers.empty())
            throw MathException(IncorrectOperation);
        if constexpr (std::is_same_v<Number, Complex>)
        {
            //the sum of the squared modules is a real value, so the norm is real as well
            Real squares = module(num.numbers[0]) * module(num.numbers[0]);
            for (size_t i = 1; i < num.numbers.size(); ++i)
                squares = squares + module(num.numbers[i]) * module(num.numbers[i]);
            return VectorFromScalar(Number(sqrt(squares)));
        }
        else
        {
            Number squares = VectorSumOfSquaredMagnitudes(num);
            return VectorFromScalar(sqrt(squares));
        }
    }

    //The vector of length 1 in the same direction; the zero vector has no direction
    friend Vector<Number> normalize(const Vector<Number>& num)
    {
        Vector<Number> length = norm(num);
        if (length.numbers[0] == 0)
            throw MathException(DivisionByZero);
        Vector<Number> res(num);
        for (auto& element : res.numbers)
            element = element / length.numbers[0];
        return res;
    }

    friend Vector<Number> angle(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        if (num1.numbers.empty() || num1.numbers.size() != num2.numbers.size())
            throw MathException(IncorrectOperation);
        Vector<Number> length1 = norm(num1);
        Vector<Number> length2 = norm(num2);
        if (length1.numbers[0] == 0 || length2.numbers[0] == 0)
            throw MathException(DivisionByZero);
        Number cosine = dot(num1, num2).numbers[0] / (length1.numbers[0] * length2.numbers[0]);
        if constexpr (std::is_same_v<Number, Complex>)
        {
            int result_position = 0;
            return VectorFromScalar(arccos(cosine, result_position));
        }
        else
            return VectorFromScalar(arccos(cosine));
    }

    friend Vector<Number> abs(const Vector<Number>& num)
    {
        return norm(num);
    }

    friend Vector<Number> sign(const Vector<Number>& num)
    {
        //the sign of a vector is the vector of length 1 in the same direction, the sign of a zero vector is a zero vector
        Vector<Number> length = norm(num);
        if (length.numbers[0] == 0)
        {
            Vector<Number> res(num);
            for (auto& element : res.numbers)
                element = element - element;
            return res;
        }
        Vector<Number> res(num);
        for (auto& element : res.numbers)
            element = element / length.numbers[0];
        return res;
    }

    friend Vector<Number> size(const Vector<Number>& num)
    {
        if (num.numbers.empty())
            throw MathException(IncorrectOperation);
        return VectorFromScalar(VectorElementFromInt(num.numbers[0], (int)num.numbers.size()));
    }

private:
    friend Vector<Number> ForEach(Number (*func)(const Number&), const Vector<Number>& num)
    {
        Vector<Number> res;
        for (auto& element : num.numbers)
            res.numbers.push_back(func(element));
        return res;
    }

    friend Vector<Number> ForEach(Number (*func)(const Number&, int&), const Vector<Number>& num, int& res_pos)
    {
        Vector<Number> res;
        for (auto& element : num.numbers)
            res.numbers.push_back(func(element, res_pos));
        return res;
    }

    friend Vector<Number> ForEach(Number (*func)(const Number&, const Number&), const Vector<Number>& num1, const Vector<Number>& num2)
    {
        if (num1.numbers.size() == num2.numbers.size())
        {
            Vector<Number> res;
            for (size_t i = 0; i < num1.numbers.size(); ++i)
                res.numbers.push_back(func(num1.numbers[i], num2.numbers[i]));
            return res;
        }
        //a single-value argument is broadcast to every element, like the scalar shortcuts of the arithmetic operators
        if (num1.numbers.size() == 1)
        {
            Vector<Number> res;
            for (auto& element : num2.numbers)
                res.numbers.push_back(func(num1.numbers[0], element));
            return res;
        }
        if (num2.numbers.size() == 1)
        {
            Vector<Number> res;
            for (auto& element : num1.numbers)
                res.numbers.push_back(func(element, num2.numbers[0]));
            return res;
        }
        throw MathException(IncorrectOperation);
    }

    friend Vector<Number> ForEach(Number (*func)(const Number&, const Number&, int&), const Vector<Number>& num1,
        const Vector<Number>& num2, int& res_pos)
    {
        if (num1.numbers.size() == num2.numbers.size())
        {
            Vector<Number> res;
            for (size_t i = 0; i < num1.numbers.size(); ++i)
                res.numbers.push_back(func(num1.numbers[i], num2.numbers[i], res_pos));
            return res;
        }
        if (num1.numbers.size() == 1)
        {
            Vector<Number> res;
            for (auto& element : num2.numbers)
                res.numbers.push_back(func(num1.numbers[0], element, res_pos));
            return res;
        }
        if (num2.numbers.size() == 1)
        {
            Vector<Number> res;
            for (auto& element : num1.numbers)
                res.numbers.push_back(func(element, num2.numbers[0], res_pos));
            return res;
        }
        throw MathException(IncorrectOperation);
    }

public:
    friend Vector<Number> exp(const Vector<Number>& num)
    {
        return ForEach(exp, num);
    }

    friend Vector<Number> ln(const Vector<Number>& num)
    {
        return ForEach(ln, num);
    }

    friend Vector<Number> lg(const Vector<Number>& num)
    {
        return ForEach(lg, num);
    }

    friend Vector<Number> sqrt(const Vector<Number>& num)
    {
        return ForEach(sqrt, num);
    }

    friend Vector<Number> integer(const Vector<Number>& num)
    {
        return ForEach(integer, num);
    }

    friend Vector<Number> fract(const Vector<Number>& num)
    {
        return ForEach(fract, num);
    }

    friend Vector<Number> ceil(const Vector<Number>& num)
    {
        return ForEach(ceil, num);
    }

    friend Vector<Number> floor(const Vector<Number>& num)
    {
        return ForEach(floor, num);
    }

    friend Vector<Number> round(const Vector<Number>& num)
    {
        return ForEach(round, num);
    }

    friend Vector<Number> trunc(const Vector<Number>& num)
    {
        return ForEach(trunc, num);
    }

    friend Vector<Number> rad(const Vector<Number>& num)
    {
        return ForEach(rad, num);
    }

    friend Vector<Number> deg(const Vector<Number>& num)
    {
        return ForEach(deg, num);
    }

    friend Vector<Number> minute(const Vector<Number>& num)
    {
        return ForEach(minute, num);
    }

    friend Vector<Number> second(const Vector<Number>& num)
    {
        return ForEach(second, num);
    }

    friend Vector<Number> grad(const Vector<Number>& num)
    {
        return ForEach(grad, num);
    }

    friend Vector<Number> sin(const Vector<Number>& num)
    {
        return ForEach(sin, num);
    }

    friend Vector<Number> cos(const Vector<Number>& num)
    {
        return ForEach(cos, num);
    }

    friend Vector<Number> tg(const Vector<Number>& num)
    {
        return ForEach(tg, num);
    }

    friend Vector<Number> ctg(const Vector<Number>& num)
    {
        return ForEach(ctg, num);
    }

    friend Vector<Number> sec(const Vector<Number>& num)
    {
        return ForEach(sec, num);
    }

    friend Vector<Number> cosec(const Vector<Number>& num)
    {
        return ForEach(cosec, num);
    }

    friend Vector<Number> arcsin(const Vector<Number>& num)
    {
        return ForEach(arcsin, num);
    }

    friend Vector<Number> arccos(const Vector<Number>& num)
    {
        return ForEach(arccos, num);
    }

    friend Vector<Number> arctg(const Vector<Number>& num)
    {
        return ForEach(arctg, num);
    }

    friend Vector<Number> arcctg(const Vector<Number>& num)
    {
        return ForEach(arcctg, num);
    }

    friend Vector<Number> arcsec(const Vector<Number>& num)
    {
        return ForEach(arcsec, num);
    }

    friend Vector<Number> arccosec(const Vector<Number>& num)
    {
        return ForEach(arccosec, num);
    }

    friend Vector<Number> sh(const Vector<Number>& num)
    {
        return ForEach(sh, num);
    }

    friend Vector<Number> ch(const Vector<Number>& num)
    {
        return ForEach(ch, num);
    }

    friend Vector<Number> th(const Vector<Number>& num)
    {
        return ForEach(th, num);
    }

    friend Vector<Number> cth(const Vector<Number>& num)
    {
        return ForEach(cth, num);
    }

    friend Vector<Number> sch(const Vector<Number>& num)
    {
        return ForEach(sch, num);
    }

    friend Vector<Number> csch(const Vector<Number>& num)
    {
        return ForEach(csch, num);
    }

    friend Vector<Number> arsh(const Vector<Number>& num)
    {
        return ForEach(arsh, num);
    }

    friend Vector<Number> arch(const Vector<Number>& num)
    {
        return ForEach(arch, num);
    }

    friend Vector<Number> arth(const Vector<Number>& num)
    {
        return ForEach(arth, num);
    }

    friend Vector<Number> arcth(const Vector<Number>& num)
    {
        return ForEach(arcth, num);
    }

    friend Vector<Number> arsch(const Vector<Number>& num)
    {
        return ForEach(arsch, num);
    }

    friend Vector<Number> arcsch(const Vector<Number>& num)
    {
        return ForEach(arcsch, num);
    }

    friend Vector<Number> pow(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        return ForEach(pow, num1, num2);
    }

    friend Vector<Number> log(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        return ForEach(log, num1, num2);
    }

    friend Vector<Number> root(const Vector<Number>& num1, const Vector<Number>& num2)
    {
        return ForEach(root, num1, num2);
    }

    //The smallest (the largest) element of the vector; complex elements compare with the canonical ordering, the real part first
    friend Vector<Number> min(const Vector<Number>& num)
    {
        if (num.numbers.empty())
            throw MathException(IncorrectOperation);
        Number res = num.numbers[0];
        for (size_t i = 1; i < num.numbers.size(); ++i)
        {
            if (num.numbers[i] < res)
                res = num.numbers[i];
        }
        return VectorFromScalar(res);
    }

    friend Vector<Number> max(const Vector<Number>& num)
    {
        if (num.numbers.empty())
            throw MathException(IncorrectOperation);
        Number res = num.numbers[0];
        for (size_t i = 1; i < num.numbers.size(); ++i)
        {
            if (res < num.numbers[i])
                res = num.numbers[i];
        }
        return VectorFromScalar(res);
    }

public:
    friend Vector<Number> exp(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(exp, num, res_pos);
    }

    friend Vector<Number> ln(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(ln, num, res_pos);
    }

    friend Vector<Number> lg(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(lg, num, res_pos);
    }

    friend Vector<Number> sqrt(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(sqrt, num, res_pos);
    }

    friend Vector<Number> rad(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(rad, num, res_pos);
    }

    friend Vector<Number> deg(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(deg, num, res_pos);
    }

    friend Vector<Number> minute(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(minute, num, res_pos);
    }

    friend Vector<Number> second(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(second, num, res_pos);
    }

    friend Vector<Number> grad(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(grad, num, res_pos);
    }

    friend Vector<Number> sin(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(sin, num, res_pos);
    }

    friend Vector<Number> cos(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(cos, num, res_pos);
    }

    friend Vector<Number> tg(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(tg, num, res_pos);
    }

    friend Vector<Number> ctg(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(ctg, num, res_pos);
    }

    friend Vector<Number> sec(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(sec, num, res_pos);
    }

    friend Vector<Number> cosec(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(cosec, num, res_pos);
    }

    friend Vector<Number> arcsin(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(arcsin, num, res_pos);
    }

    friend Vector<Number> arccos(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(arccos, num, res_pos);
    }

    friend Vector<Number> arctg(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(arctg, num, res_pos);
    }

    friend Vector<Number> arcctg(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(arcctg, num, res_pos);
    }

    friend Vector<Number> arcsec(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(arcsec, num, res_pos);
    }

    friend Vector<Number> arccosec(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(arccosec, num, res_pos);
    }

    friend Vector<Number> sh(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(sh, num, res_pos);
    }

    friend Vector<Number> ch(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(ch, num, res_pos);
    }

    friend Vector<Number> th(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(th, num, res_pos);
    }

    friend Vector<Number> cth(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(cth, num, res_pos);
    }

    friend Vector<Number> sch(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(sch, num, res_pos);
    }

    friend Vector<Number> csch(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(csch, num, res_pos);
    }

    friend Vector<Number> arsh(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(arsh, num, res_pos);
    }

    friend Vector<Number> arch(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(arch, num, res_pos);
    }

    friend Vector<Number> arth(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(arth, num, res_pos);
    }

    friend Vector<Number> arcth(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(arcth, num, res_pos);
    }

    friend Vector<Number> arsch(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(arsch, num, res_pos);
    }

    friend Vector<Number> arcsch(const Vector<Number>& num, int& res_pos)
    {
        return ForEach(arcsch, num, res_pos);
    }

    friend Vector<Number> pow(const Vector<Number>& num1, const Vector<Number>& num2, int& res_pos)
    {
        return ForEach(pow, num1, num2, res_pos);
    }

    friend Vector<Number> log(const Vector<Number>& num1, const Vector<Number>& num2, int& res_pos)
    {
        return ForEach(log, num1, num2, res_pos);
    }

    friend Vector<Number> root(const Vector<Number>& num1, const Vector<Number>& num2, int& res_pos)
    {
        return ForEach(root, num1, num2, res_pos);
    }

    friend Vector<Number> re(const Vector<Number>& num)
    {
        return ForEach(re, num);
    }

    friend Vector<Number> im(const Vector<Number>& num)
    {
        return ForEach(im, num);
    }

    friend Vector<Number> mod(const Vector<Number>& num)
    {
        return ForEach(mod, num);
    }

    friend Vector<Number> arg(const Vector<Number>& num)
    {
        return ForEach(arg, num);
    }

    //The built-in variable factories; the element type constants differ per instantiation, so the same signature would clash
    //between the instantiations as a namespace-scope friend, hence static members instantiated on use
    static Vector<Number> PiVectorReal(const int precision)
    {
        return VectorFromScalar(Number(pi(precision)));
    }

    static Vector<Number> ExpVectorReal(const int precision)
    {
        return VectorFromScalar(Number(exp(precision)));
    }

    static Vector<Number> ArcMinuteVectorReal(const int precision)
    {
        return VectorFromScalar(Number(arc_minute(precision)));
    }

    static Vector<Number> ArcSecondVectorReal(const int precision)
    {
        return VectorFromScalar(Number(arc_second(precision)));
    }

    static Vector<Number> PiVectorComplex(const int precision, AngleMeasure angle_measure)
    {
        return VectorFromScalar(Number(pi_complex(precision, angle_measure)));
    }

    static Vector<Number> ExpVectorComplex(const int precision, AngleMeasure angle_measure)
    {
        return VectorFromScalar(Number(exp_complex(precision, angle_measure)));
    }

public:
    int Size() const
    {
        return (int)numbers.size();
    }

    bool IsSingleValue() const
    {
        return numbers.size() == 1;
    }

    bool IsEmpty() const
    {
        return numbers.empty();
    }

    const Number& GetScalar() const
    {
        if (!IsSingleValue())
            throw MathException(IncorrectOperation);
        return numbers[0];
    }

    const Number& Get(int index) const
    {
        if (index < 0 || index >= (int)numbers.size())
            throw SyntaxException(ArgumentIsOver);
        return numbers[(size_t)index];
    }

    Number& Element(int index)
    {
        if (index < 0 || index >= (int)numbers.size())
            throw SyntaxException(ArgumentIsOver);
        return numbers[(size_t)index];
    }

    void Add(const Number& value)
    {
        numbers.push_back(value);
    }

    void Append(const Vector<Number>& value)
    {
        if (value.numbers.empty())
            throw MathException(IncorrectOperation);
        if (value.numbers.size() == 1)
            numbers.push_back(value.numbers[0]);
        else
            numbers.insert(numbers.end(), value.numbers.begin(), value.numbers.end());
    }

    const std::vector<Number>& Elements() const
    {
        return numbers;
    }

    void SetPrecision(int precision)
    {
        for (auto& element : numbers)
            element.SetPrecision(precision);
    }

    int GetPrecision() const
    {
        if (numbers.empty())
            return 0;
        return numbers[0].GetPrecision();
    }

    Vector<Number> ToRadian() const
    {
        Vector<Number> res;
        res.numbers.resize(numbers.size());
        for (size_t i = 0; i < numbers.size(); ++i)
            res.numbers[i] = numbers[i].ToRadian();
        return res;
    }

    Vector<Number> ToDegree() const
    {
        Vector<Number> res;
        res.numbers.resize(numbers.size());
        for (size_t i = 0; i < numbers.size(); ++i)
            res.numbers[i] = numbers[i].ToDegree();
        return res;
    }

    Vector<Number> ToGrad() const
    {
        Vector<Number> res;
        res.numbers.resize(numbers.size());
        for (size_t i = 0; i < numbers.size(); ++i)
            res.numbers[i] = numbers[i].ToGrad();
        return res;
    }

    AngleMeasure GetAngleMeasure() const
    {
        if constexpr (std::is_same_v<Number, Rational>)
        {
            return AngleMeasure::None;
        }
        else
        {
            if (numbers.empty())
                return AngleMeasure::None;
            Number first = numbers[0];
            return first.GetAngleMeasure();
        }
    }

    void SetAngleMeasure(AngleMeasure angle_measure)
    {
        if constexpr (!std::is_same_v<Number, Rational>)
        {
            for (auto& element : numbers)
                element.SetAngleMeasure(angle_measure);
        }
    }

    bool IsNaN() const
    {
        if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Complex>)
        {
            for (auto& element : numbers)
            {
                if (element.IsNaN())
                    return true;
            }
        }
        return false;
    }

public:
    std::u32string ToString() const
    {
        std::u32string res = U"(";
        for (size_t i = 0; i < numbers.size(); ++i)
        {
            if (i > 0)
                res += U",";
            res += numbers[i].ToString();
        }
        res += U")";
        return res;
    }

    std::string ToStdString(int exp, int accuracy) const
    {
        std::string res = "(";
        for (size_t i = 0; i < numbers.size(); ++i)
        {
            if (i > 0)
                res += ",";
            const Number& element = numbers[i];
            if constexpr (std::is_same_v<Number, Rational>)
                res += element.ToStdString();
            else
                res += element.ToStdString(exp, accuracy);
        }
        res += ")";
        return res;
    }

private:
    std::vector<Number> numbers;
};

template<typename Number>
struct is_vector : std::false_type
{
};

template<typename Number>
struct is_vector<Vector<Number>> : std::true_type
{
};

template<typename Number>
inline constexpr bool is_vector_v = is_vector<Number>::value;

}

#endif
