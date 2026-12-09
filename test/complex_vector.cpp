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

TEST_F(CalcTestVectorComplex, literals1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(1,2);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,2.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(1+i,2);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0+i*1.E+0,2.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, imaginary_unit)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"i;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(i*1.E+0)") << res.ToStdString(3, 3);
    //implicit string multiplication 2i
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"2i;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(i*2.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, arithmetic1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(1+i,2-i)+(1-i,2+i);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"2*(1+i,1);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0+i*2.E+0,2.E+0)") << res.ToStdString(3, 3);
}

//A division typed in the editor serializes with extra brackets around the operands: ((a,b))/(c)
TEST_F(CalcTestVectorComplex, division_by_number_complex)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((6,8*i))/(2);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0,i*4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((1+i,1-i))/(2);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.5E+0+i*0.5E+0,0.5E+0+i*-0.5E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, dot_complex)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"dot((1+i,1-i),(1-i,1+i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"dot((i,0),(i,0));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(-1.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, cross_complex)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"cross((i,0,0),(0,i,0));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.E+0,-1.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, norm_complex)
{
    //the norm of a complex vector is the square root of the sum of the squared modules
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"norm((3,4*i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"norm((1+i,1-i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"abs((3,4*i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, normalize_complex)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"normalize((3,4*i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.6E+0,i*0.8E+0)") << res.ToStdString(3, 3);
}

//The normalization of a vector with fractional elements: the length goes through the real square root
TEST_F(CalcTestVectorComplex, normalize_fractional_complex)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"normalize(((3)/(4),(4)/(5)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.684E+0,0.73E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, sign_complex)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sign((3,4*i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.6E+0,i*0.8E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"sign((3+4*i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.6E+0+i*0.8E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"sign((0,0));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, angle1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"angle((1,0),(0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.571E+0)") << res.ToStdString(3, 3);
    //the angle between vectors carries the radian measure
    ASSERT_TRUE(res.GetAngleMeasure() == yutovo_calculator::AngleMeasure::Radian);
    //the complex arccos of an exact 1 carries the engine's numeric noise, like arccos(1) itself
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"angle((1,0),(1,0));");
    ASSERT_TRUE(abs(res.GetScalar().GetRe()) <= Real(3, 1e-15f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, size1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"size((4*i,5,6));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, element_access1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"v=(1+i,2,3*i);");
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"v{0};");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0+i*1.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"v{2};");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(i*3.E+0)") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"v{3};"), yutovo_calculator::SyntaxException);
}

//The vertical bar brackets mean the norm (the length) of a vector
TEST_F(CalcTestVectorComplex, module1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"|(3,4i)|;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"|(1+i,1-i)|;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0)") << res.ToStdString(3, 3);
}

//The square root computes element-wise and is available inside literal elements
TEST_F(CalcTestVectorComplex, functions_sqrt1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sqrt((4,9));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,3.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(1,sqrt(3));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,1.732E+0)") << res.ToStdString(3, 3);
}

//The real and the imaginary part compute element-wise
TEST_F(CalcTestVectorComplex, functions_re_im1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"re((1+i,2-i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,2.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"im((1+i,2-i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,-1.E+0)") << res.ToStdString(3, 3);
}

//The sine computes element-wise and converts the argument's angle measure as a whole
TEST_F(CalcTestVectorComplex, functions_sin1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sin((0,pi/2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"sin((30,90));", AngleMeasure::Degree, AngleMeasure::Radian);
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.5E+0,1.E+0)") << res.ToStdString(3, 3);
}

//The power computes element-wise; the complex power of exact values carries the engine's numeric noise in the real
//part, like the scalar complex pow
TEST_F(CalcTestVectorComplex, functions_pow1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"pow((1+i,1-i),2);");
    ASSERT_TRUE(abs(res.Get(0).GetRe()) <= Real(3, 1e-15f) && abs(res.Get(1).GetRe()) <= Real(3, 1e-15f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(0).GetIm() - Real(3, 2.0f)) <= Real(3, 1e-15f) &&
        abs(res.Get(1).GetIm() + Real(3, 2.0f)) <= Real(3, 1e-15f)) << res.ToStdString(3, 3);
}

//The minimum and the maximum are the extremal elements; complex elements compare with the canonical ordering, the
//real part first, like the scalar complex min/max
TEST_F(CalcTestVectorComplex, functions_min_max1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"min((3,4*i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(i*4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"max((3,4*i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0)") << res.ToStdString(3, 3);
}

//The pi and e constants resolve through the implicit multiplication forms as well
TEST_F(CalcTestVectorComplex, functions_constants1)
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

//The exponent computes element-wise
TEST_F(CalcTestVectorComplex, functions_exp1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"exp((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,2.718E+0)") << res.ToStdString(3, 3);
}

//The natural logarithm computes element-wise
TEST_F(CalcTestVectorComplex, functions_ln1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"ln((1,e));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.E+0)") << res.ToStdString(3, 3);
}

//The decimal logarithm computes element-wise
TEST_F(CalcTestVectorComplex, functions_lg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"lg((1,100));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,2.E+0)") << res.ToStdString(3, 3);
}

