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

TEST_F(CalcTestMatrixReal, literals1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((1,2),(3,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((1.E+0,2.E+0),(3.E+0,4.E+0))") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, literals2)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(1,2,3);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,2.E+0,3.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((1),(2),(3));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((1.E+0),(2.E+0),(3.E+0))") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, literals_scalar)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"5;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"0.25;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.25E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, literals_errors)
{
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((1,2),(3));"), yutovo_calculator::MathException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((1,2),3);"), yutovo_calculator::MathException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"();"), yutovo_calculator::MathException);
}

//Loops are impossible in the matrix parsers: the matrix comparison operators always throw IncorrectComparison
TEST_F(CalcTestMatrixReal, for1)
{
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"for(i=1,i<=3,i=i+1,(u=u+i));"), yutovo_calculator::MathException);
}

//if() is impossible in the matrix parsers: the condition comparison always throws
TEST_F(CalcTestMatrixReal, if1)
{
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"if(1<2, (((1,2))), (((3,4))));"), yutovo_calculator::MathException);
}

TEST_F(CalcTestMatrixReal, arithmetic1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((1,2),(3,4))+((10,20),(30,40));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((11.E+0,22.E+0),(33.E+0,44.E+0))") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((10,20),(30,40))-((1,2),(3,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((9.E+0,18.E+0),(27.E+0,36.E+0))") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, arithmetic2)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"2*((1,2),(3,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((2.E+0,4.E+0),(6.E+0,8.E+0))") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((1,2),(3,4))*2;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((2.E+0,4.E+0),(6.E+0,8.E+0))") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, arithmetic3)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((1,2),(3,4))*((5,6),(7,8));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((19.E+0,22.E+0),(43.E+0,50.E+0))") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((1,2),(3,4))*((1,0),(0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((1.E+0,2.E+0),(3.E+0,4.E+0))") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"((1,2))*((1,2));"), yutovo_calculator::MathException);
}

TEST_F(CalcTestMatrixReal, arithmetic4)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"-((1,2),(3,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((-1.E+0,-2.E+0),(-3.E+0,-4.E+0))") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((4,7),(2,6))/2;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((2.E+0,3.5E+0),(1.E+0,3.E+0))") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, det1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"det(((1,2),(3,4)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(-2.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, det2)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"det(((1,2,3),(4,5,6),(7,8,10)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(-3.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, det_singular)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"det(((1,2),(2,4)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, det_errors)
{
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"det(((1,2,3),(4,5,6)));"), yutovo_calculator::MathException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"det();"), yutovo_calculator::SyntaxException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"det(((1,2),(3,4)),((1,2),(3,4)));"), yutovo_calculator::SyntaxException);
}

TEST_F(CalcTestMatrixReal, det_precision)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((0.333333333333333333333333333333,0.666666666666666666666666666667));");
    ASSERT_TRUE(res.ToStdString(30, 30) == "(0.333333333333333333333333333333E+0,0.666666666666666666666666666667E+0)")
        << res.ToStdString(30, 30);
}

TEST_F(CalcTestMatrixReal, trace)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"trace(((1,2),(3,4)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"trace(((1,2,3),(4,5,6)));"), yutovo_calculator::MathException);
}

TEST_F(CalcTestMatrixReal, transpose)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"transpose(((1,2,3),(4,5,6)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((1.E+0,4.E+0),(2.E+0,5.E+0),(3.E+0,6.E+0))") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, identity_and_size)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"idn(3);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((1.E+0,0.E+0,0.E+0),(0.E+0,1.E+0,0.E+0),(0.E+0,0.E+0,1.E+0))") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"rows(((1,2,3),(4,5,6)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"cols(((1,2,3),(4,5,6)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"size(((1,2,3),(4,5,6)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,3.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, inverse1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"inverse(((2,0),(0,4)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((0.5E+0,0.E+0),(0.E+0,0.25E+0))") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, inverse2)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"inverse(((4,7),(2,6)))*((4,7),(2,6));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((1.E+0,0.E+0),(0.E+0,1.E+0))") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"inverse(((1,2),(2,4)));"), yutovo_calculator::MathException);
}

TEST_F(CalcTestMatrixReal, rref_and_rank)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"rref(((1,2),(2,4)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((1.E+0,2.E+0),(0.E+0,0.E+0))") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"rank(((1,2),(2,4)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"rank(idn(4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(4.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, linsolve1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"linsolve(((2,0),(0,4)),((2),(8)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((1.E+0),(2.E+0))") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"linsolve(((1,2),(2,4)),((1),(2)));"), yutovo_calculator::MathException);
}

TEST_F(CalcTestMatrixReal, variables1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"A=((1,2),(3,4));");
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"A*A;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((7.E+0,10.E+0),(15.E+0,22.E+0))") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"det(A*A);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(4.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, user_functions1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"f(x)=x*2;");
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((f(1),2),(3,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((2.E+0,2.E+0),(3.E+0,4.E+0))") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, element_access1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"A=((1,2),(3,4));");
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"A{0,1};");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"A{1+0,1*1};");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"2*A{0,0};");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, element_access2)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"A=((1,2),(3,4));");
    parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"i=1;");
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"A{i,i};");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(4.E+0)") << res.ToStdString(3, 3);
}

