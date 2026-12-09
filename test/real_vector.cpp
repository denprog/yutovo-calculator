/*
 * Yutovo Calculator
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include "mock.h"
#include <thread>

namespace yutovo_calc_test
{

using namespace yutovo_calculator;
using namespace std::chrono_literals;

TEST_F(CalcTestVectorReal, literals1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(1,2,3);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,2.E+0,3.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((1),(2),(3));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,2.E+0,3.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"((1),(2),(3));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,2.E+0,3.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorReal, literals_scalar)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"5;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"0.25;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.25E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorReal, literals_errors)
{
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"();"), yutovo_calculator::MathException);
    //a nested group with several elements is a matrix shape, not a vector literal
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((1,2),(3));"), yutovo_calculator::MathException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"((1,2),(3,4));"), yutovo_calculator::MathException);
}

//Loops are impossible in the vector parsers: the vector comparison operators always throw IncorrectComparison
TEST_F(CalcTestVectorReal, for1)
{
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"for(i=1,i<=3,i=i+1,(u=u+i));"), yutovo_calculator::MathException);
}

//if() is impossible in the vector parsers for the same reason: the condition comparison always throws
TEST_F(CalcTestVectorReal, if1)
{
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"if(1<2, ((1,2)), ((3,4)));"), yutovo_calculator::MathException);
}

TEST_F(CalcTestVectorReal, arithmetic1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(1,2)+(10,20);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(11.E+0,22.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(10,20)-(1,2);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(9.E+0,18.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorReal, arithmetic2)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"2*(1,2,3);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,4.E+0,6.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(1,2,3)*2;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,4.E+0,6.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"(1,2,3)/2;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.5E+0,1.E+0,1.5E+0)") << res.ToStdString(3, 3);
}

//A division typed in the editor serializes with extra brackets around the operands: ((a,b))/(c)
TEST_F(CalcTestVectorReal, division_by_number1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((6,8))/(2);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0,4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((6),(8))/(2);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0,4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"((6,8))/((2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0,4.E+0)") << res.ToStdString(3, 3);
    //a vector divided by a multi-element vector has no meaning
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"((6,8))/(2,4);"), yutovo_calculator::MathException);
}

TEST_F(CalcTestVectorReal, arithmetic3)
{
    //the product of two multi-element vectors is the dot product
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(1,2,3)*(4,5,6);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(32.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"2*((1,2,3)*(4,5,6));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(64.E+0)") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"(1,2)*(1,2,3);"), yutovo_calculator::MathException);
}

TEST_F(CalcTestVectorReal, arithmetic4)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"-(1,2);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(-1.E+0,-2.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(1,2)+0;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,2.E+0)") << res.ToStdString(3, 3);
    //a scalar does not broadcast over a multi-element vector
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"5+(1,2);"), yutovo_calculator::MathException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"(1,2)/(3,4);"), yutovo_calculator::MathException);
}

TEST_F(CalcTestVectorReal, dot1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"dot((1,2,3),(4,5,6));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(32.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"dot(((1),(2)),((3),(4)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(11.E+0)") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"dot((1,2),(1,2,3));"), yutovo_calculator::MathException);
}

TEST_F(CalcTestVectorReal, cross1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"cross((1,0,0),(0,1,0));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.E+0,1.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"cross((2,3,4),(5,6,7));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(-3.E+0,6.E+0,-3.E+0)") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"cross((1,2),(3,4));"), yutovo_calculator::MathException);
}

TEST_F(CalcTestVectorReal, norm1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"norm((3,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"norm((1,2,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"abs((3,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"norm(5);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 5}, U"norm((2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorReal, norm_precision)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"norm((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.236E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorReal, normalize1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"normalize((3,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.6E+0,0.8E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"norm(normalize((3,4)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0)") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"normalize((0,0));"), yutovo_calculator::MathException);
}

//The normalization of a vector with fractional elements typed as divisions
TEST_F(CalcTestVectorReal, normalize_fractional)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"normalize(((3)/(4),(4)/(5)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.684E+0,0.73E+0)") << res.ToStdString(3, 3);
    //the elements divided by a variable vector keep the exact spelling of the definition
    parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"a=((3)/(4),(4)/(5));");
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"normalize(a);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.684E+0,0.73E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorReal, sign1)
{
    //the sign of a vector is the vector of length 1 in the same direction
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sign((3,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.6E+0,0.8E+0)") << res.ToStdString(3, 3);
    //the sign of a zero vector is a zero vector, unlike normalize
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"sign((0,0));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"sign(-5);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(-1.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorReal, angle1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"angle((1,0),(0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.571E+0)") << res.ToStdString(3, 3);
    //the angle between vectors carries the radian measure
    ASSERT_TRUE(res.GetAngleMeasure() == yutovo_calculator::AngleMeasure::Radian);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"angle((1,0),(1,0));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0)") << res.ToStdString(3, 3);
    ASSERT_TRUE(res.GetAngleMeasure() == yutovo_calculator::AngleMeasure::Radian);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"angle((1,1),(1,0));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.785E+0)") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"angle((1,0),(0,0));"), yutovo_calculator::MathException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 5}, U"angle((1,0),(1,0,0));"), yutovo_calculator::MathException);
}

TEST_F(CalcTestVectorReal, size1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"size((4,5,6));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"size(7);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorReal, element_access1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"v=(10,20,30);");
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"v{0};");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(10.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"v{2};");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(30.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"v{1+1};");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(30.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 5}, U"2*v{0};");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(20.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorReal, element_access2)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"v=(10,20,30);");
    parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"i=1;");
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"v{i};");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(20.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorReal, element_access_errors)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"v=(10,20,30);");
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"v{3};"), yutovo_calculator::SyntaxException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"v{-1};"), yutovo_calculator::SyntaxException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"v{0.5};"), yutovo_calculator::SyntaxException);
}

TEST_F(CalcTestVectorReal, variables1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"u=(1,2);");
    parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"w=(3,4);");
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"u+w;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(4.E+0,6.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"dot(u,w);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(11.E+0)") << res.ToStdString(3, 3);
    //implicit string multiplication
    res = parser.Parse(LogicalId{0, 0, 0, 0, 5}, U"2u;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,4.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorReal, user_functions1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"f(x)=x*2;");
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(f(1),f(2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,4.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestVectorReal, unknown_identifier)
{
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"dot(q,w);"), yutovo_calculator::SyntaxException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"foo((1,2));"), yutovo_calculator::SyntaxException);
}

TEST_F(CalcTestVectorReal, threads_dot)
{
    std::vector<std::string> results(8);
    std::vector<std::thread> threads;
    for (int thread_index = 0; thread_index < 8; ++thread_index)
    {
        threads.emplace_back(
            [&results, thread_index]()
            {
                for (int iteration = 0; iteration < 20; ++iteration)
                {
                    Parser<Vector<Real>> thread_parser(3, Language::English);
                    auto res = thread_parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"dot((1,2,3),(4,5,6))+norm((3,4));");
                    results[thread_index] = res.ToStdString(3, 3);
                }
            });
    }
    for (auto& thread : threads)
        thread.join();
    for (auto& result : results)
    {
        ASSERT_TRUE(result == "(37.E+0)") << result;
    }
}

//The vertical bar brackets mean the norm (the length) of a vector
TEST_F(CalcTestVectorReal, module1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"|(3,4)|;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"|(1,2,2)|;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"|5|;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
}

//The logarithm with a base computes element-wise; unknown names in it still report the error instead of an empty result
TEST_F(CalcTestVectorReal, log_base1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"log:2,(8);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0)") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"log:2,(x);"), yutovo_calculator::SyntaxException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"log:a,(x);"), yutovo_calculator::SyntaxException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"log:a,(2);"), yutovo_calculator::SyntaxException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 5}, U"ln(x);"), yutovo_calculator::SyntaxException);
}

//The user's case: the scalar functions of the element type are available inside literal elements
TEST_F(CalcTestVectorReal, functions_in_literals1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"a=(1,0);");
    parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"b=(1,sqrt(3));");
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"angle(a,b);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.047E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"(sin(pi/2),cos(0));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,1.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 5}, U"(exp(1),ln(1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.718E+0,0.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 6}, U"2*pi;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(6.283E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 7}, U"e;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.718E+0)") << res.ToStdString(3, 3);
    //a single-argument log is the natural logarithm in the non-Russian locales, like in the scalar real parser
    res = parser.Parse(LogicalId{0, 0, 0, 0, 8}, U"log((1,e));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.E+0)") << res.ToStdString(3, 3);
}

//The square root computes element-wise
TEST_F(CalcTestVectorReal, functions_sqrt1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sqrt((4,9));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,3.E+0)") << res.ToStdString(3, 3);
}

//The exponent computes element-wise
TEST_F(CalcTestVectorReal, functions_exp1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"exp((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.718E+0,7.389E+0)") << res.ToStdString(3, 3);
}

//The natural logarithm computes element-wise
TEST_F(CalcTestVectorReal, functions_ln1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"ln((1,e));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.E+0)") << res.ToStdString(3, 3);
}

//The decimal logarithm computes element-wise
TEST_F(CalcTestVectorReal, functions_lg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"lg((1,100));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,2.E+0)") << res.ToStdString(3, 3);
}

//The power computes element-wise; a single-value argument is broadcast to every element
TEST_F(CalcTestVectorReal, functions_pow1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"pow((1,2),2);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"pow(2,(1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,4.E+0)") << res.ToStdString(3, 3);
    //differently sized multi-element arguments have no element-wise meaning
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"pow((1,2),(3,4,5));"), yutovo_calculator::MathException);
}

//The logarithm with a base computes element-wise
TEST_F(CalcTestVectorReal, functions_log1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"log(2,(8,16));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0,4.E+0)") << res.ToStdString(3, 3);
}

//The root of a power computes element-wise
TEST_F(CalcTestVectorReal, functions_root1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"root((8,27),3);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,3.E+0)") << res.ToStdString(3, 3);
}

//The minimum and the maximum are the extremal elements of the vector
TEST_F(CalcTestVectorReal, functions_min_max1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"min((3,1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"max((3,1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0)") << res.ToStdString(3, 3);
}

//The integer and the fractional part compute element-wise
TEST_F(CalcTestVectorReal, functions_integer_fract1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"integer((1.5,2.7));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,2.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"fract((1.5,2.25));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.5E+0,0.25E+0)") << res.ToStdString(3, 3);
}

//The ceiling and the floor compute element-wise
TEST_F(CalcTestVectorReal, functions_ceil_floor1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"ceil((1.2,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,2.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"floor((1.8,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,2.E+0)") << res.ToStdString(3, 3);
}

//The rounding and the truncation compute element-wise
TEST_F(CalcTestVectorReal, functions_round_trunc1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"round((1.4,2.6));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,3.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"trunc((1.9,-2.1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,-2.E+0)") << res.ToStdString(3, 3);
}

//The trigonometric functions convert the argument's angle measure as a whole and the result carries the result measure
TEST_F(CalcTestVectorReal, functions_angle_measure1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sin((30,90));", AngleMeasure::Degree, AngleMeasure::Radian);
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.5E+0,1.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arcsin((0.5,1));", AngleMeasure::Radian, AngleMeasure::Degree);
    ASSERT_TRUE(res.ToStdString(3, 3) == "(30.E+0,90.E+0)") << res.ToStdString(3, 3);
    ASSERT_TRUE(res.GetAngleMeasure() == yutovo_calculator::AngleMeasure::Degree);
}

//The measure conversion functions assume the plain argument carries the target measure, like in the scalar real parser
TEST_F(CalcTestVectorReal, functions_measure1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"rad((1,2));", AngleMeasure::Radian, AngleMeasure::Degree);
    ASSERT_TRUE(res.ToStdString(3, 3) == "(57.296E+0,114.592E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"deg((180,90));", AngleMeasure::Degree, AngleMeasure::Radian);
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.142E+0,1.571E+0)") << res.ToStdString(3, 3);
    //minute and second divide the degree value by 60 and 3600: pi radians is 180 degrees, so 3 and 0.05
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"minute((pi,2*pi));", AngleMeasure::Radian, AngleMeasure::Degree);
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0,6.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"second((pi,2*pi));", AngleMeasure::Radian, AngleMeasure::Degree);
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.05E+0,0.1E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 5}, U"grad((pi,2*pi));", AngleMeasure::Radian, AngleMeasure::Grad);
    ASSERT_TRUE(res.ToStdString(3, 3) == "(200.E+0,400.E+0)") << res.ToStdString(3, 3);
}

//The pi constant resolves through the implicit multiplication forms as well
TEST_F(CalcTestVectorReal, functions_pi1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"2pi;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(6.283E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(1)/(2)pi;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.571E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"π;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.142E+0)") << res.ToStdString(3, 3);
}

//The arc minute and arc second variables are fractions of a degree: 1' = 1/60, 1'' = 1/3600
TEST_F(CalcTestVectorReal, functions_arc_minutes1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(1',2');");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.0167E+0,0.0333E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(1'',2'');");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.778E-4,5.556E-4)") << res.ToStdString(3, 3);
}

//The tangent and its international alias compute element-wise
TEST_F(CalcTestVectorReal, functions_tg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"tg((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.557E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"tan((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.557E+0)") << res.ToStdString(3, 3);
}

//The cotangent and its international alias compute element-wise
TEST_F(CalcTestVectorReal, functions_ctg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"ctg((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.642E+0,-0.458E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"cot((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.642E+0,-0.458E+0)") << res.ToStdString(3, 3);
}

//The secant computes element-wise
TEST_F(CalcTestVectorReal, functions_sec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sec((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,1.851E+0)") << res.ToStdString(3, 3);
}

//The cosecant and its short alias compute element-wise
TEST_F(CalcTestVectorReal, functions_cosec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"cosec((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.188E+0,1.1E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"csc((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.188E+0,1.1E+0)") << res.ToStdString(3, 3);
}

//The arcsine computes element-wise
TEST_F(CalcTestVectorReal, functions_arcsin1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcsin((0,0.5));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.524E+0)") << res.ToStdString(3, 3);
}

//The arccosine computes element-wise
TEST_F(CalcTestVectorReal, functions_arccos1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arccos((0.5,0.25));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.047E+0,1.318E+0)") << res.ToStdString(3, 3);
}

//The arctangent and its international alias compute element-wise
TEST_F(CalcTestVectorReal, functions_arctg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arctg((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.785E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arctan((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.785E+0)") << res.ToStdString(3, 3);
}

//The arccotangent and its international alias compute element-wise
TEST_F(CalcTestVectorReal, functions_arcctg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcctg((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.785E+0,0.464E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arccot((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.785E+0,0.464E+0)") << res.ToStdString(3, 3);
}

//The arcsecant computes element-wise
TEST_F(CalcTestVectorReal, functions_arcsec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcsec((2,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.047E+0,1.318E+0)") << res.ToStdString(3, 3);
}

//The arccosecant and its short alias compute element-wise
TEST_F(CalcTestVectorReal, functions_arccosec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arccosec((2,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.524E+0,0.253E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arccsc((2,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.524E+0,0.253E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic sine and its international alias compute element-wise
TEST_F(CalcTestVectorReal, functions_sh1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sh((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.175E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"sinh((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.175E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic cosine and its international alias compute element-wise
TEST_F(CalcTestVectorReal, functions_ch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"ch((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,1.543E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"cosh((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,1.543E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic tangent and its international alias compute element-wise
TEST_F(CalcTestVectorReal, functions_th1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"th((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.762E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"tanh((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.762E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic cotangent and its international alias compute element-wise
TEST_F(CalcTestVectorReal, functions_cth1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"cth((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.313E+0,1.037E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"coth((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.313E+0,1.037E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic secant and its international alias compute element-wise
TEST_F(CalcTestVectorReal, functions_sch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sch((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,0.648E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"sech((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,0.648E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic cosecant and its international alias compute element-wise
TEST_F(CalcTestVectorReal, functions_csch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"csch((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.851E+0,0.276E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"cosech((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.851E+0,0.276E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic arcsine and its international alias compute element-wise
TEST_F(CalcTestVectorReal, functions_arsh1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arsh((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.881E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arsinh((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.881E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic arccosine and its international alias compute element-wise
TEST_F(CalcTestVectorReal, functions_arch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arch((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.317E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arcosh((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.317E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic arctangent and its international alias compute element-wise
TEST_F(CalcTestVectorReal, functions_arth1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arth((0,0.5));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.549E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"artanh((0,0.5));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.549E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic arccotangent and its international alias compute element-wise
TEST_F(CalcTestVectorReal, functions_arcth1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcth((2,3));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.549E+0,0.347E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arcoth((2,3));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.549E+0,0.347E+0)") << res.ToStdString(3, 3);
}

//The inverse hyperbolic secant and its alias compute element-wise; the real domain is 0 < x <= 1, arcosh(1/x)
TEST_F(CalcTestVectorReal, functions_arsch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arsch((1,0.5));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.317E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arsech((1,0.5));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.317E+0)") << res.ToStdString(3, 3);
}

//The inverse hyperbolic cosecant and its alias compute element-wise
TEST_F(CalcTestVectorReal, functions_arcsch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcsch((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.881E+0,0.481E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arcosech((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.881E+0,0.481E+0)") << res.ToStdString(3, 3);
}

}
