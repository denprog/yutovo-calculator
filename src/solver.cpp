/*
 * Yutovo Calculator
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include "stdafx.h"
#include "solver.h"

namespace yutovo_calculator
{

//Solver

template<>
Array<Real> Solver<Array<Real>>::operator()(LineGraphNode<Array<Real>> const& op) const
{
    Array<Real> res;
    Array<Real> x;
    if (!op.identifier.subscript.empty())
        throw SyntaxException(op.identifier.id, UnknownIdentifier, op.identifier.pos, op.identifier.name.length(), op.line);
    PushTempVariable(op.identifier.name, x);
    Array<Real> x_right, y_bottom, y_top, points_count;
    Array<Real> inc;
    Array<Real> start_pos, end_pos;
    Real nan;
    nan.SetNaN();

    try
    {
        x = (*this)(op.x_left);
        SetTempVariable(op.identifier.name, x);
        x_right = (*this)(op.x_right);
        y_bottom = (*this)(op.y_bottom);
        y_top = (*this)(op.y_top);
        points_count = (*this)(op.points_count);
    }
    catch (...)
    {
        PopTempVariables(1);
        throw;
    }

    if (points_count.Size() != 1)
        throw MathException(IncorrectOperation);

    long count = (long)(int)points_count[0];
    if (count < 2)
        count = 2;
    if (count > 10000)
        count = 10000;

    Array<Real> max_float(64, std::numeric_limits<float>::max());
    if (abs(x) > max_float || abs(x_right) > max_float)
        throw MathException(Overflow);

    if (x == x_right || y_bottom == y_top)
        throw MathException(IncorrectOperation);

    inc = (x_right - x) / Array<Real>(64, (int)count);
    
    //the first items are bounds of the graph
    res.Add(x);
    res.Add(x_right);
    res.Add(y_bottom);
    res.Add(y_top);

    auto get_next_point = 
        [&](Array<Real>& y)
        {
            try
            {
                y = (*this)(op.expression);
            }
            catch (TimeExceedException)
            {
                PopTempVariables(1);
                throw;
            }
            catch (BreakException)
            {
                PopTempVariables(1);
                throw;
            }
            catch (SyntaxException)
            {
                PopTempVariables(1);
                throw;
            }
            catch (...)
            {
                y.Clear();
                y.Add(nan);
            }
        };

    Array<Real> y_div = abs(y_bottom - y_top) / 20;
    Array<Real> y_eighth = abs(y_bottom - y_top) / 8;
    Array<Real> y_gap = abs(y_bottom - y_top) / 100;
    //the pole markers must sit beyond the frame on their own side: y_top * 10 / y_bottom * 10 land inside the frame when both bounds 
    //are positive or both negative
    Array<Real> y_out_top = y_top + (y_top - y_bottom) * 10;
    Array<Real> y_out_bottom = y_bottom - (y_top - y_bottom) * 10;
    Array<Real> y, _y;
    Array<Real> x_mid;
    Array<Real> x_quarter, y_quarter;
    Array<Real> y_zero(64, 0);
    Array<Real> y_prev(64, 0);

    auto is_increasing = 
        [&]()
        {
            int p = res.Size() - 1;
            while (p > 10)
            {
                const Array<Real>& r1 = res.Get(p);
                p -= 2;
                const Array<Real>& r2 = res.Get(p);
                if (r1.IsNaN() || r2.IsNaN() || r1 == r2)
                    continue;
                if (r1 > r2)
                    return true;
                return false;
            }
            return false;
        };

    std::function<void (const Array<Real>&, const Array<Real>&, const Array<Real>&, const Array<Real>&, int)> div_segment = 
        [&](const Array<Real>& x1, const Array<Real>& x2, const Array<Real>& y1, const Array<Real>& y2, int div_depth)
        {
            Array<Real> x_div = x1 + (x2 - x1) / 2;
            SetTempVariable(op.identifier.name, x_div);
            //a local value: the shared _y would be overwritten by the nested calls before this level emits
            Array<Real> y_mid;
            get_next_point(y_mid);

            if (div_depth > 0 && x_div != x1)
            {
                //refine a diverging half unless it is a monotone out-of-frame stretch: both values beyond the same bound and the midpoint 
                //probe of the half stays beyond it too; a wall of a pole hidden inside such a half crosses the visible area between the endpoints
                auto out_of_frame_half =
                    [&](const Array<Real>& x_a, const Array<Real>& y_a, const Array<Real>& x_b, const Array<Real>& y_b) -> bool
                    {
                        if (!(y_a < y_bottom && y_b < y_bottom) && !(y_a > y_top && y_b > y_top))
                            return false;
                        Array<Real> x_p = (x_a + x_b) / 2;
                        SetTempVariable(op.identifier.name, x_p);
                        get_next_point(y_quarter);
                        if (y_quarter.IsNaN())
                            return false;
                        if (y_a < y_bottom)
                            return y_quarter < y_bottom;
                        return y_quarter > y_top;
                    };
                if (abs(y_mid - y1) > y_div && !out_of_frame_half(x1, y1, x_div, y_mid))
                    div_segment(x1, x_div, y1, y_mid, div_depth - 1);
                if (abs(y_mid - y2) > y_div && !out_of_frame_half(x_div, y_mid, x2, y2))
                    div_segment(x_div, x2, y_mid, y2, div_depth - 1);
            }

            //a straddling pair (one value beyond the top, the other beyond the bottom) belongs to the opposite walls of a pole: the segment 
            //between them would run a vertical line through the whole frame, it must be broken; same-direction wall steps stay connected
            if ((y_prev > y_top && y_mid < y_bottom) || (y_prev < y_bottom && y_mid > y_top))
            {
                res.Add(x_div);
                res.Add(nan);
            }

            res.Add(x_div);
            res.Add(y_mid);
            y_prev = y_mid;
        };

    //next items are points of the graph x, y
    while (x < x_right)
    {
        SetTempVariable(op.identifier.name, x);
        get_next_point(y);

        if (res.Size() < 8)
        {
            res.Add(x);
            res.Add(y);
            y_prev = y;
            x += inc;
            continue;
        }

        if (!y.IsNaN() && !y_prev.IsNaN())
        {
            bool endpoints_in_frame = y >= y_bottom && y <= y_top && y_prev >= y_bottom && y_prev <= y_top;
            //a jump of a piecewise function keeps both its levels inside the bounds, while the pole machinery below works with out-of-range 
            //values and markers - the jump probe must not touch those gaps
            bool endpoints_beyond_same = (y > y_top && y_prev > y_top) || (y < y_bottom && y_prev < y_bottom);
            //one endpoint beyond the top, the other beyond the bottom: the curve crosses the whole frame inside the gap (a pole between 
            //an above-frame and a below-frame sample) - it is always bisected, the pole markers below would only add isolated points here
            bool endpoints_beyond_opposite = (y > y_top && y_prev < y_bottom) || (y < y_bottom && y_prev > y_top);
            if (endpoints_beyond_opposite && abs(y - y_prev) > y_gap)
            {
                div_segment(x - inc, x, y_prev, y, 20);
                if ((y_prev > y_top && y < y_bottom) || (y_prev < y_bottom && y > y_top))
                {
                    res.Add(x);
                    res.Add(nan);
                }
                res.Add(x);
                res.Add(y);
                if (y < y_bottom || y > y_top)
                {
                    res.Add(x);
                    res.Add(nan);
                }
                y_prev = y;
                x += inc;
                continue;
            }
            if ((endpoints_in_frame || endpoints_beyond_same) && abs(y - y_prev) > y_gap)
            {
                x_mid = x - inc / 2;
                SetTempVariable(op.identifier.name, x_mid);
                get_next_point(_y);
                if (endpoints_in_frame)
                {
                Array<Real> y_low = y_prev < y ? y_prev : y;
                Array<Real> y_high = y_prev > y ? y_prev : y;
                Array<Real> y_band = abs(y - y_prev) / 10;
                if (!_y.IsNaN() && _y >= y_bottom && _y <= y_top &&
                    _y >= y_low - y_band && _y <= y_high + y_band &&
                    abs(_y - (y_prev + y) / 2) * 20 > abs(y - y_prev) * 9)
                {
                    //certify the half between the mid level and the far endpoint: bisect it descending into the half with the largest value 
                    //span - a jump keeps every probe inside the endpoint band through the whole half
                    bool mid_on_left = abs(_y - y_prev) <= abs(_y - y);
                    Array<Real> xa = mid_on_left ? x_mid : x - inc;
                    Array<Real> xb = mid_on_left ? x : x_mid;
                    Array<Real> ya = mid_on_left ? _y : y_prev;
                    Array<Real> yb = mid_on_left ? y : _y;
                    bool jump = true;
                    for (int level = 0; level < 7; ++level)
                    {
                        x_quarter = (xa + xb) / 2;
                        SetTempVariable(op.identifier.name, x_quarter);
                        get_next_point(y_quarter);
                        if (y_quarter.IsNaN() || y_quarter < y_low - y_band || y_quarter > y_high + y_band)
                        {
                            jump = false;
                            break;
                        }
                        if (abs(y_quarter - ya) > abs(y_quarter - yb))
                        {
                            xb = x_quarter;
                            yb = y_quarter;
                        }
                        else
                        {
                            xa = x_quarter;
                            ya = y_quarter;
                        }
                    }
                    if (jump)
                    {
                        res.Add(x);
                        res.Add(nan);
                        res.Add(x);
                        res.Add(y);
                        if (y < y_bottom || y > y_top)
                        {
                            res.Add(x);
                            res.Add(nan);
                        }
                        y_prev = y;
                        x += inc;
                        continue;
                    }
                }
                //the probe left the endpoint band: a pole hides inside the gap - investigate it with the bisection even when the endpoint 
                //difference alone would not trigger it (a very coarse grid step keeps both pole neighbours small and close together)
                if (abs(y - y_prev) <= y_div && (_y.IsNaN() || _y < y_low - y_band || _y > y_high + y_band))
                {
                    div_segment(x - inc, x, y_prev, y, 20);
                    if ((y_prev > y_top && y < y_bottom) || (y_prev < y_bottom && y > y_top))
                    {
                        res.Add(x);
                        res.Add(nan);
                    }
                }
                }
                else
                {
                    //both endpoints beyond the same bound: the midpoint probe inside the frame or beyond the opposite bound means the curve 
                    //crosses the visible area inside the gap; a single probe can miss a pole sitting close to a gap end
                    bool crosses = _y.IsNaN() || (_y >= y_bottom && _y <= y_top) || (y < y_bottom && _y > y_top) || (y > y_top && _y < y_bottom);
                    if (!crosses)
                    {
                        Array<Real> xa = x - inc, xb = x, ya = y_prev, yb = y;
                        for (int level = 0; level < 7; ++level)
                        {
                            x_quarter = (xa + xb) / 2;
                            SetTempVariable(op.identifier.name, x_quarter);
                            get_next_point(y_quarter);
                            if (y_quarter.IsNaN() || (y_quarter >= y_bottom && y_quarter <= y_top) ||
                                (y < y_bottom && y_quarter > y_top) || (y > y_top && y_quarter < y_bottom))
                            {
                                crosses = true;
                                break;
                            }
                            if (abs(y_quarter - ya) > abs(y_quarter - yb))
                            {
                                xb = x_quarter;
                                yb = y_quarter;
                            }
                            else
                            {
                                xa = x_quarter;
                                ya = y_quarter;
                            }
                        }
                    }
                    if (crosses)
                    {
                        //the bisection draws the crossing branch out through both frame edges; the sample is appended right away, 
                        //the pole markers below would only connect isolated points here
                        div_segment(x - inc, x, y_prev, y, 20);
                        if ((y_prev > y_top && y < y_bottom) || (y_prev < y_bottom && y > y_top))
                        {
                            res.Add(x);
                            res.Add(nan);
                        }
                        res.Add(x);
                        res.Add(y);
                        if (y < y_bottom || y > y_top)
                        {
                            res.Add(x);
                            res.Add(nan);
                        }
                        y_prev = y;
                        x += inc;
                        continue;
                    }
                }
            }
            //the pole markers connect the last visible sample of one branch with the first visible sample of the next one across a gap 
            //that hides an asymptote: the previous sample stays inside the frame, the current one escapes it
            if (abs(y - y_prev) > y_eighth && y_prev >= y_bottom && y_prev <= y_top &&
                (y > y_top || y < y_bottom) && (y > y_zero) != (y_prev > y_zero))
            {
                if (y < y_bottom)
                {
                    res.Add(x);
                    res.Add(y_out_top);
                    res.Add(x);
                    res.Add(nan);
                    x += inc;
                    res.Add(x);
                    res.Add(y_out_bottom);
                    y_prev = y_out_bottom;
                    x += inc;
                    continue;
                }
                res.Add(x);
                res.Add(y_out_bottom);
                res.Add(x);
                res.Add(nan);
                x += inc;
                res.Add(x);
                res.Add(y_out_top);
                y_prev = y_out_top;
                x += inc;
                continue;
            }
            if (abs(y - y_prev) > y_div)
            {
                div_segment(x - inc, x, y_prev, y, 20);

                //the sample must not connect to the opposite wall of a pole either
                if ((y_prev > y_top && y < y_bottom) || (y_prev < y_bottom && y > y_top))
                {
                    res.Add(x);
                    res.Add(nan);
                }
            }
        }

        res.Add(x);
        res.Add(y);

        if (!y.IsNaN() && (y < y_bottom || y > y_top))
        {
            res.Add(x);
            res.Add(nan);
        }

        y_prev = y;
        x += inc;
    }

    PopTempVariables(1);
    return res;
}

template<>
Array<Real> Solver<Array<Real>>::operator()(SurfaceGraphNode<Array<Real>> const& op) const
{
    Array<Real> res;
    if (!op.x_identifier.subscript.empty())
        throw SyntaxException(op.x_identifier.id, UnknownIdentifier, op.x_identifier.pos, op.x_identifier.name.length(), op.line);
    if (!op.y_identifier.subscript.empty())
        throw SyntaxException(op.y_identifier.id, UnknownIdentifier, op.y_identifier.pos, op.y_identifier.name.length(), op.line);
    if (op.x_identifier.name == op.y_identifier.name)
        throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);

    Array<Real> x, y;
    PushTempVariable(op.x_identifier.name, x);
    PushTempVariable(op.y_identifier.name, y);
    Array<Real> x_right, y_bottom, y_top, x_count, y_count;
    Real nan;
    nan.SetNaN();

    try
    {
        x = (*this)(op.x_left);
        SetTempVariable(op.x_identifier.name, x);
        x_right = (*this)(op.x_right);
        y = (*this)(op.y_bottom);
        SetTempVariable(op.y_identifier.name, y);
        y_top = (*this)(op.y_top);
        x_count = (*this)(op.x_points_count);
        y_count = (*this)(op.y_points_count);
    }
    catch (...)
    {
        PopTempVariables(2);
        throw;
    }

    if (x_count.Size() != 1 || y_count.Size() != 1)
        throw MathException(IncorrectOperation);

    long xn = (long)(int)x_count[0];
    long yn = (long)(int)y_count[0];
    if (xn < 2)
        xn = 2;
    if (xn > 1000)
        xn = 1000;
    if (yn < 2)
        yn = 2;
    if (yn > 1000)
        yn = 1000;

    Array<Real> max_float(64, std::numeric_limits<float>::max());
    if (abs(x) > max_float || abs(x_right) > max_float || abs(y) > max_float || abs(y_top) > max_float)
        throw MathException(Overflow);

    if (x == x_right || y == y_top)
        throw MathException(IncorrectOperation);

    //the first items are bounds of the graph and the sizes of the grid
    res.Add(x);
    res.Add(x_right);
    res.Add(y);
    res.Add(y_top);
    res.Add(Array<Real>(64, (int)xn));
    res.Add(Array<Real>(64, (int)yn));

    Array<Real> x_start = x, y_start = y;
    Array<Real> dx = (x_right - x) / Array<Real>(64, (int)(xn - 1));
    Array<Real> dy = (y_top - y) / Array<Real>(64, (int)(yn - 1));

    auto get_next_point =
        [&](Array<Real>& z)
        {
            try
            {
                z = (*this)(op.expression);
            }
            catch (TimeExceedException)
            {
                PopTempVariables(2);
                throw;
            }
            catch (BreakException)
            {
                PopTempVariables(2);
                throw;
            }
            catch (SyntaxException)
            {
                PopTempVariables(2);
                throw;
            }
            catch (...)
            {
                z.Clear();
                z.Add(nan);
            }
        };

    //next items are z values of the grid, the x index changes faster
    for (long j = 0; j < yn; ++j, y += dy)
    {
        SetTempVariable(op.y_identifier.name, y);
        x = x_start;
        for (long i = 0; i < xn; ++i, x += dx)
        {
            SetTempVariable(op.x_identifier.name, x);
            Array<Real> z;
            get_next_point(z);
            if (z.Size() == 1)
                res.Add(z);
            else
                res.Add(nan);
        }
    }

    PopTempVariables(2);
    return res;
}

template<>
Array<Real> Solver<Array<Real>>::operator()(BarGraphNode<Array<Real>> const& op) const
{
    Array<Real> data = (*this)(op.expression);

    const int n = data.Size();
    if (n == 0)
        throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);

    //the bottom bound includes zero so the bars grow from the zero line, NaN elements are ignored
    Real y_bottom, y_top;
    y_bottom = 0;
    y_top = 0;
    bool found = false;
    for (int i = 0; i < n; ++i)
    {
        const Real& value = data[i];
        if (value.IsNaN())
            continue;
        if (abs(value) > std::numeric_limits<float>::max())
            throw MathException(Overflow);
        if (value < y_bottom)
            y_bottom = value;
        if (value > y_top)
            y_top = value;
        found = true;
    }
    if (!found || y_bottom == y_top)
        y_top = y_bottom + 1;

    //the first items are bounds of the graph, then the number of bars and the bar heights follow
    Array<Real> res;
    res.Add(Array<Real>(64, 0.5f));
    res.Add(Array<Real>(64, (float)n + 0.5f));
    res.Add(Array<Real>(y_bottom));
    res.Add(Array<Real>(y_top));
    res.Add(Array<Real>(64, n));
    for (int i = 0; i < n; ++i)
        res.Add(data[i]);
    return res;
}

template<>
Real Solver<Real>::operator()(UnitNode<Real> const& op) const
{
    //store the unit
    AddUnit(op);
    return Real();
}

template<>
Rational Solver<Rational>::operator()(UnitNode<Rational> const& op) const
{
    AddUnit(op);
    return Rational();
}

template<>
Array<Real> Solver<Array<Real>>::operator()(UnitNode<Array<Real>> const& op) const
{
    //store the unit
    AddUnit(op);
    return Array<Real>();
}

template<>
Integer Solver<Integer>::operator()(UnitNode<Integer> const& op) const
{
    throw SyntaxException(op.id, SyntaxError, U"Identifier '" + op.name.name + U"' not found", op.pos, op.name.name.length(), op.line);
}

// template<>
// Array<Real> Solver<Array<Real>>::operator()(UnitNode<Array<Real>> const& op) const
// {
//     //store the unit
//     AddUnit(op);
//     return Array<Real>();
// }

template<>
Integer Solver<Integer>::operator()(UnaryOperationNode<Integer> const& op) const
{
    CheckBreak(parser_context);

    Integer right = boost::apply_visitor(*this, op.operand);
    switch (op.op)
    {
    case U'+':
        return right;
    case U'-':
        return -right;
    case U'¬':
        return !right;
    }
    throw SyntaxException(op.id, SyntaxError, op.pos, 1, op.line);
}

template<>
Real Solver<Real>::operator()(UnaryOperationNode<Real> const& op) const
{
    CheckBreak(parser_context);

    Real right = boost::apply_visitor(*this, op.operand);
    switch (op.op)
    {
    case U'+':
        return right;
    case U'-':
        return -right;
    }
    throw SyntaxException(op.id, SyntaxError, op.pos, 1, op.line);
}

template<>
Rational Solver<Rational>::operator()(UnaryOperationNode<Rational> const& op) const
{
    CheckBreak(parser_context);

    Rational right = boost::apply_visitor(*this, op.operand);
    switch (op.op)
    {
    case U'+':
        return right;
    case U'-':
        return -right;
    }
    throw SyntaxException(op.id, SyntaxError, op.pos, 1, op.line);
}

template<>
Complex Solver<Complex>::operator()(UnaryOperationNode<Complex> const& op) const
{
    CheckBreak(parser_context);

    Complex right = boost::apply_visitor(*this, op.operand);
    switch (op.op)
    {
    case U'+':
        return right;
    case U'-':
        return -right;
    }
    throw SyntaxException(op.id, SyntaxError, op.pos, 1, op.line);
}

template<>
Array<Real> Solver<Array<Real>>::operator()(UnaryOperationNode<Array<Real>> const& op) const
{
    CheckBreak(parser_context);

    Array<Real> right = boost::apply_visitor(*this, op.operand);
    switch (op.op)
    {
    case U'+':
        return right;
    case U'-':
        return -right;
    }
    throw SyntaxException(op.id, SyntaxError, op.pos, 1, op.line);
}

template<>
Integer Solver<Integer>::operator()(OperationNode<Integer> const& op) const
{
    CheckBreak(parser_context);

    Integer right = boost::apply_visitor(*this, op.operand);
    
    try
    {
        //calculate the operation
        switch (op.op)
        {
        case U'+':
            return left_value + right;
        case U'-':
            return left_value - right;
        case U'*':
            return left_value * right;
        case U'/':
            return left_value / right;
        case U'∧':
            return left_value & right;
        case U'∨':
            return left_value | right;
        case U'⊕':
            return left_value ^ right;
        }
    }
    catch (MathException e)
    {
        throw MathException(e.id, e.ex_id, op.pos, op.line);
    }
    
    throw SyntaxException(op.id, SyntaxError, op.pos, op.line);
}

template<>
Real Solver<Real>::operator()(OperationNode<Real> const& op) const
{
    CheckBreak(parser_context);

    Real right = boost::apply_visitor(*this, op.operand);
    
    try
    {
        //calculate the operation
        switch (op.op)
        {
        case U'+':
            return left_value + right;
        case U'-':
            return left_value - right;
        case U'*':
            return left_value * right;
        case U'/':
            return left_value / right;
        case U'%':
            return left_value * right / 100;
        }
    }
    catch (MathException e)
    {
        throw MathException(e.id, e.ex_id, op.pos, op.line);
    }

    throw SyntaxException(op.id, SyntaxError, op.pos, op.line);
}

template<>
Rational Solver<Rational>::operator()(OperationNode<Rational> const& op) const
{
    CheckBreak(parser_context);

    Rational right = boost::apply_visitor(*this, op.operand);
    
    try
    {
        //calculate the operation
        switch (op.op)
        {
        case U'+':
            return left_value + right;
        case U'-':
            return left_value - right;
        case U'*':
            return left_value * right;
        case U'/':
            return left_value / right;
        case U'%':
            return left_value / 100 * right;
        }
    }
    catch (MathException e)
    {
        throw MathException(e.id, e.ex_id, op.pos, op.line);
    }

    throw SyntaxException(op.id, SyntaxError, op.pos, op.line);
}

template<>
Complex Solver<Complex>::operator()(OperationNode<Complex> const& op) const
{
    CheckBreak(parser_context);

    Complex right = boost::apply_visitor(*this, op.operand);
    
    try
    {
        //calculate the operation
        switch (op.op)
        {
        case U'+':
            return left_value + right;
        case U'-':
            return left_value - right;
        case U'*':
            return left_value * right;
        case U'/':
            return left_value / right;
        case U'%':
            return left_value * right / 100;
        }
    }
    catch (MathException e)
    {
        throw MathException(e.id, e.ex_id, op.pos, op.line);
    }

    throw SyntaxException(op.id, SyntaxError, op.pos, op.line);
}

template<>
Array<Real> Solver<Array<Real>>::operator()(OperationNode<Array<Real>> const& op) const
{
    Array<Real> right = boost::apply_visitor(*this, op.operand);
    
    try
    {
        //calculate the operation
        switch (op.op)
        {
        case U'+':
            return left_value + right;
        case U'-':
            return left_value - right;
        case U'*':
            return left_value * right;
        case U'/':
            return left_value / right;
        case U'%':
            return left_value * right / 100;
        }
    }
    catch (MathException e)
    {
        throw MathException(e.id, e.ex_id, op.pos, op.line);
    }
    
    throw SyntaxException(op.id, SyntaxError, op.pos, op.line);
}

template<>
Integer Solver<Integer>::operator()(PostfixOperationNode<Integer> const& op) const
{
    Integer left = boost::apply_visitor(*this, op.operand);
    switch (op.op)
    {
    case U'!':
        return fact(left, parser_context);
    }
    throw SyntaxException(op.id, SyntaxError, op.pos, op.line);
}

template<>
Real Solver<Real>::operator()(PostfixOperationNode<Real> const& op) const
{
    Real left = boost::apply_visitor(*this, op.operand);
    switch (op.op)
    {
    case U'!':
        return fact(left, parser_context);
    }
    throw SyntaxException(op.id, SyntaxError, op.pos, op.line);
}

template<>
Rational Solver<Rational>::operator()(PostfixOperationNode<Rational> const& op) const
{
    throw SyntaxException(op.id, SyntaxError, op.pos, op.line);
}

template<>
Complex Solver<Complex>::operator()(PostfixOperationNode<Complex> const& op) const
{
    Complex left = boost::apply_visitor(*this, op.operand);
    switch (op.op)
    {
    case U'!':
        return fact(left, parser_context);
    }
    throw SyntaxException(op.id, SyntaxError, op.pos, op.line);
}

template<>
Symbolic<Real> Solver<Symbolic<Real>>::operator()(PostfixOperationNode<Symbolic<Real>> const& op) const
{
    Symbolic<Real> left = boost::apply_visitor(*this, op.operand);
    switch (op.op)
    {
    case U'!':
        return fact(left, parser_context);
    }
    throw SyntaxException(op.id, SyntaxError, op.pos, op.line);
}

template<>
Symbolic<Rational> Solver<Symbolic<Rational>>::operator()(PostfixOperationNode<Symbolic<Rational>> const& op) const
{
    Symbolic<Rational> left = boost::apply_visitor(*this, op.operand);
    switch (op.op)
    {
    case U'!':
        return fact(left, parser_context);
    }
    throw SyntaxException(op.id, SyntaxError, op.pos, op.line);
}

template<>
Symbolic<Complex> Solver<Symbolic<Complex>>::operator()(PostfixOperationNode<Symbolic<Complex>> const& op) const
{
    Symbolic<Complex> left = boost::apply_visitor(*this, op.operand);
    switch (op.op)
    {
    case U'!':
        return fact(left, parser_context);
    }
    throw SyntaxException(op.id, SyntaxError, op.pos, op.line);
}

template<>
Integer Solver<Integer>::operator()(FunctionCallNode<Integer> const& op) const
{
    AddDependency(op.name);

    Integer res;
    
    try
    {
        //find in the user defined functions
        FunctionNode<Integer>* user_func = FindFunction(op);
        if (user_func)
        {
            IdentifierNodesIter funcIter = user_func->arguments.begin();
            for (ExpressionNodesIter iter = op.arguments.begin(); iter != op.arguments.end(); ++iter, ++funcIter)
            {
                CheckBreak(parser_context);

                Integer arg = (*this)(*iter);
                PushTempVariable(funcIter->name, arg);
            }

            bool _exported_id = exported_id;
            exported_id = user_func->exported;
            res = (*this)(user_func->return_expression);
            exported_id = _exported_id;
            PopTempVariables(op.arguments.size());
            return res;
        }

        //find in the build-in functions		
        BuiltinFunction* func = FindBuiltinFunction(op.name.name);
        if (func)
        {
            try
            {
                UnaryFunction u = std::get<UnaryFunction>(*func);
                if (op.arguments.size() != 1)
                    throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos, CallSize(op), op.line);
                
                ExpressionNodesIter iter = op.arguments.begin();
                Integer arg = (*this)(*iter);
                return (*u)(arg);
            }
            catch (const std::bad_variant_access&)
            {
            }
            
            try
            {
                BinaryFunction b = std::get<BinaryFunction>(*func);
                if (op.arguments.size() != 2)
                    throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos, CallSize(op), op.line);
                
                ExpressionNodesIter iter = op.arguments.begin();
                Integer arg1 = (*this)(*iter++);
                Integer arg2 = (*this)(*iter);
                return (*b)(arg1, arg2);
            }
            catch (const std::bad_variant_access&)
            {
            }
        }
    }
    catch (const MathException& e)
    {
        throw MathException(op.id, e.ex_id, op.pos, op.line);
    }

    //there is no such a function		
    ThrowUndeclaredFunction(op.name.name);
    throw SyntaxException(op.id, UnknownIdentifier, op.pos, op.name.name.length(), op.line);
}

template<>
Real Solver<Real>::operator()(FunctionCallNode<Real> const& op) const
{
    return FunctionCall(op);
}

template<>
Rational Solver<Rational>::operator()(FunctionCallNode<Rational> const& op) const
{
    AddDependency(op.name);

    Rational res;
    
    try
    {
        //find in the user defined functions
        FunctionNode<Rational>* user_func = FindFunction(op);
        if (user_func)
        {
            IdentifierNodesIter funcIter = user_func->arguments.begin();
            for (ExpressionNodesIter iter = op.arguments.begin(); iter != op.arguments.end(); ++iter, ++funcIter)
            {
                CheckBreak(parser_context);

                Rational arg = (*this)(*iter);
                PushTempVariable(funcIter->name, arg);
            }

            bool _exported_id = exported_id;
            exported_id = user_func->exported;
            res = (*this)(user_func->return_expression);
            exported_id = _exported_id;
            PopTempVariables(op.arguments.size());
            return res;
        }

        //find in the build-in functions		
        BuiltinFunction* func = FindBuiltinFunction(op.name.name);
        if (func)
        {
            try
            {
                UnaryFunction u = std::get<UnaryFunction>(*func);
                if (op.arguments.size() != 1)
                    throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos, CallSize(op), op.line);
                
                ExpressionNodesIter iter = op.arguments.begin();
                Rational arg = (*this)(*iter);
                return (*u)(arg);
            }
            catch (const std::bad_variant_access&)
            {
            }
            
            try
            {
                BinaryFunction b = std::get<BinaryFunction>(*func);
                if (op.arguments.size() != 2)
                    throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos, CallSize(op), op.line);
                
                ExpressionNodesIter iter = op.arguments.begin();
                Rational arg1 = (*this)(*iter++);
                Rational arg2 = (*this)(*iter);
                return (*b)(arg1, arg2);
            }
            catch (const std::bad_variant_access&)
            {
            }

            try
            {
                TernaryFunction t = std::get<TernaryFunction>(*func);
                if (op.arguments.size() != 3)
                    throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos, CallSize(op), op.line);
                
                ExpressionNodesIter iter = op.arguments.begin();
                Rational arg1 = (*this)(*iter++);
                Rational arg2 = (*this)(*iter++);
                Rational arg3 = (*this)(*iter);
                return (*t)(arg1, arg2, arg3);
            }
            catch (const std::bad_variant_access&)
            {
            }

            try
            {
                QuaternaryFunction q = std::get<QuaternaryFunction>(*func);
                if (op.arguments.size() != 4)
                    throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos, CallSize(op), op.line);
                
                ExpressionNodesIter iter = op.arguments.begin();
                Rational arg1 = (*this)(*iter++);
                Rational arg2 = (*this)(*iter++);
                Rational arg3 = (*this)(*iter++);
                Rational arg4 = (*this)(*iter);
                return (*q)(arg1, arg2, arg3, arg4);
            }
            catch (const std::bad_variant_access&)
            {
            }
        }
    }
    catch (const MathException& e)
    {
        throw MathException(op.id, e.ex_id, op.pos, op.line);
    }

    //there is no such a function		
    ThrowUndeclaredFunction(op.name.name);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.name.name + U"' not found", op.pos, op.name.name.length(), op.line);
}

template<>
Complex Solver<Complex>::operator()(FunctionCallNode<Complex> const& op) const
{
    return FunctionCall(op);
}

template<>
Array<Real> Solver<Array<Real>>::operator()(FunctionCallNode<Array<Real>> const& op) const
{
    return FunctionCall(op);
}

template<>
Integer Solver<Integer>::operator()(FunctionCallStringNode<Integer> const& op) const
{
    AddDependency(op.name);

    Integer res;

    BuiltinFunction* func = FindBuiltinFunction(op.name.name);
    if (func)
    {
        try
        {
            StringFunction u = std::get<StringFunction>(*func);
            return (*u)(op.argument);
        }
        catch (const MathException& ex)
        {
            throw MathException(op.id, ex.ex_id, op.pos, op.size, op.line);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    //there is no such a function		
    ThrowUndeclaredFunction(op.name.name);
    throw SyntaxException(op.id, UnknownIdentifier, op.pos, op.name.name.length(), op.line);
}

template<>
Real Solver<Real>::operator()(FunctionCallStringNode<Real> const& op) const
{
    //there is no such a function		
    ThrowUndeclaredFunction(op.name.name);
    throw SyntaxException(op.id, UnknownIdentifier, op.pos, op.name.name.length(), op.line);
}

template<>
Rational Solver<Rational>::operator()(FunctionCallStringNode<Rational> const& op) const
{
    //there is no such a function		
    ThrowUndeclaredFunction(op.name.name);
    throw SyntaxException(op.id, UnknownIdentifier, op.pos, op.name.name.length(), op.line);
}

template<>
Complex Solver<Complex>::operator()(FunctionCallStringNode<Complex> const& op) const
{
    //there is no such a function		
    ThrowUndeclaredFunction(op.name.name);
    throw SyntaxException(op.id, UnknownIdentifier, op.pos, op.name.name.length(), op.line);
}

template<>
VariableNode<Array<Real>>* Solver<Array<Real>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const
{
    for (int i = (int)symbols->variables.size() - 1; i >= 0; --i)
    {
        auto& var = symbols->variables[i];
        if ((exported_id || IsLess(var.id, id)) && var.name.name == name)
        {
            if (var.name.subscript == subscript)
                return &var;
            if (!var.name.subscript.empty())
                continue;
            return &var;
        }
    }

    if (FindTempVariable(subscript))
        return FindExportVariable(name, U"");
    return FindExportVariable(name, subscript);
}

template<>
Array<Real> Solver<Array<Real>>::ArrayElementBySubscript(const Array<Real>& array, const IdentifierNode<Array<Real>>& identifier,
    LogicalId error_id, int error_pos, int error_line) const
{
    //the element access depends on the array itself, so its redefinition re-solves the expression
    IdentifierNode<Array<Real>> arr;
    arr.name = identifier.name;
    AddDependency(arr);

    Array<Real> index_value;
    bool v = false;

    VariableNode<Array<Real>>* index_variable = FindVariable(identifier.subscript, U"");
    if (index_variable)
    {
        //the declared index variable is a dependency too, so its redefinition re-solves the expression
        IdentifierNode<Array<Real>> d;
        d.name = identifier.subscript;
        AddDependency(d);
        index_value = (*this)(index_variable->expression);
        v = true;
    }
    else
    {
        TempVariable* index_temp = FindTempVariable(identifier.subscript);
        if (index_temp)
        {
            index_value = index_temp->second;
            v = true;
        }
    }

    int index = 0;
    if (!v)
    {
        try
        {
            index = StringToInt(identifier.subscript);
        }
        catch (const std::exception&)
        {
            //the subscript is an arbitrary expression; its result must be an integer
            try
            {
                index_value = EvaluateWithTempVariables(identifier.subscript, {});
                v = true;
            }
            catch (...)
            {
                throw SyntaxException(error_id, ArgumentIsOver, U"Index of '" + identifier.name + U"' is over", error_pos, identifier.name.length(), error_line);
            }
        }
    }

    if (v)
    {
        if (index_value.Size() != 1)
            throw SyntaxException(error_id, IncorrectOperation, U"Index of '" + identifier.name + U"' is over", error_pos, identifier.name.length(), error_line);
        if (!index_value.Get(0).IsInteger())
            throw SyntaxException(error_id, IncorrectOperation, U"Index of '" + identifier.name + U"' is not an integer", error_pos, identifier.name.length(), error_line);
        try
        {
            index = (int)(index_value.Get(0));
        }
        catch (const MathException&)
        {
            throw SyntaxException(error_id, ArgumentIsOver, U"Index of '" + identifier.name + U"' is over", error_pos, identifier.name.length(), error_line);
        }
    }

    if (array.Size() > index && index >= 0)
    {
        Array<Real> res;
        res.Add(array.Get(index));
        return res;
    }
    throw SyntaxException(error_id, ArgumentIsOver, U"Index of '" + identifier.name + U"' is over", error_pos, identifier.name.length(), error_line);
}

template<>
Integer Solver<Integer>::operator()(NoFencesFunctionCallNode<Integer> const& op) const
{
    return NoFencesFunctionCall(op);
}

template<>
Real Solver<Real>::operator()(NoFencesFunctionCallNode<Real> const& op) const
{
    return NoFencesFunctionCall(op);
}

template<>
Rational Solver<Rational>::operator()(NoFencesFunctionCallNode<Rational> const& op) const
{
    return NoFencesFunctionCall(op);
}

template<>
Complex Solver<Complex>::operator()(NoFencesFunctionCallNode<Complex> const& op) const
{
    return NoFencesFunctionCall(op);
}

template<>
Array<Real> Solver<Array<Real>>::operator()(NoFencesFunctionCallNode<Array<Real>> const& op) const
{
    return NoFencesFunctionCall(op);
}

template<>
Symbolic<Real> Solver<Symbolic<Real>>::operator()(NoFencesFunctionCallNode<Symbolic<Real>> const& op) const
{
    return NoFencesFunctionCall(op);
}

template<>
Symbolic<Rational> Solver<Symbolic<Rational>>::operator()(NoFencesFunctionCallNode<Symbolic<Rational>> const& op) const
{
    return NoFencesFunctionCall(op);
}

template<>
Symbolic<Complex> Solver<Symbolic<Complex>>::operator()(NoFencesFunctionCallNode<Symbolic<Complex>> const& op) const
{
    return NoFencesFunctionCall(op);
}

template<>
Integer Solver<Integer>::operator()(IdentifierNode<Integer> const& op) const
{
    CheckBreak(parser_context);
    AddDependency(op);

    TempVariable* t = FindTempVariable(op.name);
    if (t)
        return t->second;
    
    //find in user defined variables
    VariableNode<Integer>* v = FindVariable(op.name, op.subscript);
    if (v)
    {
        LogicalId _id = id;
        bool _exported_id = exported_id;
        id = v->id;
        exported_id = v->exported;
        Integer res = (*this)(v->expression);
        id = _id;
        exported_id = _exported_id;
        return res;
    }
    
    BuiltinVariable* var = FindBuiltinVariable(op.name);
    if (var)
    {
        try
        {
            IntegerVariable v = std::get<Variable>(*var);
            return (*v)();
        }
        catch (const std::bad_variant_access&)
        {
        }
    }
    
    //there is no such an identifier
    ThrowUndeclaredVariable(op.name, op.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.name + U"' not found", op.pos, op.name.length(), op.line);
}

template<>
Real Solver<Real>::operator()(IdentifierNode<Real> const& op) const
{
    CheckBreak(parser_context);
    AddDependency(op);

    TempVariable* t = FindTempVariable(op.name);
    if (t)
        return t->second;
    
    //find in the user defined variables
    VariableNode<Real>* v = FindVariable(op.name, op.subscript);
    if (v)
    {
        LogicalId _id = id;
        bool _exported_id = exported_id;
        id = v->id;
        exported_id = v->exported;
        Real res = (*this)(v->expression);
        id = _id;
        exported_id = _exported_id;
        return res;
    }
    
    //find in the build-in variables
    BuiltinVariable* var = FindBuiltinVariable(op.name);
    if (var)
    {
        try
        {
            RealPrecisionVariable v = std::get<PrecisionVariable>(*var);
            return (*v)(precision);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    if (op.subscript.empty() || op.subscript == U"SI")
    {
        Unit* unit = FindBuiltinUnit(op.name);
        if (unit)
        {
            symbols->last_unit_system = U"SI";
            return Real(precision, *unit);
        }
    }

    auto* custom_unit = FindUnit(op.name, op.subscript);
    if (custom_unit)
    {
        symbols->last_unit_system = custom_unit->system;
        return custom_unit->value;
    }

    if (!cur_subscript.empty())
    {
        auto it = symbols->lists.find(cur_subscript);
        if (it != symbols->lists.end())
        {
            if (std::find(it->second.begin(), it->second.end(), op.name) != it->second.end())
                return Real();
        }
    }

    //there is no such an identifier
    ThrowUndeclaredVariable(op.name, op.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.name + U"' not found", op.pos, op.name.length(), op.line);
}

template<>
Rational Solver<Rational>::operator()(IdentifierNode<Rational> const& op) const
{
    CheckBreak(parser_context);
    AddDependency(op);

    TempVariable* t = FindTempVariable(op.name);
    if (t)
        return t->second;
    
    //find in user defined variables
    VariableNode<Rational>* v = FindVariable(op.name, op.subscript);
    if (v)
    {
        LogicalId _id = id;
        bool _exported_id = exported_id;
        id = v->id;
        exported_id = v->exported;
        Rational res = (*this)(v->expression);
        id = _id;
        exported_id = _exported_id;
        return res;
    }
    
    BuiltinVariable* var = FindBuiltinVariable(op.name);
    if (var)
    {
        try
        {
            RationalVariable v = std::get<Variable>(*var);
            return (*v)();
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    if (op.subscript.empty() || op.subscript == U"SI")
    {
        Unit* unit = FindBuiltinUnit(op.name);
        if (unit)
        {
            symbols->last_unit_system = U"SI";
            return Rational(*unit);
        }
    }

    auto* custom_unit = FindUnit(op.name, op.subscript);
    if (custom_unit)
    {
        symbols->last_unit_system = custom_unit->system;
        return custom_unit->value;
    }

    if (!cur_subscript.empty())
    {
        auto it = symbols->lists.find(cur_subscript);
        if (it != symbols->lists.end())
        {
            if (std::find(it->second.begin(), it->second.end(), op.name) != it->second.end())
                return Rational();
        }
    }

    //there is no such an identifier
    ThrowUndeclaredVariable(op.name, op.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.name + U"' not found", op.pos, op.name.length(), op.line);
}

template<>
Complex Solver<Complex>::operator()(IdentifierNode<Complex> const& op) const
{
    CheckBreak(parser_context);
    AddDependency(op);

    TempVariable* t = FindTempVariable(op.name);
    if (t)
        return t->second;
    
    //find in the user defined variables
    VariableNode<Complex>* v = FindVariable(op.name, op.subscript);
    if (v)
    {
        LogicalId _id = id;
        bool _exported_id = exported_id;
        id = v->id;
        exported_id = v->exported;
        Complex res = (*this)(v->expression);
        id = _id;
        exported_id = _exported_id;
        return res;
    }
    
    //find in the build-in variables
    BuiltinVariable* var = FindBuiltinVariable(op.name);
    if (var)
    {
        try
        {
            ComplexPrecisionVariable v = std::get<ComplexPrecisionVariable>(*var);
            return (*v)(precision, default_angle_measure);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    if (op.name == im)
        return Complex(MathHelper::ToBitPrecision(precision), 0, 1);

    //there is no such an identifier
    ThrowUndeclaredVariable(op.name, op.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.name + U"' not found", op.pos, op.name.length(), op.line);
}

template<>
Array<Real> Solver<Array<Real>>::operator()(IdentifierNode<Array<Real>> const& op) const
{
    CheckBreak(parser_context);
    AddDependency(op);

    TempVariable* t = FindTempVariable(op.name);
    if (t)
        return t->second;
    
    //find in the user defined variables
    VariableNode<Array<Real>>* v = FindVariable(op.name, op.subscript);
    if (v)
    {
        LogicalId _id = id;
        bool _exported_id = exported_id;
        id = v->id;
        exported_id = v->exported;
        Array<Real> res = (*this)(v->expression);
        id = _id;
        exported_id = _exported_id;
        if (!op.subscript.empty() && v->name.subscript != op.subscript)
            res = ArrayElementBySubscript(res, op, op.id, op.pos, op.line);
        return res;
    }

    //find in the build-in variables
    BuiltinVariable* var = FindBuiltinVariable(op.name);
    if (var)
    {
        try
        {
            ArrayRealPrecisionVariable v = std::get<PrecisionVariable>(*var);
            return (*v)(precision);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    if (op.subscript.empty() || op.subscript == U"SI")
    {
        Unit* unit = FindBuiltinUnit(op.name);
        if (unit)
        {
            symbols->last_unit_system = U"SI";
            return Array<Real>(precision, *unit);
        }
    }

    auto* custom_unit = FindUnit(op.name, op.subscript);
    if (custom_unit)
    {
        symbols->last_unit_system = custom_unit->system;
        return custom_unit->value;
    }

    //there is no such an identifier
    ThrowUndeclaredVariable(op.name, op.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.name + U"' not found", op.pos, op.name.length(), op.line);
}

template<>
Integer Solver<Integer>::operator()(ImplicitStringMulNode<Integer> const& op) const
{
    CheckBreak(parser_context);
    AddDependency(op.identifier);

    TempVariable* t = FindTempVariable(op.identifier.name);
    if (t)
        return (*this)(op.left) * t->second;
    
    //find in user defined variables
    VariableNode<Integer>* v = FindVariable(op.identifier.name, op.identifier.subscript);
    if (v)
    {
        LogicalId _id = id;
        id = v->id;
        Integer res = (*this)(v->expression);
        id = _id;
        return (*this)(op.left) * res;
    }
    
    BuiltinVariable* var = FindBuiltinVariable(op.identifier.name);
    if (var)
    {
        try
        {
            IntegerVariable v = std::get<Variable>(*var);
            return (*this)(op.left) * (*v)();
        }
        catch (const std::bad_variant_access&)
        {
        }
    }
    
    //there is no such an identifier
    ThrowUndeclaredVariable(op.identifier.name, op.identifier.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.identifier.name + U"' not found", op.pos, op.identifier.name.length(), op.line);
}

template<>
Real Solver<Real>::operator()(ImplicitStringMulNode<Real> const& op) const
{
    CheckBreak(parser_context);
    AddDependency(op.identifier);

    TempVariable* t = FindTempVariable(op.identifier.name);
    if (t)
        return (*this)(op.left) * t->second;
    
    //find in the user defined variables
    VariableNode<Real>* v = FindVariable(op.identifier.name, op.identifier.subscript);
    if (v)
    {
        LogicalId _id = id;
        id = v->id;
        Real res = (*this)(v->expression);
        id = _id;
        return (*this)(op.left) * res;
    }
    
    //find in the build-in variables
    BuiltinVariable* var = FindBuiltinVariable(op.identifier.name);
    if (var)
    {
        try
        {
            RealPrecisionVariable v = std::get<PrecisionVariable>(*var);
            return (*this)(op.left) * (*v)(precision);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    if (op.identifier.subscript.empty() || op.identifier.subscript == U"SI")
    {
        Unit* unit = FindBuiltinUnit(op.identifier.name);
        if (unit)
        {
            symbols->last_unit_system = U"SI";
            return (*this)(op.left) * Real(precision, *unit);
        }
    }

    auto* custom_unit = FindUnit(op.identifier.name, op.identifier.subscript);
    if (custom_unit)
    {
        symbols->last_unit_system = custom_unit->system;
        return (*this)(op.left) * custom_unit->value;
    }

    Real val;
    if (FindBuiltinIdentifier(op.identifier.name, val))
        return (*this)(op.left) * val;

    //there is no such an identifier
    ThrowUndeclaredVariable(op.identifier.name, op.identifier.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.identifier.name + U"' not found", op.pos, op.identifier.name.length(), op.line);
}

template<>
Rational Solver<Rational>::operator()(ImplicitStringMulNode<Rational> const& op) const
{
    CheckBreak(parser_context);
    AddDependency(op.identifier);

    TempVariable* t = FindTempVariable(op.identifier.name);
    if (t)
        return (*this)(op.left) * t->second;
    
    //find in user defined variables
    VariableNode<Rational>* v = FindVariable(op.identifier.name, op.identifier.subscript);
    if (v)
    {
        LogicalId _id = id;
        id = v->id;
        Rational res = (*this)(v->expression);
        id = _id;
        return (*this)(op.left) * res;
    }
    
    BuiltinVariable* var = FindBuiltinVariable(op.identifier.name);
    if (var)
    {
        try
        {
            RationalVariable v = std::get<Variable>(*var);
            return (*this)(op.left) * (*v)();
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    if (op.identifier.subscript.empty() || op.identifier.subscript == U"SI")
    {
        Unit* unit = FindBuiltinUnit(op.identifier.name);
        if (unit)
        {
            symbols->last_unit_system = U"SI";
            return (*this)(op.left) * Rational(*unit);
        }
    }

    auto* custom_unit = FindUnit(op.identifier.name, op.identifier.subscript);
    if (custom_unit)
    {
        symbols->last_unit_system = custom_unit->system;
        return (*this)(op.left) * custom_unit->value;
    }

    //there is no such an identifier
    ThrowUndeclaredVariable(op.identifier.name, op.identifier.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.identifier.name + U"' not found", op.pos, op.identifier.name.length(), op.line);
}

template<>
Complex Solver<Complex>::operator()(ImplicitStringMulNode<Complex> const& op) const
{
    CheckBreak(parser_context);
    AddDependency(op.identifier);

    TempVariable* t = FindTempVariable(op.identifier.name);
    if (t)
        return (*this)(op.left) * t->second;
    
    //find in the user defined variables
    VariableNode<Complex>* v = FindVariable(op.identifier.name, op.identifier.subscript);
    if (v)
    {
        LogicalId _id = id;
        id = v->id;
        Complex res = (*this)(v->expression);
        id = _id;
        return (*this)(op.left) * res;
    }
    
    //find in the build-in variables
    BuiltinVariable* var = FindBuiltinVariable(op.identifier.name);
    if (var)
    {
        try
        {
            ComplexPrecisionVariable v = std::get<ComplexPrecisionVariable>(*var);
            return (*this)(op.left) * (*v)(precision, default_angle_measure);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    if (op.identifier.name == im)
        return (*this)(op.left) * Complex(MathHelper::ToBitPrecision(precision), 0, 1);

    //there is no such an identifier
    ThrowUndeclaredVariable(op.identifier.name, op.identifier.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.identifier.name + U"' not found", op.pos, op.identifier.name.length(), op.line);
}

template<>
Array<Real> Solver<Array<Real>>::operator()(ImplicitStringMulNode<Array<Real>> const& op) const
{
    CheckBreak(parser_context);
    AddDependency(op.identifier);

    TempVariable* t = FindTempVariable(op.identifier.name);
    if (t)
        return (*this)(op.left) * t->second;
    
    //find in the user defined variables
    VariableNode<Array<Real>>* v = FindVariable(op.identifier.name, op.identifier.subscript);
    if (v)
    {
        LogicalId _id = id;
        id = v->id;
        Array<Real> res = (*this)(v->expression);
        id = _id;
        if (!op.identifier.subscript.empty() && v->name.subscript != op.identifier.subscript)
            res = ArrayElementBySubscript(res, op.identifier, op.id, op.pos, op.line);
        return (*this)(op.left) * res;
    }
    
    //find in the build-in variables
    BuiltinVariable* var = FindBuiltinVariable(op.identifier.name);
    if (var)
    {
        try
        {
            ArrayRealPrecisionVariable v = std::get<PrecisionVariable>(*var);
            return (*this)(op.left) * (*v)(precision);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    if (op.identifier.subscript.empty() || op.identifier.subscript == U"SI")
    {
        Unit* unit = FindBuiltinUnit(op.identifier.name);
        if (unit)
        {
            symbols->last_unit_system = U"SI";
            return (*this)(op.left) * Array<Real>(precision, *unit);
        }
    }

    auto* custom_unit = FindUnit(op.identifier.name, op.identifier.subscript);
    if (custom_unit)
    {
        symbols->last_unit_system = custom_unit->system;
        return (*this)(op.left) * custom_unit->value;
    }

    Array<Real> val;
    if (FindBuiltinIdentifier(op.identifier.name, val))
        return (*this)(op.left) * val;

    //there is no such an identifier
    ThrowUndeclaredVariable(op.identifier.name, op.identifier.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.identifier.name + U"' not found", op.pos, op.identifier.name.length(), op.line);
}

template<>
Integer Solver<Integer>::operator()(ImplicitDivMulNode<Integer> const& op) const
{
    throw SyntaxException(op.id, SyntaxError, op.pos, op.line);
}

template<>
Real Solver<Real>::operator()(ImplicitDivMulNode<Real> const& op) const
{
    CheckBreak(parser_context);
    AddDependency(op.identifier);

    TempVariable* t = FindTempVariable(op.identifier.name);
    if (t)
    {
        Real arg1 = (*this)(op.upper);
        Real arg2 = (*this)(op.lower);
        return (arg1 / arg2) * t->second;
    }
    
    //find in the user defined variables
    VariableNode<Real>* v = FindVariable(op.identifier.name, op.identifier.subscript);
    if (v)
    {
        LogicalId _id = id;
        id = v->id;
        Real res = (*this)(v->expression);
        id = _id;
        Real arg1 = (*this)(op.upper);
        Real arg2 = (*this)(op.lower);
        return (arg1 / arg2) * res;
    }
    
    //find in the build-in variables
    BuiltinVariable* var = FindBuiltinVariable(op.identifier.name);
    if (var)
    {
        try
        {
            RealPrecisionVariable v = std::get<PrecisionVariable>(*var);
            Real arg1 = (*this)(op.upper);
            Real arg2 = (*this)(op.lower);
            return (arg1 / arg2) * (*v)(precision);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    auto* custom_unit = FindUnit(op.identifier.name, op.identifier.subscript);
    if (custom_unit)
    {
        symbols->last_unit_system = custom_unit->system;
        Real arg1 = (*this)(op.upper);
        Real arg2 = (*this)(op.lower);
        return (arg1 / arg2) * custom_unit->value;
    }

    if (op.identifier.subscript.empty() || op.identifier.subscript == U"SI")
    {
        Unit* unit = FindBuiltinUnit(op.identifier.name);
        if (unit)
        {
            symbols->last_unit_system = U"SI";
            Real arg1 = (*this)(op.upper);
            Real arg2 = (*this)(op.lower);
            return (arg1 / arg2) * Real(precision, *unit);
        }
    }

    Real val;
    if (FindBuiltinIdentifier(op.identifier.name, val))
    {
        Real arg1 = (*this)(op.upper);
        Real arg2 = (*this)(op.lower);
        return (arg1 / arg2) * val;
    }

    //there is no such an identifier
    ThrowUndeclaredVariable(op.identifier.name, op.identifier.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.identifier.name + U"' not found", op.pos, op.identifier.name.length(), op.line);
}

template<>
Rational Solver<Rational>::operator()(ImplicitDivMulNode<Rational> const& op) const
{
    CheckBreak(parser_context);
    AddDependency(op.identifier);

    TempVariable* t = FindTempVariable(op.identifier.name);
    if (t)
    {
        Rational arg1 = (*this)(op.upper);
        Rational arg2 = (*this)(op.lower);
        return (arg1 / arg2) * t->second;
    }
    
    //find in the user defined variables
    VariableNode<Rational>* v = FindVariable(op.identifier.name, op.identifier.subscript);
    if (v)
    {
        LogicalId _id = id;
        id = v->id;
        Rational res = (*this)(v->expression);
        id = _id;
        Rational arg1 = (*this)(op.upper);
        Rational arg2 = (*this)(op.lower);
        return (arg1 / arg2) * res;
    }
    
    //find in the build-in variables
    BuiltinVariable* var = FindBuiltinVariable(op.identifier.name);
    if (var)
    {
        try
        {
            RationalVariable v = std::get<Variable>(*var);
            Rational arg1 = (*this)(op.upper);
            Rational arg2 = (*this)(op.lower);
            return (arg1 / arg2) * (*v)();
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    auto* custom_unit = FindUnit(op.identifier.name, op.identifier.subscript);
    if (custom_unit)
    {
        symbols->last_unit_system = custom_unit->system;
        Rational arg1 = (*this)(op.upper);
        Rational arg2 = (*this)(op.lower);
        return (arg1 / arg2) * custom_unit->value;
    }

    if (op.identifier.subscript.empty() || op.identifier.subscript == U"SI")
    {
        Unit* unit = FindBuiltinUnit(op.identifier.name);
        if (unit)
        {
            symbols->last_unit_system = U"SI";
            Rational arg1 = (*this)(op.upper);
            Rational arg2 = (*this)(op.lower);
            return (arg1 / arg2) * Rational(*unit);
        }
    }

    //there is no such an identifier
    ThrowUndeclaredVariable(op.identifier.name, op.identifier.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.identifier.name + U"' not found", op.pos, op.identifier.name.length(), op.line);
}

template<>
Complex Solver<Complex>::operator()(ImplicitDivMulNode<Complex> const& op) const
{
    CheckBreak(parser_context);
    AddDependency(op.identifier);

    TempVariable* t = FindTempVariable(op.identifier.name);
    if (t)
    {
        Complex arg1 = (*this)(op.upper);
        Complex arg2 = (*this)(op.lower);
        return (arg1 / arg2) * t->second;
    }
    
    //find in the user defined variables
    VariableNode<Complex>* v = FindVariable(op.identifier.name, op.identifier.subscript);
    if (v)
    {
        LogicalId _id = id;
        id = v->id;
        Complex res = (*this)(v->expression);
        id = _id;
        Complex arg1 = (*this)(op.upper);
        Complex arg2 = (*this)(op.lower);
        return (arg1 / arg2) * res;
    }
    
    //find in the build-in variables
    BuiltinVariable* var = FindBuiltinVariable(op.identifier.name);
    if (var)
    {
        try
        {
            ComplexPrecisionVariable v = std::get<ComplexPrecisionVariable>(*var);
            Complex arg1 = (*this)(op.upper);
            Complex arg2 = (*this)(op.lower);
            return (arg1 / arg2) * (*v)(precision, default_angle_measure);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    if (op.identifier.name == im)
        return Complex(MathHelper::ToBitPrecision(precision), 0, 1);

    //there is no such an identifier
    ThrowUndeclaredVariable(op.identifier.name, op.identifier.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.identifier.name + U"' not found", op.pos, op.identifier.name.length(), op.line);
}

template<>
Array<Real> Solver<Array<Real>>::operator()(ImplicitDivMulNode<Array<Real>> const& op) const
{
    CheckBreak(parser_context);
    AddDependency(op.identifier);

    TempVariable* t = FindTempVariable(op.identifier.name);
    if (t)
    {
        Array<Real> arg1 = (*this)(op.upper);
        Array<Real> arg2 = (*this)(op.lower);
        return (arg1 / arg2) * t->second;
    }
    
    //find in the user defined variables
    VariableNode<Array<Real>>* v = FindVariable(op.identifier.name, op.identifier.subscript);
    if (v)
    {
        LogicalId _id = id;
        bool _exported_id = exported_id;
        id = v->id;
        exported_id = v->exported;
        Array<Real> res = (*this)(v->expression);
        id = _id;
        exported_id = _exported_id;
        if (!op.identifier.subscript.empty() && v->name.subscript != op.identifier.subscript)
            res = ArrayElementBySubscript(res, op.identifier, op.id, op.pos, op.line);
        Array<Real> arg1 = (*this)(op.upper);
        Array<Real> arg2 = (*this)(op.lower);
        return (arg1 / arg2) * res;
    }
    
    //find in the build-in variables
    BuiltinVariable* var = FindBuiltinVariable(op.identifier.name);
    if (var)
    {
        try
        {
            ArrayRealPrecisionVariable v = std::get<PrecisionVariable>(*var);
            Array<Real> arg1 = (*this)(op.upper);
            Array<Real> arg2 = (*this)(op.lower);
            return (arg1 / arg2) * (*v)(precision);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    auto* custom_unit = FindUnit(op.identifier.name, op.identifier.subscript);
    if (custom_unit)
    {
        symbols->last_unit_system = custom_unit->system;
        Array<Real> arg1 = (*this)(op.upper);
        Array<Real> arg2 = (*this)(op.lower);
        return (arg1 / arg2) * custom_unit->value;
    }

    if (op.identifier.subscript.empty() || op.identifier.subscript == U"SI")
    {
        Unit* unit = FindBuiltinUnit(op.identifier.name);
        if (unit)
        {
            symbols->last_unit_system = U"SI";
            Array<Real> arg1 = (*this)(op.upper);
            Array<Real> arg2 = (*this)(op.lower);
            return (arg1 / arg2) * Array<Real>(precision, *unit);
        }
    }

    Array<Real> val;
    if (FindBuiltinIdentifier(op.identifier.name, val))
    {
        Array<Real> arg1 = (*this)(op.upper);
        Array<Real> arg2 = (*this)(op.lower);
        return (arg1 / arg2) * val;
    }

    //there is no such an identifier
    ThrowUndeclaredVariable(op.identifier.name, op.identifier.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.identifier.name + U"' not found", op.pos, op.identifier.name.length(), op.line);
}

template<>
Array<Real> Solver<Array<Real>>::operator()(ArrayNode<Array<Real>> const& op) const
{
    CheckBreak(parser_context);
    //a nested array literal ([[a,b],[c,d]]) is a matrix, not a flat array: reject it here so that
    //the auto solver falls through to the symbolic parser which builds the matrix
    for (const auto& v : op.array)
    {
        //the elements of the literal are expressions, a nested [..] group sits inside the operand
        //variant directly or inside ExpressionNode wrappers added by parenthesized groups
        const ExpressionNode<Array<Real>>::Operand* current = &v.first;
        while (true)
        {
            if (boost::get<ArrayNode<Array<Real>>>(current))
                throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
            auto* expr = boost::get<ExpressionNode<Array<Real>>>(current);
            if (!expr)
                break;
            current = &expr->first;
        }
    }
    Array<Real> res;
    for (const auto& v : op.array)
    {
        CheckBreak(parser_context);
        res.Add((*this)(v));
    }
    return res;
}

template<typename Number>
Number Solver<Number>::MatrixIdentifier(const Solver<Number>& solver, IdentifierNode<Number> const& op)
{
    CheckBreak(solver.parser_context);
    solver.AddDependency(op);

    auto* temp = solver.FindTempVariable(op.name);
    if (temp)
        return temp->second;

    //find in the user defined variables
    auto* variable = solver.FindVariable(op.name, op.subscript);
    if (variable)
    {
        LogicalId saved_id = solver.id;
        bool saved_exported_id = solver.exported_id;
        solver.id = variable->id;
        solver.exported_id = variable->exported;
        try
        {
            Number res = solver(variable->expression);
            solver.id = saved_id;
            solver.exported_id = saved_exported_id;
            //a subscript that is not part of the variable's own identity selects a single element
            if (!op.subscript.empty() && variable->name.subscript != op.subscript)
                res = solver.MatrixElementBySubscript(res, op, op.id, op.pos, op.line);
            return res;
        }
        catch (...)
        {
            solver.id = saved_id;
            solver.exported_id = saved_exported_id;
            throw;
        }
    }

    //find in the build-in variables
    auto* builtin_variable = solver.FindBuiltinVariable(op.name);
    if (builtin_variable)
    {
        try
        {
            typename Solver<Number>::PrecisionVariable variable_function = std::get<typename Solver<Number>::PrecisionVariable>(*builtin_variable);
            return (*variable_function)(solver.precision);
        }
        catch (const std::bad_variant_access&)
        {
        }
        try
        {
            typename Solver<Number>::ComplexPrecisionVariable variable_function =
                std::get<typename Solver<Number>::ComplexPrecisionVariable>(*builtin_variable);
            return (*variable_function)(solver.precision, solver.default_angle_measure);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    if constexpr (std::is_same_v<Number, Matrix<Complex>>)
    {
        if (op.name == solver.im)
        {
            Complex element(MathHelper::ToBitPrecision(solver.precision), 0, 1);
            Number res;
            res.Resize(1, 1, element);
            return res;
        }
    }

    //there is no such an identifier
    solver.ThrowUndeclaredVariable(op.name, op.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.name + U"' not found", op.pos, op.name.length(), op.line);
}

template<typename Number>
Number Solver<Number>::MatrixImplicitStringMul(const Solver<Number>& solver, ImplicitStringMulNode<Number> const& op)
{
    CheckBreak(solver.parser_context);
    solver.AddDependency(op.identifier);

    auto* temp = solver.FindTempVariable(op.identifier.name);
    if (temp)
        return solver(op.left) * temp->second;

    //find in the user defined variables
    auto* variable = solver.FindVariable(op.identifier.name, op.identifier.subscript);
    if (variable)
    {
        LogicalId saved_id = solver.id;
        bool saved_exported_id = solver.exported_id;
        solver.id = variable->id;
        solver.exported_id = variable->exported;
        try
        {
            Number res = solver(variable->expression);
            solver.id = saved_id;
            solver.exported_id = saved_exported_id;
            if (!op.identifier.subscript.empty() && variable->name.subscript != op.identifier.subscript)
                res = solver.MatrixElementBySubscript(res, op.identifier, op.id, op.pos, op.line);
            return solver(op.left) * res;
        }
        catch (...)
        {
            solver.id = saved_id;
            solver.exported_id = saved_exported_id;
            throw;
        }
    }

    //find in the build-in variables
    auto* builtin_variable = solver.FindBuiltinVariable(op.identifier.name);
    if (builtin_variable)
    {
        try
        {
            typename Solver<Number>::PrecisionVariable variable_function = std::get<typename Solver<Number>::PrecisionVariable>(*builtin_variable);
            return solver(op.left) * (*variable_function)(solver.precision);
        }
        catch (const std::bad_variant_access&)
        {
        }
        try
        {
            typename Solver<Number>::ComplexPrecisionVariable variable_function =
                std::get<typename Solver<Number>::ComplexPrecisionVariable>(*builtin_variable);
            return solver(op.left) * (*variable_function)(solver.precision, solver.default_angle_measure);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    if constexpr (std::is_same_v<Number, Matrix<Complex>>)
    {
        if (op.identifier.name == solver.im)
        {
            Complex element(MathHelper::ToBitPrecision(solver.precision), 0, 1);
            Number imaginary_unit;
            imaginary_unit.Resize(1, 1, element);
            return solver(op.left) * imaginary_unit;
        }
    }

    //there is no such an identifier
    solver.ThrowUndeclaredVariable(op.identifier.name, op.identifier.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.identifier.name + U"' not found", op.pos,
        op.identifier.name.length(), op.line);
}

template<typename Number>
Number Solver<Number>::MatrixImplicitDivMul(const Solver<Number>& solver, ImplicitDivMulNode<Number> const& op)
{
    CheckBreak(solver.parser_context);
    solver.AddDependency(op.identifier);

    auto* temp = solver.FindTempVariable(op.identifier.name);
    if (temp)
        return solver(op.upper) / solver(op.lower) * temp->second;

    //find in the user defined variables
    auto* variable = solver.FindVariable(op.identifier.name, op.identifier.subscript);
    if (variable)
    {
        LogicalId saved_id = solver.id;
        bool saved_exported_id = solver.exported_id;
        solver.id = variable->id;
        solver.exported_id = variable->exported;
        try
        {
            Number res = solver(variable->expression);
            solver.id = saved_id;
            solver.exported_id = saved_exported_id;
            if (!op.identifier.subscript.empty() && variable->name.subscript != op.identifier.subscript)
                res = solver.MatrixElementBySubscript(res, op.identifier, op.id, op.pos, op.line);
            return solver(op.upper) / solver(op.lower) * res;
        }
        catch (...)
        {
            solver.id = saved_id;
            solver.exported_id = saved_exported_id;
            throw;
        }
    }

    //find in the build-in variables
    auto* builtin_variable = solver.FindBuiltinVariable(op.identifier.name);
    if (builtin_variable)
    {
        try
        {
            typename Solver<Number>::PrecisionVariable variable_function = std::get<typename Solver<Number>::PrecisionVariable>(*builtin_variable);
            return solver(op.upper) / solver(op.lower) * (*variable_function)(solver.precision);
        }
        catch (const std::bad_variant_access&)
        {
        }
        try
        {
            typename Solver<Number>::ComplexPrecisionVariable variable_function =
                std::get<typename Solver<Number>::ComplexPrecisionVariable>(*builtin_variable);
            return solver(op.upper) / solver(op.lower) * (*variable_function)(solver.precision, solver.default_angle_measure);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    if constexpr (std::is_same_v<Number, Matrix<Complex>>)
    {
        if (op.identifier.name == solver.im)
        {
            Complex element(MathHelper::ToBitPrecision(solver.precision), 0, 1);
            Number imaginary_unit;
            imaginary_unit.Resize(1, 1, element);
            return solver(op.upper) / solver(op.lower) * imaginary_unit;
        }
    }

    //there is no such an identifier
    solver.ThrowUndeclaredVariable(op.identifier.name, op.identifier.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.identifier.name + U"' not found", op.pos,
        op.identifier.name.length(), op.line);
}

template<typename Number>
Number Solver<Number>::MatrixOperation(const Solver<Number>& solver, OperationNode<Number> const& op)
{
    CheckBreak(solver.parser_context);

    Number right = boost::apply_visitor(solver, op.operand);

    try
    {
        //calculate the operation
        switch (op.op)
        {
        case U'+':
            return solver.left_value + right;
        case U'-':
            return solver.left_value - right;
        case U'*':
            return solver.left_value * right;
        case U'/':
            return solver.left_value / right;
        }
    }
    catch (MathException e)
    {
        throw MathException(e.id, e.ex_id, op.pos, op.line);
    }

    throw SyntaxException(op.id, SyntaxError, op.pos, 1, op.line);
}

template<typename Number>
Number Solver<Number>::MatrixUnaryOperation(const Solver<Number>& solver, UnaryOperationNode<Number> const& op)
{
    CheckBreak(solver.parser_context);

    Number right = boost::apply_visitor(solver, op.operand);
    switch (op.op)
    {
    case U'+':
        return right;
    case U'-':
        return -right;
    }
    throw SyntaxException(op.id, SyntaxError, op.pos, 1, op.line);
}

template<typename Number>
VariableNode<Number>* Solver<Number>::MatrixFindVariable(const Solver<Number>& solver, const std::u32string& name, const std::u32string& subscript)
{
    for (int i = (int)solver.symbols->variables.size() - 1; i >= 0; --i)
    {
        auto& var = solver.symbols->variables[i];
        if ((solver.exported_id || IsLess(var.id, solver.id)) && var.name.name == name)
        {
            if (var.name.subscript == subscript)
                return &var;
            if (!var.name.subscript.empty())
                continue;
            return &var;
        }
    }

    if (solver.FindTempVariable(subscript))
        return solver.FindExportVariable(name, U"");
    return solver.FindExportVariable(name, subscript);
}

template<>
Matrix<Real> Solver<Matrix<Real>>::operator()(UnaryOperationNode<Matrix<Real>> const& op) const
{
    return MatrixUnaryOperation(*this, op);
}

template<>
Matrix<Real> Solver<Matrix<Real>>::operator()(OperationNode<Matrix<Real>> const& op) const
{
    return MatrixOperation(*this, op);
}

template<>
Matrix<Real> Solver<Matrix<Real>>::operator()(PostfixOperationNode<Matrix<Real>> const& op) const
{
    throw SyntaxException(op.id, SyntaxError, op.pos, 1, op.line);
}

template<>
Matrix<Real> Solver<Matrix<Real>>::operator()(FunctionCallNode<Matrix<Real>> const& op) const
{
    return FunctionCall(op);
}

template<>
Matrix<Real> Solver<Matrix<Real>>::operator()(FunctionCallStringNode<Matrix<Real>> const& op) const
{
    //there is no such a function
    ThrowUndeclaredFunction(op.name.name);
    throw SyntaxException(op.id, UnknownIdentifier, op.pos, op.name.name.length(), op.line);
}

template<>
Matrix<Real> Solver<Matrix<Real>>::operator()(NoFencesFunctionCallNode<Matrix<Real>> const& op) const
{
    return NoFencesFunctionCall(op);
}

template<>
Matrix<Real> Solver<Matrix<Real>>::operator()(IdentifierNode<Matrix<Real>> const& op) const
{
    return MatrixIdentifier(*this, op);
}

template<>
Matrix<Real> Solver<Matrix<Real>>::operator()(ImplicitStringMulNode<Matrix<Real>> const& op) const
{
    return MatrixImplicitStringMul(*this, op);
}

template<>
Matrix<Real> Solver<Matrix<Real>>::operator()(ImplicitDivMulNode<Matrix<Real>> const& op) const
{
    return MatrixImplicitDivMul(*this, op);
}

template<>
Matrix<Rational> Solver<Matrix<Rational>>::operator()(UnaryOperationNode<Matrix<Rational>> const& op) const
{
    return MatrixUnaryOperation(*this, op);
}

template<>
Matrix<Rational> Solver<Matrix<Rational>>::operator()(OperationNode<Matrix<Rational>> const& op) const
{
    return MatrixOperation(*this, op);
}

template<>
Matrix<Rational> Solver<Matrix<Rational>>::operator()(PostfixOperationNode<Matrix<Rational>> const& op) const
{
    throw SyntaxException(op.id, SyntaxError, op.pos, 1, op.line);
}

template<>
Matrix<Rational> Solver<Matrix<Rational>>::operator()(FunctionCallNode<Matrix<Rational>> const& op) const
{
    return FunctionCall(op);
}

template<>
Matrix<Rational> Solver<Matrix<Rational>>::operator()(FunctionCallStringNode<Matrix<Rational>> const& op) const
{
    //there is no such a function
    ThrowUndeclaredFunction(op.name.name);
    throw SyntaxException(op.id, UnknownIdentifier, op.pos, op.name.name.length(), op.line);
}

template<>
Matrix<Rational> Solver<Matrix<Rational>>::operator()(NoFencesFunctionCallNode<Matrix<Rational>> const& op) const
{
    return NoFencesFunctionCall(op);
}

template<>
Matrix<Rational> Solver<Matrix<Rational>>::operator()(IdentifierNode<Matrix<Rational>> const& op) const
{
    return MatrixIdentifier(*this, op);
}

template<>
Matrix<Rational> Solver<Matrix<Rational>>::operator()(ImplicitStringMulNode<Matrix<Rational>> const& op) const
{
    return MatrixImplicitStringMul(*this, op);
}

template<>
Matrix<Rational> Solver<Matrix<Rational>>::operator()(ImplicitDivMulNode<Matrix<Rational>> const& op) const
{
    return MatrixImplicitDivMul(*this, op);
}

template<>
Matrix<Complex> Solver<Matrix<Complex>>::operator()(UnaryOperationNode<Matrix<Complex>> const& op) const
{
    return MatrixUnaryOperation(*this, op);
}

template<>
Matrix<Complex> Solver<Matrix<Complex>>::operator()(OperationNode<Matrix<Complex>> const& op) const
{
    return MatrixOperation(*this, op);
}

template<>
Matrix<Complex> Solver<Matrix<Complex>>::operator()(PostfixOperationNode<Matrix<Complex>> const& op) const
{
    throw SyntaxException(op.id, SyntaxError, op.pos, 1, op.line);
}

template<>
Matrix<Complex> Solver<Matrix<Complex>>::operator()(FunctionCallNode<Matrix<Complex>> const& op) const
{
    return FunctionCall(op);
}

template<>
Matrix<Complex> Solver<Matrix<Complex>>::operator()(FunctionCallStringNode<Matrix<Complex>> const& op) const
{
    //there is no such a function
    ThrowUndeclaredFunction(op.name.name);
    throw SyntaxException(op.id, UnknownIdentifier, op.pos, op.name.name.length(), op.line);
}

template<>
Matrix<Complex> Solver<Matrix<Complex>>::operator()(NoFencesFunctionCallNode<Matrix<Complex>> const& op) const
{
    return NoFencesFunctionCall(op);
}

template<>
Matrix<Complex> Solver<Matrix<Complex>>::operator()(IdentifierNode<Matrix<Complex>> const& op) const
{
    return MatrixIdentifier(*this, op);
}

template<>
Matrix<Complex> Solver<Matrix<Complex>>::operator()(ImplicitStringMulNode<Matrix<Complex>> const& op) const
{
    return MatrixImplicitStringMul(*this, op);
}

template<>
Matrix<Complex> Solver<Matrix<Complex>>::operator()(ImplicitDivMulNode<Matrix<Complex>> const& op) const
{
    return MatrixImplicitDivMul(*this, op);
}

template<>
VariableNode<Matrix<Real>>* Solver<Matrix<Real>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const
{
    return MatrixFindVariable(*this, name, subscript);
}

template<>
VariableNode<Matrix<Rational>>* Solver<Matrix<Rational>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const
{
    return MatrixFindVariable(*this, name, subscript);
}

template<>
VariableNode<Matrix<Complex>>* Solver<Matrix<Complex>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const
{
    return MatrixFindVariable(*this, name, subscript);
}

//The shared body of the identifier resolution for the vector parsers; resolves variables, the imaginary unit and vector element subscripts
template<typename Number>
Number Solver<Number>::VectorIdentifier(const Solver<Number>& solver, IdentifierNode<Number> const& op)
{
    CheckBreak(solver.parser_context);
    solver.AddDependency(op);

    auto* temp = solver.FindTempVariable(op.name);
    if (temp)
        return temp->second;

    //find in the user defined variables
    auto* variable = solver.FindVariable(op.name, op.subscript);
    if (variable)
    {
        LogicalId saved_id = solver.id;
        bool saved_exported_id = solver.exported_id;
        solver.id = variable->id;
        solver.exported_id = variable->exported;
        try
        {
            Number res = solver(variable->expression);
            solver.id = saved_id;
            solver.exported_id = saved_exported_id;
            //a subscript that is not part of the variable's own identity selects a single element
            if (!op.subscript.empty() && variable->name.subscript != op.subscript)
                res = solver.VectorElementBySubscript(res, op, op.id, op.pos, op.line);
            return res;
        }
        catch (...)
        {
            solver.id = saved_id;
            solver.exported_id = saved_exported_id;
            throw;
        }
    }

    //find in the build-in variables
    auto* builtin_variable = solver.FindBuiltinVariable(op.name);
    if (builtin_variable)
    {
        try
        {
            typename Solver<Number>::PrecisionVariable variable_function = std::get<typename Solver<Number>::PrecisionVariable>(*builtin_variable);
            return (*variable_function)(solver.precision);
        }
        catch (const std::bad_variant_access&)
        {
        }
        try
        {
            typename Solver<Number>::ComplexPrecisionVariable variable_function =
                std::get<typename Solver<Number>::ComplexPrecisionVariable>(*builtin_variable);
            return (*variable_function)(solver.precision, solver.default_angle_measure);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    if constexpr (std::is_same_v<Number, Vector<Complex>>)
    {
        if (op.name == solver.im)
        {
            Complex element(MathHelper::ToBitPrecision(solver.precision), 0, 1);
            Number res(element);
            return res;
        }
    }

    //there is no such an identifier
    solver.ThrowUndeclaredVariable(op.name, op.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.name + U"' not found", op.pos, op.name.length(), op.line);
}

//The shared body of the implicit string multiplication (2A, 2A{0,1}) for the vector parsers
template<typename Number>
Number Solver<Number>::VectorImplicitStringMul(const Solver<Number>& solver, ImplicitStringMulNode<Number> const& op)
{
    CheckBreak(solver.parser_context);
    solver.AddDependency(op.identifier);

    auto* temp = solver.FindTempVariable(op.identifier.name);
    if (temp)
        return solver(op.left) * temp->second;

    //find in the user defined variables
    auto* variable = solver.FindVariable(op.identifier.name, op.identifier.subscript);
    if (variable)
    {
        LogicalId saved_id = solver.id;
        bool saved_exported_id = solver.exported_id;
        solver.id = variable->id;
        solver.exported_id = variable->exported;
        try
        {
            Number res = solver(variable->expression);
            solver.id = saved_id;
            solver.exported_id = saved_exported_id;
            if (!op.identifier.subscript.empty() && variable->name.subscript != op.identifier.subscript)
                res = solver.VectorElementBySubscript(res, op.identifier, op.id, op.pos, op.line);
            return solver(op.left) * res;
        }
        catch (...)
        {
            solver.id = saved_id;
            solver.exported_id = saved_exported_id;
            throw;
        }
    }

    //find in the build-in variables
    auto* builtin_variable = solver.FindBuiltinVariable(op.identifier.name);
    if (builtin_variable)
    {
        try
        {
            typename Solver<Number>::PrecisionVariable variable_function = std::get<typename Solver<Number>::PrecisionVariable>(*builtin_variable);
            return solver(op.left) * (*variable_function)(solver.precision);
        }
        catch (const std::bad_variant_access&)
        {
        }
        try
        {
            typename Solver<Number>::ComplexPrecisionVariable variable_function =
                std::get<typename Solver<Number>::ComplexPrecisionVariable>(*builtin_variable);
            return solver(op.left) * (*variable_function)(solver.precision, solver.default_angle_measure);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    if constexpr (std::is_same_v<Number, Vector<Complex>>)
    {
        if (op.identifier.name == solver.im)
        {
            Complex element(MathHelper::ToBitPrecision(solver.precision), 0, 1);
            Number imaginary_unit(element);
            return solver(op.left) * imaginary_unit;
        }
    }

    //there is no such an identifier
    solver.ThrowUndeclaredVariable(op.identifier.name, op.identifier.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.identifier.name + U"' not found", op.pos,
        op.identifier.name.length(), op.line);
}

//The shared body of the implicit division multiplication ((a)/(b)A) for the vector parsers
template<typename Number>
Number Solver<Number>::VectorImplicitDivMul(const Solver<Number>& solver, ImplicitDivMulNode<Number> const& op)
{
    CheckBreak(solver.parser_context);
    solver.AddDependency(op.identifier);

    auto* temp = solver.FindTempVariable(op.identifier.name);
    if (temp)
        return solver(op.upper) / solver(op.lower) * temp->second;

    //find in the user defined variables
    auto* variable = solver.FindVariable(op.identifier.name, op.identifier.subscript);
    if (variable)
    {
        LogicalId saved_id = solver.id;
        bool saved_exported_id = solver.exported_id;
        solver.id = variable->id;
        solver.exported_id = variable->exported;
        try
        {
            Number res = solver(variable->expression);
            solver.id = saved_id;
            solver.exported_id = saved_exported_id;
            if (!op.identifier.subscript.empty() && variable->name.subscript != op.identifier.subscript)
                res = solver.VectorElementBySubscript(res, op.identifier, op.id, op.pos, op.line);
            return solver(op.upper) / solver(op.lower) * res;
        }
        catch (...)
        {
            solver.id = saved_id;
            solver.exported_id = saved_exported_id;
            throw;
        }
    }

    //find in the build-in variables
    auto* builtin_variable = solver.FindBuiltinVariable(op.identifier.name);
    if (builtin_variable)
    {
        try
        {
            typename Solver<Number>::PrecisionVariable variable_function = std::get<typename Solver<Number>::PrecisionVariable>(*builtin_variable);
            return solver(op.upper) / solver(op.lower) * (*variable_function)(solver.precision);
        }
        catch (const std::bad_variant_access&)
        {
        }
        try
        {
            typename Solver<Number>::ComplexPrecisionVariable variable_function =
                std::get<typename Solver<Number>::ComplexPrecisionVariable>(*builtin_variable);
            return solver(op.upper) / solver(op.lower) * (*variable_function)(solver.precision, solver.default_angle_measure);
        }
        catch (const std::bad_variant_access&)
        {
        }
    }

    if constexpr (std::is_same_v<Number, Vector<Complex>>)
    {
        if (op.identifier.name == solver.im)
        {
            Complex element(MathHelper::ToBitPrecision(solver.precision), 0, 1);
            Number imaginary_unit(element);
            return solver(op.upper) / solver(op.lower) * imaginary_unit;
        }
    }

    //there is no such an identifier
    solver.ThrowUndeclaredVariable(op.identifier.name, op.identifier.subscript);
    throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.identifier.name + U"' not found", op.pos,
        op.identifier.name.length(), op.line);
}

//The shared body of the arithmetic operation for the vector parsers
template<typename Number>
Number Solver<Number>::VectorOperation(const Solver<Number>& solver, OperationNode<Number> const& op)
{
    CheckBreak(solver.parser_context);

    Number right = boost::apply_visitor(solver, op.operand);

    try
    {
        //calculate the operation
        switch (op.op)
        {
        case U'+':
            return solver.left_value + right;
        case U'-':
            return solver.left_value - right;
        case U'*':
            return solver.left_value * right;
        case U'/':
            return solver.left_value / right;
        }
    }
    catch (MathException e)
    {
        throw MathException(e.id, e.ex_id, op.pos, op.line);
    }

    throw SyntaxException(op.id, SyntaxError, op.pos, 1, op.line);
}

//The shared body of the unary operation for the vector parsers
template<typename Number>
Number Solver<Number>::VectorUnaryOperation(const Solver<Number>& solver, UnaryOperationNode<Number> const& op)
{
    CheckBreak(solver.parser_context);

    Number right = boost::apply_visitor(solver, op.operand);
    switch (op.op)
    {
    case U'+':
        return right;
    case U'-':
        return -right;
    }
    throw SyntaxException(op.id, SyntaxError, op.pos, 1, op.line);
}

//The shared body of the variable lookup for the vector parsers; an access with a subscript falls back to the variable declared without one
template<typename Number>
VariableNode<Number>* Solver<Number>::VectorFindVariable(const Solver<Number>& solver, const std::u32string& name, const std::u32string& subscript)
{
    for (int i = (int)solver.symbols->variables.size() - 1; i >= 0; --i)
    {
        auto& var = solver.symbols->variables[i];
        if ((solver.exported_id || IsLess(var.id, solver.id)) && var.name.name == name)
        {
            if (var.name.subscript == subscript)
                return &var;
            if (!var.name.subscript.empty())
                continue;
            return &var;
        }
    }

    if (solver.FindTempVariable(subscript))
        return solver.FindExportVariable(name, U"");
    return solver.FindExportVariable(name, subscript);
}

template<>
Vector<Real> Solver<Vector<Real>>::operator()(UnaryOperationNode<Vector<Real>> const& op) const
{
    return VectorUnaryOperation(*this, op);
}

template<>
Vector<Real> Solver<Vector<Real>>::operator()(OperationNode<Vector<Real>> const& op) const
{
    return VectorOperation(*this, op);
}

template<>
Vector<Real> Solver<Vector<Real>>::operator()(PostfixOperationNode<Vector<Real>> const& op) const
{
    throw SyntaxException(op.id, SyntaxError, op.pos, 1, op.line);
}

template<>
Vector<Real> Solver<Vector<Real>>::operator()(FunctionCallNode<Vector<Real>> const& op) const
{
    return FunctionCall(op);
}

template<>
Vector<Real> Solver<Vector<Real>>::operator()(FunctionCallStringNode<Vector<Real>> const& op) const
{
    //there is no such a function
    ThrowUndeclaredFunction(op.name.name);
    throw SyntaxException(op.id, UnknownIdentifier, op.pos, op.name.name.length(), op.line);
}

template<>
Vector<Real> Solver<Vector<Real>>::operator()(NoFencesFunctionCallNode<Vector<Real>> const& op) const
{
    return NoFencesFunctionCall(op);
}

template<>
Vector<Real> Solver<Vector<Real>>::operator()(IdentifierNode<Vector<Real>> const& op) const
{
    return VectorIdentifier(*this, op);
}

template<>
Vector<Real> Solver<Vector<Real>>::operator()(ImplicitStringMulNode<Vector<Real>> const& op) const
{
    return VectorImplicitStringMul(*this, op);
}

template<>
Vector<Real> Solver<Vector<Real>>::operator()(ImplicitDivMulNode<Vector<Real>> const& op) const
{
    return VectorImplicitDivMul(*this, op);
}

template<>
Vector<Rational> Solver<Vector<Rational>>::operator()(UnaryOperationNode<Vector<Rational>> const& op) const
{
    return VectorUnaryOperation(*this, op);
}

template<>
Vector<Rational> Solver<Vector<Rational>>::operator()(OperationNode<Vector<Rational>> const& op) const
{
    return VectorOperation(*this, op);
}

template<>
Vector<Rational> Solver<Vector<Rational>>::operator()(PostfixOperationNode<Vector<Rational>> const& op) const
{
    throw SyntaxException(op.id, SyntaxError, op.pos, 1, op.line);
}

template<>
Vector<Rational> Solver<Vector<Rational>>::operator()(FunctionCallNode<Vector<Rational>> const& op) const
{
    return FunctionCall(op);
}

template<>
Vector<Rational> Solver<Vector<Rational>>::operator()(FunctionCallStringNode<Vector<Rational>> const& op) const
{
    //there is no such a function
    ThrowUndeclaredFunction(op.name.name);
    throw SyntaxException(op.id, UnknownIdentifier, op.pos, op.name.name.length(), op.line);
}

template<>
Vector<Rational> Solver<Vector<Rational>>::operator()(NoFencesFunctionCallNode<Vector<Rational>> const& op) const
{
    return NoFencesFunctionCall(op);
}

template<>
Vector<Rational> Solver<Vector<Rational>>::operator()(IdentifierNode<Vector<Rational>> const& op) const
{
    return VectorIdentifier(*this, op);
}

template<>
Vector<Rational> Solver<Vector<Rational>>::operator()(ImplicitStringMulNode<Vector<Rational>> const& op) const
{
    return VectorImplicitStringMul(*this, op);
}

template<>
Vector<Rational> Solver<Vector<Rational>>::operator()(ImplicitDivMulNode<Vector<Rational>> const& op) const
{
    return VectorImplicitDivMul(*this, op);
}

template<>
Vector<Complex> Solver<Vector<Complex>>::operator()(UnaryOperationNode<Vector<Complex>> const& op) const
{
    return VectorUnaryOperation(*this, op);
}

template<>
Vector<Complex> Solver<Vector<Complex>>::operator()(OperationNode<Vector<Complex>> const& op) const
{
    return VectorOperation(*this, op);
}

template<>
Vector<Complex> Solver<Vector<Complex>>::operator()(PostfixOperationNode<Vector<Complex>> const& op) const
{
    throw SyntaxException(op.id, SyntaxError, op.pos, 1, op.line);
}

template<>
Vector<Complex> Solver<Vector<Complex>>::operator()(FunctionCallNode<Vector<Complex>> const& op) const
{
    return FunctionCall(op);
}

template<>
Vector<Complex> Solver<Vector<Complex>>::operator()(FunctionCallStringNode<Vector<Complex>> const& op) const
{
    //there is no such a function
    ThrowUndeclaredFunction(op.name.name);
    throw SyntaxException(op.id, UnknownIdentifier, op.pos, op.name.name.length(), op.line);
}

template<>
Vector<Complex> Solver<Vector<Complex>>::operator()(NoFencesFunctionCallNode<Vector<Complex>> const& op) const
{
    return NoFencesFunctionCall(op);
}

template<>
Vector<Complex> Solver<Vector<Complex>>::operator()(IdentifierNode<Vector<Complex>> const& op) const
{
    return VectorIdentifier(*this, op);
}

template<>
Vector<Complex> Solver<Vector<Complex>>::operator()(ImplicitStringMulNode<Vector<Complex>> const& op) const
{
    return VectorImplicitStringMul(*this, op);
}

template<>
Vector<Complex> Solver<Vector<Complex>>::operator()(ImplicitDivMulNode<Vector<Complex>> const& op) const
{
    return VectorImplicitDivMul(*this, op);
}

template<>
VariableNode<Vector<Real>>* Solver<Vector<Real>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const
{
    return VectorFindVariable(*this, name, subscript);
}

template<>
VariableNode<Vector<Rational>>* Solver<Vector<Rational>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const
{
    return VectorFindVariable(*this, name, subscript);
}

template<>
VariableNode<Vector<Complex>>* Solver<Vector<Complex>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const
{
    return VectorFindVariable(*this, name, subscript);
}

template<>
Integer Solver<Integer>::operator()(ScriptNode<Integer> const& script, LogicalId _id, AngleMeasure _default_angle_measure,
    AngleMeasure _result_angle_measure, int _precision, Dependencies* _dependencies) const
{
    if (script.list.empty())
        throw SyntaxException(_id, ParserExceptionCode::ExpressionExpected, -1, 0, -1);
    
    id = _id;
    dependencies = _dependencies;
    
    Integer res;

    //calculate all the script nodes
    BOOST_FOREACH(typename ScriptNode<Integer>::Operand const& op, script.list)
    {
        CheckBreak(parser_context);
        res = boost::apply_visitor(*this, op);
    }

    return res;
}

template<>
Rational Solver<Rational>::operator()(ScriptNode<Rational> const& script, LogicalId _id, AngleMeasure _default_angle_measure, 
    AngleMeasure _result_angle_measure, int _precision, Dependencies* _dependencies) const
{
    if (script.list.empty())
        throw SyntaxException(_id, ParserExceptionCode::ExpressionExpected, -1, 0, -1);
    
    id = _id;
    dependencies = _dependencies;
   
    Rational res;

    //calculate all the script nodes
    BOOST_FOREACH(typename ScriptNode<Rational>::Operand const& op, script.list)
    {
        CheckBreak(parser_context);
        res = boost::apply_visitor(*this, op);
    }

    return res;
}

template<>
Complex Solver<Complex>::operator()(ScriptNode<Complex> const& script, LogicalId _id, AngleMeasure _default_angle_measure, 
    AngleMeasure _result_angle_measure, int _precision, Dependencies* _dependencies) const
{
    if (script.list.empty())
        throw SyntaxException(_id, ParserExceptionCode::ExpressionExpected, -1, 0, -1);
    
    id = _id;
    dependencies = _dependencies;
    default_angle_measure = _default_angle_measure;
    result_angle_measure = _result_angle_measure;
    if (_precision != -1)
        precision = _precision;

    Complex res;
    //calculate all the script nodes
    BOOST_FOREACH(typename ScriptNode<Complex>::Operand const& op, script.list)
    {
        CheckBreak(parser_context);
        res = boost::apply_visitor(*this, op);
    }
    
    if (res.GetAngleMeasure() != AngleMeasure::None)
    {
        switch (result_angle_measure)
        {
        case AngleMeasure::Radian:
            return res.ToRadian();
        case AngleMeasure::Degree:
            return res.ToDegree();
        case AngleMeasure::Grad:
            return res.ToGrad();
        case AngleMeasure::None:
            break;
        }
    }
    return res;
}

template<>
Array<Real> Solver<Array<Real>>::operator()(ScriptNode<Array<Real>> const& script, LogicalId _id, AngleMeasure _default_angle_measure, 
    AngleMeasure _result_angle_measure, int _precision, Dependencies* _dependencies) const
{
    if (script.list.empty())
        throw SyntaxException(_id, ParserExceptionCode::ExpressionExpected, -1, 0, -1);
    
    id = _id;
    dependencies = _dependencies;
    default_angle_measure = _default_angle_measure;
    result_angle_measure = _result_angle_measure;
    if (_precision != -1)
        precision = _precision;

    Array<Real> res;
    //calculate all the script nodes
    BOOST_FOREACH(typename ScriptNode<Array<Real>>::Operand const& op, script.list)
    {
        CheckBreak(parser_context);
        res = boost::apply_visitor(*this, op);
    }
    
    if (res.GetAngleMeasure() != AngleMeasure::None)
    {
        switch (result_angle_measure)
        {
        case AngleMeasure::Radian:
            return res.ToRadian();
        case AngleMeasure::Degree:
            return res.ToDegree();
        case AngleMeasure::Grad:
            return res.ToGrad();
        case AngleMeasure::None:
            break;
        }
    }
    return res;
}

template<>
Real Solver<Real>::GetSuitableUnit(const LogicalId _id, const Real& val, const std::u32string& system, const bool buildin) const
{
    return GetSuitableUnitImpl(_id, val, system, buildin);
}

template<>
Rational Solver<Rational>::GetSuitableUnit(const LogicalId _id, const Rational& val, const std::u32string& system, const bool buildin) const
{
    return GetSuitableUnitImpl(_id, val, system, buildin);
}

template<>
Integer Solver<Integer>::GetSuitableUnit(const LogicalId _id, const Integer& val, const std::u32string& system, const bool buildin) const
{
    return val;
}

template<>
Complex Solver<Complex>::GetSuitableUnit(const LogicalId _id, const Complex& val, const std::u32string& system, const bool buildin) const
{
    throw MathException(id, ParserExceptionCode::CannotCastToUnit);
}

template<>
Symbolic<Real> Solver<Symbolic<Real>>::GetSuitableUnit(const LogicalId _id, const Symbolic<Real>& val, const std::u32string& system, const bool buildin) const
{
    throw MathException(id, ParserExceptionCode::CannotCastToUnit);
}

template<>
Real Solver<Real>::CastToUnit(const LogicalId id, const Real& val, const Unit& unit) const
{
    return CastToUnitImpl(id, val, unit);
}

template<>
Rational Solver<Rational>::CastToUnit(const LogicalId id, const Rational& val, const Unit& unit) const
{
    return CastToUnitImpl(id, val, unit);
}

template<>
Integer Solver<Integer>::CastToUnit(const LogicalId id, const Integer& val, const Unit& unit) const
{
    throw MathException(id, ParserExceptionCode::CannotCastToUnit);
}

template<>
Complex Solver<Complex>::CastToUnit(const LogicalId id, const Complex& val, const Unit& unit) const
{
    throw MathException(id, ParserExceptionCode::CannotCastToUnit);
}

template<>
Symbolic<Real> Solver<Symbolic<Real>>::CastToUnit(const LogicalId id, const Symbolic<Real>& val, const Unit& unit) const
{
    throw MathException(id, ParserExceptionCode::CannotCastToUnit);
}

template<>
void Solver<Symbolic<Rational>>::FillBuiltinOperations()
{
    if (!symbols->builtin_operations.empty())
        return;
    symbols->builtin_operations.push_back(U"plus");
    symbols->builtin_operations.push_back(U"minus");
    symbols->builtin_operations.push_back(U"mul");
    symbols->builtin_operations.push_back(U"div");
    symbols->builtin_operations.push_back(U"power");
    symbols->builtin_operations.push_back(U"sqrt");
    symbols->builtin_operations.push_back(U"root");
    symbols->builtin_operations.push_back(U"sub");
    symbols->builtin_operations.push_back(U"sum");
    symbols->builtin_operations.push_back(U"prod");
    FillBuiltinStatements();
}

template<>
Symbolic<Rational> Solver<Symbolic<Rational>>::GetSuitableUnit(const LogicalId _id, const Symbolic<Rational>& val, const std::u32string& system, const bool buildin) const
{
    throw MathException(id, ParserExceptionCode::CannotCastToUnit);
}

template<>
Symbolic<Rational> Solver<Symbolic<Rational>>::CastToUnit(const LogicalId id, const Symbolic<Rational>& val, const Unit& unit) const
{
    throw MathException(id, ParserExceptionCode::CannotCastToUnit);
}

template<>
void Solver<Symbolic<Complex>>::FillBuiltinOperations()
{
    if (!symbols->builtin_operations.empty())
        return;
    symbols->builtin_operations.push_back(U"plus");
    symbols->builtin_operations.push_back(U"minus");
    symbols->builtin_operations.push_back(U"mul");
    symbols->builtin_operations.push_back(U"div");
    symbols->builtin_operations.push_back(U"power");
    symbols->builtin_operations.push_back(U"sqrt");
    symbols->builtin_operations.push_back(U"root");
    symbols->builtin_operations.push_back(U"sub");
    symbols->builtin_operations.push_back(U"sum");
    symbols->builtin_operations.push_back(U"prod");
}

template<>
Symbolic<Complex> Solver<Symbolic<Complex>>::GetSuitableUnit(const LogicalId _id, const Symbolic<Complex>& val, const std::u32string& system, const bool buildin) const
{
    throw MathException(id, ParserExceptionCode::CannotCastToUnit);
}

template<>
Symbolic<Complex> Solver<Symbolic<Complex>>::CastToUnit(const LogicalId id, const Symbolic<Complex>& val, const Unit& unit) const
{
    throw MathException(id, ParserExceptionCode::CannotCastToUnit);
}

#ifdef _MSC_VER
//force the symbols into yutovo-calculator.lib in Windows Release build
template Real Solver<Real>::operator()(UnitNode<Real> const&) const;
template Real Solver<Real>::operator()(UnaryOperationNode<Real> const&) const;
template Real Solver<Real>::operator()(OperationNode<Real> const&) const;
template Real Solver<Real>::operator()(PostfixOperationNode<Real> const&) const;
template Real Solver<Real>::operator()(FunctionCallNode<Real> const&) const;
template Real Solver<Real>::operator()(FunctionCallStringNode<Real> const&) const;
template Real Solver<Real>::operator()(NoFencesFunctionCallNode<Real> const&) const;
template Real Solver<Real>::operator()(IdentifierNode<Real> const&) const;
template Real Solver<Real>::operator()(ImplicitStringMulNode<Real> const&) const;
template Real Solver<Real>::operator()(ImplicitDivMulNode<Real> const&) const;
template Real Solver<Real>::operator()(ScriptNode<Real> const&, LogicalId, AngleMeasure, AngleMeasure, int, Dependencies*) const;
template Array<Real> Solver<Array<Real>>::operator()(ScriptNode<Array<Real>> const&, LogicalId, AngleMeasure, AngleMeasure, int, Dependencies*) const;
template Rational Solver<Rational>::operator()(ScriptNode<Rational> const&, LogicalId, AngleMeasure, AngleMeasure, int, Dependencies*) const;
template Integer Solver<Integer>::operator()(ScriptNode<Integer> const&, LogicalId, AngleMeasure, AngleMeasure, int, Dependencies*) const;
template Complex Solver<Complex>::operator()(ScriptNode<Complex> const&, LogicalId, AngleMeasure, AngleMeasure, int, Dependencies*) const;
template void Solver<Symbolic<Rational>>::FillBuiltinOperations();
template void Solver<Symbolic<Complex>>::FillBuiltinOperations();

template Symbolic<Real> Solver<Symbolic<Real>>::operator()(PostfixOperationNode<Symbolic<Real>> const&) const;
template Symbolic<Rational> Solver<Symbolic<Rational>>::operator()(PostfixOperationNode<Symbolic<Rational>> const&) const;
template Symbolic<Complex> Solver<Symbolic<Complex>>::operator()(PostfixOperationNode<Symbolic<Complex>> const&) const;

template Matrix<Real> Solver<Matrix<Real>>::operator()(UnaryOperationNode<Matrix<Real>> const&) const;
template Matrix<Real> Solver<Matrix<Real>>::operator()(OperationNode<Matrix<Real>> const&) const;
template Matrix<Real> Solver<Matrix<Real>>::operator()(PostfixOperationNode<Matrix<Real>> const&) const;
template Matrix<Real> Solver<Matrix<Real>>::operator()(FunctionCallNode<Matrix<Real>> const&) const;
template Matrix<Real> Solver<Matrix<Real>>::operator()(FunctionCallStringNode<Matrix<Real>> const&) const;
template Matrix<Real> Solver<Matrix<Real>>::operator()(NoFencesFunctionCallNode<Matrix<Real>> const&) const;
template Matrix<Real> Solver<Matrix<Real>>::operator()(IdentifierNode<Matrix<Real>> const&) const;
template Matrix<Real> Solver<Matrix<Real>>::operator()(ImplicitStringMulNode<Matrix<Real>> const&) const;
template Matrix<Real> Solver<Matrix<Real>>::operator()(ImplicitDivMulNode<Matrix<Real>> const&) const;
template VariableNode<Matrix<Real>>* Solver<Matrix<Real>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const;

template Matrix<Rational> Solver<Matrix<Rational>>::operator()(UnaryOperationNode<Matrix<Rational>> const&) const;
template Matrix<Rational> Solver<Matrix<Rational>>::operator()(OperationNode<Matrix<Rational>> const&) const;
template Matrix<Rational> Solver<Matrix<Rational>>::operator()(PostfixOperationNode<Matrix<Rational>> const&) const;
template Matrix<Rational> Solver<Matrix<Rational>>::operator()(FunctionCallNode<Matrix<Rational>> const&) const;
template Matrix<Rational> Solver<Matrix<Rational>>::operator()(FunctionCallStringNode<Matrix<Rational>> const&) const;
template Matrix<Rational> Solver<Matrix<Rational>>::operator()(NoFencesFunctionCallNode<Matrix<Rational>> const&) const;
template Matrix<Rational> Solver<Matrix<Rational>>::operator()(IdentifierNode<Matrix<Rational>> const&) const;
template Matrix<Rational> Solver<Matrix<Rational>>::operator()(ImplicitStringMulNode<Matrix<Rational>> const&) const;
template Matrix<Rational> Solver<Matrix<Rational>>::operator()(ImplicitDivMulNode<Matrix<Rational>> const&) const;
template VariableNode<Matrix<Rational>>* Solver<Matrix<Rational>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const;

template Matrix<Complex> Solver<Matrix<Complex>>::operator()(UnaryOperationNode<Matrix<Complex>> const&) const;
template Matrix<Complex> Solver<Matrix<Complex>>::operator()(OperationNode<Matrix<Complex>> const&) const;
template Matrix<Complex> Solver<Matrix<Complex>>::operator()(PostfixOperationNode<Matrix<Complex>> const&) const;
template Matrix<Complex> Solver<Matrix<Complex>>::operator()(FunctionCallNode<Matrix<Complex>> const&) const;
template Matrix<Complex> Solver<Matrix<Complex>>::operator()(FunctionCallStringNode<Matrix<Complex>> const&) const;
template Matrix<Complex> Solver<Matrix<Complex>>::operator()(NoFencesFunctionCallNode<Matrix<Complex>> const&) const;
template Matrix<Complex> Solver<Matrix<Complex>>::operator()(IdentifierNode<Matrix<Complex>> const&) const;
template Matrix<Complex> Solver<Matrix<Complex>>::operator()(ImplicitStringMulNode<Matrix<Complex>> const&) const;
template Matrix<Complex> Solver<Matrix<Complex>>::operator()(ImplicitDivMulNode<Matrix<Complex>> const&) const;
template VariableNode<Matrix<Complex>>* Solver<Matrix<Complex>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const;

template Vector<Real> Solver<Vector<Real>>::operator()(UnaryOperationNode<Vector<Real>> const&) const;
template Vector<Real> Solver<Vector<Real>>::operator()(OperationNode<Vector<Real>> const&) const;
template Vector<Real> Solver<Vector<Real>>::operator()(PostfixOperationNode<Vector<Real>> const&) const;
template Vector<Real> Solver<Vector<Real>>::operator()(FunctionCallNode<Vector<Real>> const&) const;
template Vector<Real> Solver<Vector<Real>>::operator()(FunctionCallStringNode<Vector<Real>> const&) const;
template Vector<Real> Solver<Vector<Real>>::operator()(NoFencesFunctionCallNode<Vector<Real>> const&) const;
template Vector<Real> Solver<Vector<Real>>::operator()(IdentifierNode<Vector<Real>> const&) const;
template Vector<Real> Solver<Vector<Real>>::operator()(ImplicitStringMulNode<Vector<Real>> const&) const;
template Vector<Real> Solver<Vector<Real>>::operator()(ImplicitDivMulNode<Vector<Real>> const&) const;
template VariableNode<Vector<Real>>* Solver<Vector<Real>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const;

template Vector<Rational> Solver<Vector<Rational>>::operator()(UnaryOperationNode<Vector<Rational>> const&) const;
template Vector<Rational> Solver<Vector<Rational>>::operator()(OperationNode<Vector<Rational>> const&) const;
template Vector<Rational> Solver<Vector<Rational>>::operator()(PostfixOperationNode<Vector<Rational>> const&) const;
template Vector<Rational> Solver<Vector<Rational>>::operator()(FunctionCallNode<Vector<Rational>> const&) const;
template Vector<Rational> Solver<Vector<Rational>>::operator()(FunctionCallStringNode<Vector<Rational>> const&) const;
template Vector<Rational> Solver<Vector<Rational>>::operator()(NoFencesFunctionCallNode<Vector<Rational>> const&) const;
template Vector<Rational> Solver<Vector<Rational>>::operator()(IdentifierNode<Vector<Rational>> const&) const;
template Vector<Rational> Solver<Vector<Rational>>::operator()(ImplicitStringMulNode<Vector<Rational>> const&) const;
template Vector<Rational> Solver<Vector<Rational>>::operator()(ImplicitDivMulNode<Vector<Rational>> const&) const;
template VariableNode<Vector<Rational>>* Solver<Vector<Rational>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const;

template Vector<Complex> Solver<Vector<Complex>>::operator()(UnaryOperationNode<Vector<Complex>> const&) const;
template Vector<Complex> Solver<Vector<Complex>>::operator()(OperationNode<Vector<Complex>> const&) const;
template Vector<Complex> Solver<Vector<Complex>>::operator()(PostfixOperationNode<Vector<Complex>> const&) const;
template Vector<Complex> Solver<Vector<Complex>>::operator()(FunctionCallNode<Vector<Complex>> const&) const;
template Vector<Complex> Solver<Vector<Complex>>::operator()(FunctionCallStringNode<Vector<Complex>> const&) const;
template Vector<Complex> Solver<Vector<Complex>>::operator()(NoFencesFunctionCallNode<Vector<Complex>> const&) const;
template Vector<Complex> Solver<Vector<Complex>>::operator()(IdentifierNode<Vector<Complex>> const&) const;
template Vector<Complex> Solver<Vector<Complex>>::operator()(ImplicitStringMulNode<Vector<Complex>> const&) const;
template Vector<Complex> Solver<Vector<Complex>>::operator()(ImplicitDivMulNode<Vector<Complex>> const&) const;
template VariableNode<Vector<Complex>>* Solver<Vector<Complex>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const;
#endif

}