TEST_F(CalcTestMatrixReal, element_access_errors)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"A=((1,2),(3,4));");
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"A{2,0};"), yutovo_calculator::SyntaxException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"A{0,0.5};"), yutovo_calculator::SyntaxException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"A{0};"), yutovo_calculator::SyntaxException);
}

TEST_F(CalcTestMatrixReal, unknown_identifier)
{
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"det(B);"), yutovo_calculator::SyntaxException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"foo(((1,2),(3,4)));"), yutovo_calculator::SyntaxException);
}

TEST_F(CalcTestMatrixReal, threads_det)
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
                    Parser<Matrix<Real>> thread_parser(3, Language::English);
                    auto res = thread_parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"det(((1,2,3),(4,5,6),(7,8,10)));");
                    results[thread_index] = res.ToStdString(3, 3);
                }
            });
    }
    for (auto& thread : threads)
        thread.join();
    for (auto& result : results)
    {
        ASSERT_TRUE(result == "(-3.E+0)") << result;
    }
}

TEST_F(CalcTestMatrixReal, implicit_mul_div)
{
    parser.Parse(LogicalId{0, 0, 1}, U"A=((1,2),(3,4));");
    parser.Parse(LogicalId{0, 0, 2}, U"x=2;");
    parser.Parse(LogicalId{0, 0, 3}, U"y=4;");
    auto r = parser.Parse(LogicalId{0, 0, 4}, U"2A;");
    ASSERT_TRUE(r.ToStdString(3, 3) == "((2.E+0,4.E+0),(6.E+0,8.E+0))") << r.ToStdString(3, 3);
    r = parser.Parse(LogicalId{0, 0, 5}, U"2A{0,1};");
    ASSERT_TRUE(r.ToStdString(3, 3) == "(4.E+0)") << r.ToStdString(3, 3);
    r = parser.Parse(LogicalId{0, 0, 6}, U"(x)/(y)A;");
    ASSERT_TRUE(r.ToStdString(3, 3) == "((0.5E+0,1.E+0),(1.5E+0,2.E+0))") << r.ToStdString(3, 3);
    r = parser.Parse(LogicalId{0, 0, 7}, U"(1/2)A;");
    ASSERT_TRUE(r.ToStdString(3, 3) == "((0.5E+0,1.E+0),(1.5E+0,2.E+0))") << r.ToStdString(3, 3);
    r = parser.Parse(LogicalId{0, 0, 8}, U"2(A);");
    ASSERT_TRUE(r.ToStdString(3, 3) == "((2.E+0,4.E+0),(6.E+0,8.E+0))") << r.ToStdString(3, 3);
    r = parser.Parse(LogicalId{0, 0, 9}, U"2det(A);");
    ASSERT_TRUE(r.ToStdString(3, 3) == "(-4.E+0)") << r.ToStdString(3, 3);
    r = parser.Parse(LogicalId{0, 0, 10}, U"det(A)A;");
    ASSERT_TRUE(r.ToStdString(3, 3) == "((-2.E+0,-4.E+0),(-6.E+0,-8.E+0))") << r.ToStdString(3, 3);
}

//A vector is a matrix with a single row or a single column; both orientations are accepted
TEST_F(CalcTestMatrixReal, vectors_dot)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"dot((1,2,3),(4,5,6));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(32.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"dot(((1),(2)),((3),(4)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(11.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"dot((1,2),((3),(4)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(11.E+0)") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"dot((1,2),(1,2,3));"), yutovo_calculator::MathException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 5}, U"dot(((1,2),(3,4)),((1,2),(3,4)));"), yutovo_calculator::MathException);
}

TEST_F(CalcTestMatrixReal, vectors_cross)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"cross((1,0,0),(0,1,0));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((0.E+0),(0.E+0),(1.E+0))") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"cross((2,3,4),(5,6,7));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((-3.E+0),(6.E+0),(-3.E+0))") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"cross((1,2),(3,4));"), yutovo_calculator::MathException);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"cross(((1,2),(3,4)),(1,2));"), yutovo_calculator::MathException);
}

