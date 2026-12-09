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

TEST_F(CalcTestVectorRational, literals1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(1,2,3);");
    ASSERT_TRUE(res.ToString() == U"(1,2,3)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(1.5,2);");
    ASSERT_TRUE(res.ToString() == U"(3/2,2)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"((1),(2));");
    ASSERT_TRUE(res.ToString() == U"(1,2)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorRational, arithmetic1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(1/2,1/3)+(1/4,1/5);");
    ASSERT_TRUE(res.ToString() == U"(3/4,8/15)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"2*(1,2,3);");
    ASSERT_TRUE(res.ToString() == U"(2,4,6)") << res.ToStdString(3, 3);
}

//A division typed in the editor serializes with extra brackets around the operands: ((a,b))/(c)
TEST_F(CalcTestVectorRational, division_by_number_exact)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((6,8))/(2);");
    ASSERT_TRUE(res.ToString() == U"(3,4)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((1)/(2),(3)/(4))/(2);");
    ASSERT_TRUE(res.ToString() == U"(1/4,3/8)") << res.ToStdString(3, 3);
    parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"a=((3)/(4),(4)/(5));");
    res = parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"a/(2);");
    ASSERT_TRUE(res.ToString() == U"(3/8,2/5)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorRational, dot_exact)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"dot((1/2,1/3),(1/4,1/5));");
    ASSERT_TRUE(res.ToString() == U"(23/120)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(1,2,3)*(4,5,6);");
    ASSERT_TRUE(res.ToString() == U"(32)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorRational, cross_exact)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"cross((1,2,3),(4,5,6));");
    ASSERT_TRUE(res.ToString() == U"(-3,6,-3)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"cross((1/2,0,0),(0,1/3,0));");
    ASSERT_TRUE(res.ToString() == U"(0,0,1/6)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorRational, norm_exact)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"norm((3,4));");
    ASSERT_TRUE(res.ToString() == U"(5)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"norm((1,2,2));");
    ASSERT_TRUE(res.ToString() == U"(3)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"norm((3/10,4/10));");
    ASSERT_TRUE(res.ToString() == U"(1/2)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"abs((3,4));");
    ASSERT_TRUE(res.ToString() == U"(5)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorRational, norm_irrational)
{
    //the square root of 2 and of 5 is not rational, so the norm is not representable
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"norm((1,1));"), yutovo_calculator::MathException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"norm((1,2));"), yutovo_calculator::MathException);
}

TEST_F(CalcTestVectorRational, normalize_exact)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"normalize((3,4));");
    ASSERT_TRUE(res.ToString() == U"(3/5,4/5)") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"normalize((1,1));"), yutovo_calculator::MathException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"normalize((0,0));"), yutovo_calculator::MathException);
}

//The normalization of a vector with fractional elements: exact while the length stays rational
TEST_F(CalcTestVectorRational, normalize_fractional)
{
    //the length of (3/10,4/10) is 1/2, so the result is exact
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"normalize((3/10,4/10));");
    ASSERT_TRUE(res.ToString() == U"(3/5,4/5)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"normalize(((3)/(10),(4)/(10)));");
    ASSERT_TRUE(res.ToString() == U"(3/5,4/5)") << res.ToStdString(3, 3);
    //the length of (3/4,4/5) is sqrt(481)/20, which cannot stay rational
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"normalize(((3)/(4),(4)/(5)));"), yutovo_calculator::MathException);
    parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"a=((3)/(4),(4)/(5));");
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 5}, U"normalize(a);"), yutovo_calculator::MathException);
}

TEST_F(CalcTestVectorRational, sign_exact)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sign((3,4));");
    ASSERT_TRUE(res.ToString() == U"(3/5,4/5)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"sign((0,0));");
    ASSERT_TRUE(res.ToString() == U"(0,0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"sign(-(1)/(2));");
    ASSERT_TRUE(res.ToString() == U"(-1)") << res.ToStdString(3, 3);
}

//Angle is not registered for rational vectors: the arccosine is generally not rational
TEST_F(CalcTestVectorRational, angle_not_registered)
{
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"angle((1,0),(0,1));"), yutovo_calculator::SyntaxException);
}

//The power computes element-wise and stays exact; a fractional exponent has no exact rational power, like in the
//scalar rational parser
TEST_F(CalcTestVectorRational, functions_pow1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"pow((1/2,3/4),2);");
    ASSERT_TRUE(res.ToString() == U"(1/4,9/16)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"pow(2,(3,4));");
    ASSERT_TRUE(res.ToString() == U"(8,16)") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"pow(4,(1/2,2));"), yutovo_calculator::MathException);
}

//The minimum and the maximum are the extremal elements of the vector
TEST_F(CalcTestVectorRational, functions_min_max1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"min((3/2,1/2,2));");
    ASSERT_TRUE(res.ToString() == U"(1/2)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"max((3/2,1/2,2));");
    ASSERT_TRUE(res.ToString() == U"(2)") << res.ToStdString(3, 3);
}

//sqrt is not registered, like in the scalar rational parser: the square root of a rational value is generally not
//rational; exp is transcendent for the same reason
TEST_F(CalcTestVectorRational, functions_not_registered1)
{
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sqrt((4,9));"), yutovo_calculator::SyntaxException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"exp((1,2));"), yutovo_calculator::SyntaxException);
}

TEST_F(CalcTestVectorRational, size1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"size((4,5,6));");
    ASSERT_TRUE(res.ToString() == U"(3)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorRational, element_access1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"v=(1/2,2/3,3/4);");
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"v{1};");
    ASSERT_TRUE(res.ToString() == U"(2/3)") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"v{3};"), yutovo_calculator::SyntaxException);
}

//The vertical bar brackets mean the norm (the length) of a vector
TEST_F(CalcTestVectorRational, module1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"|(3,4)|;");
    ASSERT_TRUE(res.ToString() == U"(5)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"|(3/10,4/10)|;");
    ASSERT_TRUE(res.ToString() == U"(1/2)") << res.ToStdString(3, 3);
}

}
