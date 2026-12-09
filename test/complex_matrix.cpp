/*
 * Yutovo Calculator
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include "mock.h"

namespace yutovo_calc_test
{

using namespace yutovo_calculator;
using namespace std::chrono_literals;

TEST_F(CalcTestMatrixComplex, literals1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((1,2i),(3,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((1.E+0,i*2.E+0),(3.E+0,4.E+0))") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((1+1i,2),(3,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((1.E+0+i*1.E+0,2.E+0),(3.E+0,4.E+0))") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, det1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"det(((1,2i),(0,1)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"det(((i,0),(0,i)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(-1.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, det2)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"det(((1+1i,2),(3,4)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(-2.E+0+i*4.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, arithmetic1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((1,i),(0,1))*((1,i),(0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((1.E+0,i*2.E+0),(0.E+0,1.E+0))") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"i*((1,0),(0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((i*1.E+0,0.E+0),(0.E+0,i*1.E+0))") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, inverse1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"inverse(((2i,0),(0,4)))*((2i,0),(0,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((1.E+0,0.E+0),(0.E+0,1.E+0))") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"inverse(((i,i),(1,1)));"), yutovo_calculator::MathException);
}

TEST_F(CalcTestMatrixComplex, trace_and_rank)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"trace(((i,0),(0,2i)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(i*3.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"rank(((i,0),(0,i)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, element_access1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"A=((1,2i),(3,4));");
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"A{0,1};");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(i*2.E+0)") << res.ToStdString(3, 3);
    parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"j0=1;");
    res = parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"A{j0,1};");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(4.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, linsolve1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"linsolve(((i,0),(0,2)),((2i),(4)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((2.E+0),(2.E+0))") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, errors)
{
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"det(((1,2i),(3)));"), yutovo_calculator::MathException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"det(((1,2),(3,4)),1);"), yutovo_calculator::SyntaxException);
}

TEST_F(CalcTestMatrixComplex, implicit_mul_div)
{
    parser.Parse(LogicalId{0, 0, 1}, U"A=((2i,0),(0,4));");
    parser.Parse(LogicalId{0, 0, 2}, U"x=1;");
    parser.Parse(LogicalId{0, 0, 3}, U"y=2;");
    auto r = parser.Parse(LogicalId{0, 0, 4}, U"2A;");
    ASSERT_TRUE(r.ToStdString(3, 3) == "((i*4.E+0,0.E+0),(0.E+0,8.E+0))") << r.ToStdString(3, 3);
    r = parser.Parse(LogicalId{0, 0, 5}, U"2A{0,0};");
    ASSERT_TRUE(r.ToStdString(3, 3) == "(i*4.E+0)") << r.ToStdString(3, 3);
    r = parser.Parse(LogicalId{0, 0, 6}, U"(x)/(y)A;");
    ASSERT_TRUE(r.ToStdString(3, 3) == "((i*1.E+0,0.E+0),(0.E+0,2.E+0))") << r.ToStdString(3, 3);
    r = parser.Parse(LogicalId{0, 0, 7}, U"(1/2)A;");
    ASSERT_TRUE(r.ToStdString(3, 3) == "((i*1.E+0,0.E+0),(0.E+0,2.E+0))") << r.ToStdString(3, 3);
    r = parser.Parse(LogicalId{0, 0, 8}, U"2(A);");
    ASSERT_TRUE(r.ToStdString(3, 3) == "((i*4.E+0,0.E+0),(0.E+0,8.E+0))") << r.ToStdString(3, 3);
    r = parser.Parse(LogicalId{0, 0, 9}, U"2det(A);");
    ASSERT_TRUE(r.ToStdString(3, 3) == "(i*16.E+0)") << r.ToStdString(3, 3);
    r = parser.Parse(LogicalId{0, 0, 10}, U"det(A)A;");
    ASSERT_TRUE(r.ToStdString(3, 3) == "((-16.E+0,0.E+0),(0.E+0,i*32.E+0))") << r.ToStdString(3, 3);
}

//The vector operations over complex elements; the norm uses the element modules
TEST_F(CalcTestMatrixComplex, vectors)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"norm((3,4*i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"dot((1+i,1-i),(1-i,1+i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"cross((i,0,0),(0,i,0));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((0.E+0),(0.E+0),(-1.E+0))") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"angle((1,0),(0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.571E+0)") << res.ToStdString(3, 3);
}

//The vertical bar brackets mean the determinant of a matrix
TEST_F(CalcTestMatrixComplex, module1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"|((1,2i),(0,1))|;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"|((i,0),(0,i))|;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(-1.E+0)") << res.ToStdString(3, 3);
}

//The square root computes element-wise; a true two-row matrix keeps its shape through the pipeline
TEST_F(CalcTestMatrixComplex, functions_sqrt1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sqrt((4,9));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,3.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"sqrt(((4,9),(16,25)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((2.E+0,3.E+0),(4.E+0,5.E+0))") << res.ToStdString(3, 3);
}

//The exponent computes element-wise
TEST_F(CalcTestMatrixComplex, functions_exp1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"exp((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,2.718E+0)") << res.ToStdString(3, 3);
}

//The natural logarithm computes element-wise
TEST_F(CalcTestMatrixComplex, functions_ln1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"ln((1,e));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.E+0)") << res.ToStdString(3, 3);
}

//The decimal logarithm computes element-wise
TEST_F(CalcTestMatrixComplex, functions_lg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"lg((1,100));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,2.E+0)") << res.ToStdString(3, 3);
}

//The measure conversion functions assume the plain argument carries the target measure, like in the scalar complex parser
TEST_F(CalcTestMatrixComplex, functions_measure1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"rad((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,2.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"deg((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(57.296E+0,114.592E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"minute((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.955E+0,1.91E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"second((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.0159E+0,0.0318E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 5}, U"grad((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(63.662E+0,127.324E+0)") << res.ToStdString(3, 3);
}

//The cosine computes element-wise
TEST_F(CalcTestMatrixComplex, functions_cos1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"cos((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,0.54E+0)") << res.ToStdString(3, 3);
}

//The tangent computes element-wise
TEST_F(CalcTestMatrixComplex, functions_tg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"tg((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.557E+0)") << res.ToStdString(3, 3);
}

//The cotangent computes element-wise
TEST_F(CalcTestMatrixComplex, functions_ctg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"ctg((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.642E+0,-0.458E+0)") << res.ToStdString(3, 3);
}

//The secant computes element-wise
TEST_F(CalcTestMatrixComplex, functions_sec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sec((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,1.851E+0)") << res.ToStdString(3, 3);
}

//The cosecant computes element-wise
TEST_F(CalcTestMatrixComplex, functions_cosec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"cosec((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.188E+0,1.1E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic sine computes element-wise
TEST_F(CalcTestMatrixComplex, functions_sh1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sh((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.175E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic cosine computes element-wise
TEST_F(CalcTestMatrixComplex, functions_ch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"ch((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,1.543E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic tangent computes element-wise
TEST_F(CalcTestMatrixComplex, functions_th1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"th((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.762E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic cotangent computes element-wise
TEST_F(CalcTestMatrixComplex, functions_cth1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"cth((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.313E+0,1.037E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic secant computes element-wise
TEST_F(CalcTestMatrixComplex, functions_sch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sch((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,0.648E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic cosecant computes element-wise
TEST_F(CalcTestMatrixComplex, functions_csch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"csch((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.851E+0,0.276E+0)") << res.ToStdString(3, 3);
}

//The absolute value and the sign compute element-wise; the module bars keep meaning the determinant
TEST_F(CalcTestMatrixComplex, functions_abs_sign1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"abs(((-3,4*i)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0,4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"sign(((1+i,-2)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.707E+0+i*0.707E+0,-1.E+0)") << res.ToStdString(3, 3);
}

//The real and the imaginary part compute element-wise
TEST_F(CalcTestMatrixComplex, functions_re_im1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"re((1+i,2-i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,2.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"im((1+i,2-i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,-1.E+0)") << res.ToStdString(3, 3);
}

//The module and the argument compute element-wise
TEST_F(CalcTestMatrixComplex, functions_mod_arg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"mod((3,4*i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0,4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arg((1,i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.571E+0)") << res.ToStdString(3, 3);
}

//The logarithm computes element-wise; a single-argument log is the natural logarithm in the non-Russian locales
TEST_F(CalcTestMatrixComplex, functions_log1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"log(2,(8,16));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0,4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"log((1,e));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.E+0)") << res.ToStdString(3, 3);
}

//The power computes element-wise with a single-value broadcast
TEST_F(CalcTestMatrixComplex, functions_pow1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"pow((2,3),2);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(4.E+0,9.E+0)") << res.ToStdString(3, 3);
}

//The root of a power computes element-wise
TEST_F(CalcTestMatrixComplex, functions_root1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"root((8,27),3);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,3.E+0)") << res.ToStdString(3, 3);
}

//The minimum and the maximum are the extremal elements of the whole matrix
TEST_F(CalcTestMatrixComplex, functions_min_max1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"min(((3,1),(2,5)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"max(((3,1),(2,5)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
}

//The pi and e constants resolve through the implicit multiplication forms as well
TEST_F(CalcTestMatrixComplex, functions_constants1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"pi;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.142E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"e;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.718E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"2pi;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(6.283E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"(1)/(2)pi;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.571E+0)") << res.ToStdString(3, 3);
}

//The inverse functions of the complex element type leave microscopic imaginary noise on real arguments and are
//compared with a tolerance, like the complex angle itself
TEST_F(CalcTestMatrixComplex, functions_arcsin1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcsin((0,0.5));");
    ASSERT_TRUE(abs(res.Get(0, 0).GetRe()) <= Real(3, 1e-3f) && abs(res.Get(0, 0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(0, 1).GetRe() - Real(3, 0.5236f)) <= Real(3, 1e-3f) && abs(res.Get(0, 1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, functions_arccos1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arccos((0.5,0.25));");
    ASSERT_TRUE(abs(res.Get(0, 0).GetRe() - Real(3, 1.0472f)) <= Real(3, 1e-3f) && abs(res.Get(0, 0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(0, 1).GetRe() - Real(3, 1.3181f)) <= Real(3, 1e-3f) && abs(res.Get(0, 1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, functions_arctg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arctg((0,1));");
    ASSERT_TRUE(abs(res.Get(0, 0).GetRe()) <= Real(3, 1e-3f) && abs(res.Get(0, 0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(0, 1).GetRe() - Real(3, 0.7854f)) <= Real(3, 1e-3f) && abs(res.Get(0, 1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, functions_arcctg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcctg((1,2));");
    ASSERT_TRUE(abs(res.Get(0, 0).GetRe() - Real(3, 0.7854f)) <= Real(3, 1e-3f) && abs(res.Get(0, 0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(0, 1).GetRe() - Real(3, 0.4636f)) <= Real(3, 1e-3f) && abs(res.Get(0, 1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, functions_arcsec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcsec((2,4));");
    ASSERT_TRUE(abs(res.Get(0, 0).GetRe() - Real(3, 1.0472f)) <= Real(3, 1e-3f) && abs(res.Get(0, 0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(0, 1).GetRe() - Real(3, 1.3181f)) <= Real(3, 1e-3f) && abs(res.Get(0, 1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, functions_arccosec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arccosec((2,4));");
    ASSERT_TRUE(abs(res.Get(0, 0).GetRe() - Real(3, 0.5236f)) <= Real(3, 1e-3f) && abs(res.Get(0, 0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(0, 1).GetRe() - Real(3, 0.2527f)) <= Real(3, 1e-3f) && abs(res.Get(0, 1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, functions_arsh1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arsh((0,1));");
    ASSERT_TRUE(abs(res.Get(0, 0).GetRe()) <= Real(3, 1e-3f) && abs(res.Get(0, 0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(0, 1).GetRe() - Real(3, 0.8814f)) <= Real(3, 1e-3f) && abs(res.Get(0, 1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, functions_arch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arch((1,2));");
    ASSERT_TRUE(abs(res.Get(0, 0).GetRe()) <= Real(3, 1e-3f) && abs(res.Get(0, 0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(0, 1).GetRe() - Real(3, 1.3170f)) <= Real(3, 1e-3f) && abs(res.Get(0, 1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, functions_arth1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arth((0,0.5));");
    ASSERT_TRUE(abs(res.Get(0, 0).GetRe()) <= Real(3, 1e-3f) && abs(res.Get(0, 0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(0, 1).GetRe() - Real(3, 0.5493f)) <= Real(3, 1e-3f) && abs(res.Get(0, 1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, functions_arcth1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcth((2,3));");
    ASSERT_TRUE(abs(res.Get(0, 0).GetRe() - Real(3, 0.5493f)) <= Real(3, 1e-3f) && abs(res.Get(0, 0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(0, 1).GetRe() - Real(3, 0.3466f)) <= Real(3, 1e-3f) && abs(res.Get(0, 1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

//arsch is the inverse hyperbolic secant, ln((1+sqrt(1-z^2))/z): its real domain is 0 < z <= 1
TEST_F(CalcTestMatrixComplex, functions_arsch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arsch((1,0.5));");
    ASSERT_TRUE(abs(res.Get(0, 0).GetRe()) <= Real(3, 1e-3f) && abs(res.Get(0, 0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(0, 1).GetRe() - Real(3, 1.3170f)) <= Real(3, 1e-3f) && abs(res.Get(0, 1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixComplex, functions_arcsch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcsch((1,2));");
    ASSERT_TRUE(abs(res.Get(0, 0).GetRe() - Real(3, 0.8814f)) <= Real(3, 1e-3f) && abs(res.Get(0, 0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(0, 1).GetRe() - Real(3, 0.4812f)) <= Real(3, 1e-3f) && abs(res.Get(0, 1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

}