TEST_F(CalcTestMatrixReal, vectors_norm)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"norm((3,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"norm(((3),(4)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"norm((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.236E+0)") << res.ToStdString(3, 3);
    //a multi-row multi-column matrix is not a vector
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 4}, U"norm(((1,2),(3,4)));"), yutovo_calculator::MathException);
}

TEST_F(CalcTestMatrixReal, vectors_normalize)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"normalize((3,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.6E+0,0.8E+0)") << res.ToStdString(3, 3);
    //the orientation of the argument is preserved
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"normalize(((3),(4)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((0.6E+0),(0.8E+0))") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"normalize((0,0));"), yutovo_calculator::MathException);
}

TEST_F(CalcTestMatrixReal, vectors_angle)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"angle((1,0),(0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.571E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"angle(((1),(0)),((1),(1)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.785E+0)") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"angle((1,0),(0,0));"), yutovo_calculator::MathException);
}

//The matrix-vector product: a column vector is an n x 1 matrix
TEST_F(CalcTestMatrixReal, matrix_vector_product)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((1,2),(3,4))*((1),(2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((5.E+0),(11.E+0))") << res.ToStdString(3, 3);
    //transpose turns a row literal into a column
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((1,2),(3,4))*transpose((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((5.E+0),(11.E+0))") << res.ToStdString(3, 3);
    //the product of a row by a column is the dot product
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"(1,2,3)*((1),(2),(3));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(14.E+0)") << res.ToStdString(3, 3);
}

//The vertical bar brackets mean the determinant of a matrix
TEST_F(CalcTestMatrixReal, module1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"|((1,2),(3,4))|;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(-2.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"|((1,2,3),(4,5,6),(7,8,10))|;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(-3.E+0)") << res.ToStdString(3, 3);
    //the determinant of a non-square matrix is not defined
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"|((1,2,3),(4,5,6))|;"), yutovo_calculator::MathException);
}

//The logarithm with a base and ln compute element-wise now; unknown names in them still report the error
TEST_F(CalcTestMatrixReal, log_base1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"log:2,(8);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 1}, U"ln(8);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.079E+0)") << res.ToStdString(3, 3);
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"log:2,(x);"), yutovo_calculator::SyntaxException);
}

//The square root computes element-wise; a true two-row matrix keeps its shape through the pipeline
TEST_F(CalcTestMatrixReal, functions_sqrt1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sqrt((4,9));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,3.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"sqrt(((4,9),(16,25)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "((2.E+0,3.E+0),(4.E+0,5.E+0))") << res.ToStdString(3, 3);
}

//The exponent computes element-wise
TEST_F(CalcTestMatrixReal, functions_exp1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"exp((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.718E+0,7.389E+0)") << res.ToStdString(3, 3);
}

//The natural logarithm computes element-wise
TEST_F(CalcTestMatrixReal, functions_ln1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"ln((1,e));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.E+0)") << res.ToStdString(3, 3);
}

//The decimal logarithm computes element-wise
TEST_F(CalcTestMatrixReal, functions_lg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"lg((1,100));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,2.E+0)") << res.ToStdString(3, 3);
}

//The power computes element-wise; a single-value argument is broadcast to every element
TEST_F(CalcTestMatrixReal, functions_pow1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"pow((1,2),2);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"pow(2,(1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,4.E+0)") << res.ToStdString(3, 3);
    //differently shaped multi-element arguments have no element-wise meaning
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"pow(((1,2),(3,4)),(1,2,3));"), yutovo_calculator::MathException);
}

//The logarithm with a base computes element-wise
TEST_F(CalcTestMatrixReal, functions_log1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"log(2,(8,16));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0,4.E+0)") << res.ToStdString(3, 3);
}

//The root of a power computes element-wise
TEST_F(CalcTestMatrixReal, functions_root1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"root((8,27),3);");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,3.E+0)") << res.ToStdString(3, 3);
}

