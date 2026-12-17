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

TEST_F(CalcTestSymbolicRational, equation_quadratic1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(pow(x,2)==4);");
    Symbolic<Rational> res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "(2,-2)") << res.ToStdString(10);
}

TEST_F(CalcTestSymbolicRational, equation_fractions1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(3*x==(1)/(2));");
    Symbolic<Rational> res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "1/6") << res.ToStdString(10);
}

TEST_F(CalcTestSymbolicRational, system1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((x+y==5),(x-y==1));");
    Symbolic<Rational> res_x = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res_x.ToStdString(10) == "3") << res_x.ToStdString(10);
    Symbolic<Rational> res_y = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"y;");
    ASSERT_TRUE(res_y.ToStdString(10) == "2") << res_y.ToStdString(10);
}

TEST_F(CalcTestSymbolicRational, equation_no_solutions1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(pow(x,2)==-4);");
    EXPECT_THROW(parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;"), MathException);
}

//A later equation redefines the variable: the query answers the latest statement only
TEST_F(CalcTestSymbolicRational, equation_redefine1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(pow(x,2)-2*x+1==0);");
    parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"(pow(x,3)-2*pow(x,2)+x==0);");
    Symbolic<Rational> res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "(0,1)") << res.ToStdString(10);
}

//A system redefines a variable defined by an earlier equation row, the query answers the system
TEST_F(CalcTestSymbolicRational, equation_redefine_system1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(x+(x)/(2)==(2)/(3));");
    parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"((34*x+x==20),(pow(y,2)+(y)/(2)==(2)/(3)));");
    Symbolic<Rational> res = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "4/7") << res.ToStdString(10);
}

//Fractional coefficients of the equations do not turn the roots into decimals: the equations are
//exactified before the solve
TEST_F(CalcTestSymbolicRational, equation_fractional_roots1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((34*x+x==20),(pow(y,2)+(y)/(2)==(2)/(3)));");
    Symbolic<Rational> res_x = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res_x.ToStdString(10) == "4/7") << res_x.ToStdString(10);
    Symbolic<Rational> res_y = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"y;");
    ASSERT_TRUE(res_y.ToStdString(10) == "(1/12*(√105-3),1/12*(-√105-3))") << res_y.ToStdString(10);
}

}
