/*
 * Yutovo Calculator
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include <gtest/gtest.h>
#include <clocale>
#include <condition_variable>
#include <cstdlib>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <thread>
#include "mock.h"

namespace yutovo_calc_test
{

using namespace yutovo_calculator;

TEST_F(CalcTestSymbolicReal, equation_quadratic1)
{
    Symbolic<Real> echo = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(pow(x,2)==4);");
    ASSERT_TRUE(echo.ToStdString(10) == "(x^2=4)") << echo.ToStdString(10);
    Symbolic<Real> res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "(2,-2)") << res.ToStdString(10);
}

TEST_F(CalcTestSymbolicReal, equation_linear1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(2*x==6);");
    Symbolic<Real> res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "3.") << res.ToStdString(10);
}

TEST_F(CalcTestSymbolicReal, equation_irrational1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(pow(x,2)==2);");
    Symbolic<Real> res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "(1.414213562373,-1.414213562373)") << res.ToStdString(10);
}

TEST_F(CalcTestSymbolicReal, equation_user_variable1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"a=2;");
    parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(a*x==4);");
    Symbolic<Real> res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "2.") << res.ToStdString(10);
}

TEST_F(CalcTestSymbolicReal, equation_rewrite1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(pow(x,2)==4);");
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(pow(x,2)==9);");
    Symbolic<Real> res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "(3,-3)") << res.ToStdString(10);
}

TEST_F(CalcTestSymbolicReal, equation_query_without1)
{
    Symbolic<Real> res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "x") << res.ToStdString(10);
}

TEST_F(CalcTestSymbolicReal, equation_query_above1)
{
    Symbolic<Real> res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"x;");
    parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(pow(x,2)==4);");
    ASSERT_TRUE(res.ToStdString(10) == "x") << res.ToStdString(10);
}

TEST_F(CalcTestSymbolicReal, equation_query_unknown_name1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(pow(x,2)==4);");
    Symbolic<Real> res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"z;");
    ASSERT_TRUE(res.ToStdString(10) == "z") << res.ToStdString(10);
}

TEST_F(CalcTestSymbolicReal, equation_remove1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(pow(x,2)==4);");
    parser.RemoveIdentifier(LogicalId{0, 0, 0, 0, 1}, U"");
    Symbolic<Real> res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "x") << res.ToStdString(10);
}

TEST_F(CalcTestSymbolicReal, equation_no_solutions1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(pow(x,2)==-4);");
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;"), MathException);
}

TEST_F(CalcTestSymbolicReal, equation_parametric1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(x+y==5);");
    Symbolic<Real> res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "5.-y") << res.ToStdString(10);
}

TEST_F(CalcTestSymbolicReal, system1)
{
    Symbolic<Real> echo = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((x+y==5),(x-y==1));");
    ASSERT_TRUE(echo.ToStdString(10) == "(x+y=5,x-y=1)") << echo.ToStdString(10);
    Symbolic<Real> res_x = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res_x.ToStdString(10) == "3.") << res_x.ToStdString(10);
    Symbolic<Real> res_y = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"y;");
    ASSERT_TRUE(res_y.ToStdString(10) == "2.") << res_y.ToStdString(10);
}

TEST_F(CalcTestSymbolicReal, system_rewrite1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((x+y==5),(x-y==1));");
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((x+y==7),(x-y==1));");
    Symbolic<Real> res_x = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res_x.ToStdString(10) == "4.") << res_x.ToStdString(10);
}

//Separate equation rows do not pile up into a system: a later row redefines the variable like an assignment
TEST_F(CalcTestSymbolicReal, system_separate_rows1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(x+y==5);");
    parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(x-y==1);");
    Symbolic<Real> res_x = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"x;");
    ASSERT_TRUE(res_x.ToStdString(10) == "1.+y") << res_x.ToStdString(10);
}

//A later equation redefines the variable: the query answers the latest statement only
TEST_F(CalcTestSymbolicReal, equation_redefine1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(pow(x,2)-2*x+1==0);");
    parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(pow(x,3)-2*pow(x,2)+x==0);");
    Symbolic<Real> res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "(0,1)") << res.ToStdString(10);
}

//A system redefines a variable defined by an earlier equation row, the query answers the system
TEST_F(CalcTestSymbolicReal, equation_redefine_system1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(x+(x)/(2)==(2)/(3));");
    parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((34*x+x==20),(pow(y,2)+(y)/(2)==(2)/(3)));");
    //the root 4/7 of the system comes as the numeric real value, like every real result
    Symbolic<Real> res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "0.571") << res.ToStdString(10);
}

//An inconsistent system of one variable has no roots, the real type fails the solve
TEST_F(CalcTestSymbolicReal, system_inconsistent1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((pow(x,2)+x==2),(pow(x,2)-x==-2));");
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;"), MathException);
}

//A system of equations with independent variables answers every variable by its own equations
TEST_F(CalcTestSymbolicReal, system_independent1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((pow(x,2)+x==2),(pow(y,2)-y==-2));");
    Symbolic<Real> res_x = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res_x.ToStdString(10) == "(1,-2)") << res_x.ToStdString(10);
    //the equation of y has no real roots, the real type fails the solve
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"y;"), MathException);
}

//The roots come as numeric real values: the equations are exactified before the solve, so the values
//carry the full precision, an integer root stays exact
TEST_F(CalcTestSymbolicReal, equation_fractional_roots1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((34*x+x==20),(pow(y,2)+(y)/(2)==(2)/(3)));");
    Symbolic<Real> res_x = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res_x.ToStdString(10) == "0.571") << res_x.ToStdString(10);
    Symbolic<Real> res_y = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"y;");
    ASSERT_TRUE(res_y.ToStdString(10) == "(0.60391256383,-1.10391256383)") << res_y.ToStdString(10);
}

TEST_F(CalcTestSymbolicReal, equation_comparison_value1)
{
    //a numeric equation is remembered like any other one, the statement echoes the equation itself
    Symbolic<Real> res = parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(5==5);");
    ASSERT_TRUE(res.ToStdString(10) == "(5=5)") << res.ToStdString(10);
    Symbolic<Real> res2 = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(5==6);");
    ASSERT_TRUE(res2.ToStdString(10) == "(5=6)") << res2.ToStdString(10);
}

}