//The minimum and the maximum are the extremal elements of the whole matrix
TEST_F(CalcTestMatrixReal, functions_min_max1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"min(((3,1),(2,5)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"max(((3,1),(2,5)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(5.E+0)") << res.ToStdString(3, 3);
}

//The absolute value and the sign compute element-wise; the module bars keep meaning the determinant
TEST_F(CalcTestMatrixReal, functions_abs_sign1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"abs(((-3,4)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.E+0,4.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"sign(((-4,9)));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(-1.E+0,1.E+0)") << res.ToStdString(3, 3);
}

//The integer and the fractional part compute element-wise
TEST_F(CalcTestMatrixReal, functions_integer_fract1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"integer((1.5,2.7));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,2.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"fract((1.5,2.25));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.5E+0,0.25E+0)") << res.ToStdString(3, 3);
}

//The ceiling and the floor compute element-wise
TEST_F(CalcTestMatrixReal, functions_ceil_floor1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"ceil((1.2,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.E+0,2.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"floor((1.8,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,2.E+0)") << res.ToStdString(3, 3);
}

//The rounding and the truncation compute element-wise
TEST_F(CalcTestMatrixReal, functions_round_trunc1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"round((1.4,2.6));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,3.E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"trunc((1.9,-2.1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,-2.E+0)") << res.ToStdString(3, 3);
}

//The measure conversion functions assume the plain argument carries the target measure, like in the scalar real parser
TEST_F(CalcTestMatrixReal, functions_measure1)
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
TEST_F(CalcTestMatrixReal, functions_pi1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"2pi;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(6.283E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(1)/(2)pi;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.571E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"π;");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(3.142E+0)") << res.ToStdString(3, 3);
}

//The arc minute and arc second variables are fractions of a degree: 1' = 1/60, 1'' = 1/3600
TEST_F(CalcTestMatrixReal, functions_arc_minutes1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(1',2');");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.0167E+0,0.0333E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(1'',2'');");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(2.778E-4,5.556E-4)") << res.ToStdString(3, 3);
}

//The tangent and its international alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_tg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"tg((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.557E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"tan((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.557E+0)") << res.ToStdString(3, 3);
}

//The cotangent and its international alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_ctg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"ctg((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.642E+0,-0.458E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"cot((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.642E+0,-0.458E+0)") << res.ToStdString(3, 3);
}

//The secant computes element-wise
TEST_F(CalcTestMatrixReal, functions_sec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sec((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,1.851E+0)") << res.ToStdString(3, 3);
}

//The cosecant and its short alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_cosec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"cosec((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.188E+0,1.1E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"csc((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.188E+0,1.1E+0)") << res.ToStdString(3, 3);
}

//The arcsine computes element-wise
TEST_F(CalcTestMatrixReal, functions_arcsin1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcsin((0,0.5));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.524E+0)") << res.ToStdString(3, 3);
}

//The arccosine computes element-wise
TEST_F(CalcTestMatrixReal, functions_arccos1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arccos((0.5,0.25));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.047E+0,1.318E+0)") << res.ToStdString(3, 3);
}

//The arctangent and its international alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_arctg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arctg((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.785E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arctan((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.785E+0)") << res.ToStdString(3, 3);
}

//The arccotangent and its international alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_arcctg1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcctg((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.785E+0,0.464E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arccot((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.785E+0,0.464E+0)") << res.ToStdString(3, 3);
}

//The arcsecant computes element-wise
TEST_F(CalcTestMatrixReal, functions_arcsec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcsec((2,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.047E+0,1.318E+0)") << res.ToStdString(3, 3);
}

//The arccosecant and its short alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_arccosec1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arccosec((2,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.524E+0,0.253E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arccsc((2,4));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.524E+0,0.253E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic sine and its international alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_sh1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sh((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.175E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"sinh((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.175E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic cosine and its international alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_ch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"ch((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,1.543E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"cosh((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,1.543E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic tangent and its international alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_th1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"th((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.762E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"tanh((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.762E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic cotangent and its international alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_cth1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"cth((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.313E+0,1.037E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"coth((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.313E+0,1.037E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic secant and its international alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_sch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"sch((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,0.648E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"sech((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(1.E+0,0.648E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic cosecant and its international alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_csch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"csch((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.851E+0,0.276E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"cosech((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.851E+0,0.276E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic arcsine and its international alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_arsh1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arsh((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.881E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arsinh((0,1));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.881E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic arccosine and its international alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_arch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arch((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.317E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arcosh((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.317E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic arctangent and its international alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_arth1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arth((0,0.5));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.549E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"artanh((0,0.5));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,0.549E+0)") << res.ToStdString(3, 3);
}

//The hyperbolic arccotangent and its international alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_arcth1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcth((2,3));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.549E+0,0.347E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arcoth((2,3));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.549E+0,0.347E+0)") << res.ToStdString(3, 3);
}

//The inverse hyperbolic secant and its alias compute element-wise; the real domain is 0 < x <= 1, arcosh(1/x)
TEST_F(CalcTestMatrixReal, functions_arsch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arsch((1,0.5));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.317E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arsech((1,0.5));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.E+0,1.317E+0)") << res.ToStdString(3, 3);
}

//The inverse hyperbolic cosecant and its alias compute element-wise
TEST_F(CalcTestMatrixReal, functions_arcsch1)
{
    auto res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"arcsch((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.881E+0,0.481E+0)") << res.ToStdString(3, 3);
    res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"arcosech((1,2));");
    ASSERT_TRUE(res.ToStdString(3, 3) == "(0.881E+0,0.481E+0)") << res.ToStdString(3, 3);
}

}