//The measure conversion functions assume the plain argument carries the target measure, like in the scalar complex parser
TEST_F(CalcTestVectorComplex, functions_measure1)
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
TEST_F(CalcTestVectorComplex, functions_cos1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"cos((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,0.54E+0)") << res.ToStdString(3, 3);
}

//The tangent computes element-wise
TEST_F(CalcTestVectorComplex, functions_tg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"tg((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.557E+0)") << res.ToStdString(3, 3);
}

//The cotangent computes element-wise
TEST_F(CalcTestVectorComplex, functions_ctg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"ctg((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.642E+0,-0.458E+0)") << res.ToStdString(3, 3);
}

//The secant computes element-wise
TEST_F(CalcTestVectorComplex, functions_sec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sec((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,1.851E+0)") << res.ToStdString(3, 3);
}

//The cosecant computes element-wise
TEST_F(CalcTestVectorComplex, functions_cosec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"cosec((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.188E+0,1.1E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic sine computes element-wise
TEST_F(CalcTestVectorComplex, functions_sh1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sh((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.175E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic cosine computes element-wise
TEST_F(CalcTestVectorComplex, functions_ch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"ch((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,1.543E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic tangent computes element-wise
TEST_F(CalcTestVectorComplex, functions_th1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"th((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.762E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic cotangent computes element-wise
TEST_F(CalcTestVectorComplex, functions_cth1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"cth((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.313E+0,1.037E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic secant computes element-wise
TEST_F(CalcTestVectorComplex, functions_sch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sch((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,0.648E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic cosecant computes element-wise
TEST_F(CalcTestVectorComplex, functions_csch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"csch((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.851E+0,0.276E+0)") << res.ToStdString(3, 3);
}

//The module and the argument compute element-wise
TEST_F(CalcTestVectorComplex, functions_mod_arg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"mod((3,4*i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0,4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arg((1,i));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.571E+0)") << res.ToStdString(3, 3);
}

//The logarithm computes element-wise; a single-argument log is the natural logarithm in the non-Russian locales
TEST_F(CalcTestVectorComplex, functions_log1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"log(2,(8,16));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0,4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"log((1,e));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.E+0)") << res.ToStdString(3, 3);
}

//The root of a power computes element-wise
TEST_F(CalcTestVectorComplex, functions_root1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"root((8,27),3);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,3.E+0)") << res.ToStdString(3, 3);
}

//The inverse functions of the complex element type leave microscopic imaginary noise on real arguments and are
//compared with a tolerance, like the complex angle itself
TEST_F(CalcTestVectorComplex, functions_arcsin1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcsin((0,0.5));");
    ASSERT_TRUE(abs(res.Get(0).GetRe()) <= Real(3, 1e-3f) && abs(res.Get(0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(1).GetRe() - Real(3, 0.5236f)) <= Real(3, 1e-3f) && abs(res.Get(1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, functions_arccos1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arccos((0.5,0.25));");
    ASSERT_TRUE(abs(res.Get(0).GetRe() - Real(3, 1.0472f)) <= Real(3, 1e-3f) && abs(res.Get(0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(1).GetRe() - Real(3, 1.3181f)) <= Real(3, 1e-3f) && abs(res.Get(1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, functions_arctg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arctg((0,1));");
    ASSERT_TRUE(abs(res.Get(0).GetRe()) <= Real(3, 1e-3f) && abs(res.Get(0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(1).GetRe() - Real(3, 0.7854f)) <= Real(3, 1e-3f) && abs(res.Get(1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, functions_arcctg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcctg((1,2));");
    ASSERT_TRUE(abs(res.Get(0).GetRe() - Real(3, 0.7854f)) <= Real(3, 1e-3f) && abs(res.Get(0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(1).GetRe() - Real(3, 0.4636f)) <= Real(3, 1e-3f) && abs(res.Get(1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, functions_arcsec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcsec((2,4));");
    ASSERT_TRUE(abs(res.Get(0).GetRe() - Real(3, 1.0472f)) <= Real(3, 1e-3f) && abs(res.Get(0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(1).GetRe() - Real(3, 1.3181f)) <= Real(3, 1e-3f) && abs(res.Get(1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, functions_arccosec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arccosec((2,4));");
    ASSERT_TRUE(abs(res.Get(0).GetRe() - Real(3, 0.5236f)) <= Real(3, 1e-3f) && abs(res.Get(0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(1).GetRe() - Real(3, 0.2527f)) <= Real(3, 1e-3f) && abs(res.Get(1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, functions_arsh1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arsh((0,1));");
    ASSERT_TRUE(abs(res.Get(0).GetRe()) <= Real(3, 1e-3f) && abs(res.Get(0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(1).GetRe() - Real(3, 0.8814f)) <= Real(3, 1e-3f) && abs(res.Get(1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, functions_arch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arch((1,2));");
    ASSERT_TRUE(abs(res.Get(0).GetRe()) <= Real(3, 1e-3f) && abs(res.Get(0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(1).GetRe() - Real(3, 1.3170f)) <= Real(3, 1e-3f) && abs(res.Get(1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, functions_arth1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arth((0,0.5));");
    ASSERT_TRUE(abs(res.Get(0).GetRe()) <= Real(3, 1e-3f) && abs(res.Get(0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(1).GetRe() - Real(3, 0.5493f)) <= Real(3, 1e-3f) && abs(res.Get(1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, functions_arcth1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcth((2,3));");
    ASSERT_TRUE(abs(res.Get(0).GetRe() - Real(3, 0.5493f)) <= Real(3, 1e-3f) && abs(res.Get(0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(1).GetRe() - Real(3, 0.3466f)) <= Real(3, 1e-3f) && abs(res.Get(1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

//arsch is the inverse hyperbolic secant, ln((1+sqrt(1-z^2))/z): its real domain is 0 < z <= 1
TEST_F(CalcTestVectorComplex, functions_arsch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arsch((1,0.5));");
    ASSERT_TRUE(abs(res.Get(0).GetRe()) <= Real(3, 1e-3f) && abs(res.Get(0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(1).GetRe() - Real(3, 1.3170f)) <= Real(3, 1e-3f) && abs(res.Get(1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorComplex, functions_arcsch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcsch((1,2));");
    ASSERT_TRUE(abs(res.Get(0).GetRe() - Real(3, 0.8814f)) <= Real(3, 1e-3f) && abs(res.Get(0).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
    ASSERT_TRUE(abs(res.Get(1).GetRe() - Real(3, 0.4812f)) <= Real(3, 1e-3f) && abs(res.Get(1).GetIm()) <= Real(3, 1e-12f)) << res.ToStdString(3, 3);
}

}
