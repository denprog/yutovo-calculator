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

TEST_F(CalcTestSymbolicComplex, equation_complex_roots1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(pow(x,2)==-4);");
    Symbolic<Complex> res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "(-2*i,2*i)") << res.ToStdString(10);
}

TEST_F(CalcTestSymbolicComplex, equation_quadratic1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"(pow(x,2)==4);");
    Symbolic<Complex> res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "(2,-2)") << res.ToStdString(10);
}

TEST_F(CalcTestSymbolicComplex, system1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((x+y==5),(x-y==1));");
    Symbolic<Complex> res_x = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res_x.ToStdString(10) == "3") << res_x.ToStdString(10);
    Symbolic<Complex> res_y = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"y;");
    ASSERT_TRUE(res_y.ToStdString(10) == "2") << res_y.ToStdString(10);
}

TEST_F(CalcTestSymbolicComplex, equation_empty_solution1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((1)/(x)==0);");
    Symbolic<Complex> res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "()") << res.ToStdString(10);
}

//An inconsistent system of one variable has no roots over the complex numbers either,
//the complex type answers with the empty set
TEST_F(CalcTestSymbolicComplex, system_inconsistent1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((pow(x,2)+x==2),(pow(x,2)-x==-2));");
    Symbolic<Complex> res = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res.ToStdString(10) == "()") << res.ToStdString(10);
}

//A system of equations with independent variables answers every variable by its own equations
TEST_F(CalcTestSymbolicComplex, system_independent1)
{
    parser.Parse(LogicalId{0, 0, 0, 0, 1}, U"((pow(x,2)+x==2),(pow(y,2)-y==-2));");
    Symbolic<Complex> res_x = parser.Parse(LogicalId{0, 0, 0, 0, 2}, U"x;");
    ASSERT_TRUE(res_x.ToStdString(10) == "(1,-2)") << res_x.ToStdString(10);
    Symbolic<Complex> res_y = parser.Parse(LogicalId{0, 0, 0, 0, 3}, U"y;");
    ASSERT_TRUE(res_y.ToStdString(10) == "(1/2*(i*√7+1),1/2*((-i)*√7+1))") << res_y.ToStdString(10);
}

}
