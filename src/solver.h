/*
 * Yutovo Calculator
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#ifndef SOLVER_H
#define SOLVER_H

#include "ast.h"
#include "script.h"
#include "utils.h"
#include "export.h"
#include "giac_utils.h"
#include "expression.h"
#include "matrix.h"
#include <chrono>
#include <functional>
#include <variant>
#include <set>
#include <vector>
#include <type_traits>

namespace yutovo_calculator
{

using namespace std::chrono;

typedef Integer (*IntegerUnaryFunc)(const Integer &num);
typedef Integer (*IntegerBinaryFunc)(const Integer& num1, const Integer& num2);
typedef Integer (*IntegerStringFunc)(const std::u32string& str);
typedef Integer (*IntegerVariable)();

typedef Real (*RealUnaryFunc)(const Real& num);
typedef Real (*RealBinaryFunc)(const Real& num1, const Real& num2);
typedef Real (*RealTrigonaryFunc)(const Real& num1, const Real& num2, const Real& num3);
typedef Real (*RealQuaternaryFunc)(const Real& num1, const Real& num2, const Real& num3, const Real& num4);
typedef Real (*RealTrigonometricFunc)(const Real& num);
typedef Real (*RealPrecisionVariable)(const int precision);

typedef Complex (*ComplexUnaryFunc)(const Complex& num, int& res_pos);
typedef Complex (*ComplexBinaryFunc)(const Complex& num1, const Complex& num2, int& res_pos);
typedef Complex (*ComplexTernaryFunc)(const Complex& num1, const Complex& num2, const Complex& num3, int& res_pos);
typedef Complex (*ComplexQuaternaryFunc)(const Complex& num1, const Complex& num2, const Complex& num3, const Complex& num4);
typedef Complex (*ComplexPrecisionVariable)(const int precision, AngleMeasure angle_measure);
typedef Complex (*ComplexFunc)(const Complex& num);

typedef Rational (*RationalUnaryFunc)(const Rational &num);
typedef Rational (*RationalBinaryFunc)(const Rational& num1, const Rational& num2);
typedef Rational (*RationalVariable)();

typedef Array<Real> (*ArrayRealUnaryFunc)(const Array<Real>& num);
typedef Array<Real> (*ArrayRealBinaryFunc)(const Array<Real>& num1, const Array<Real>& num2);
typedef Array<Real> (*ArrayRealTernaryFunc)(const Array<Real>& num1, const Array<Real>& num2, const Array<Real>& num3);
typedef Array<Real> (*ArrayRealQuaternaryFunc)(const Array<Real>& num1, const Array<Real>& num2, const Array<Real>& num3, const Array<Real>& num4);
typedef Array<Real> (*ArrayRealTrigonometricFunc)(const Array<Real>& num);
typedef Array<Real> (*ArrayRealPrecisionVariable)(const int precision);

typedef Matrix<Real> (*MatrixRealUnaryFunc)(const Matrix<Real>& num);
typedef Matrix<Real> (*MatrixRealBinaryFunc)(const Matrix<Real>& num1, const Matrix<Real>& num2);
typedef Matrix<Real> (*MatrixRealTrigonometricFunc)(const Matrix<Real>& num);
typedef Matrix<Real> (*MatrixRealPrecisionVariable)(const int precision);
typedef Matrix<Rational> (*MatrixRationalUnaryFunc)(const Matrix<Rational>& num);
typedef Matrix<Rational> (*MatrixRationalBinaryFunc)(const Matrix<Rational>& num1, const Matrix<Rational>& num2);
typedef Matrix<Complex> (*MatrixComplexUnaryFunc)(const Matrix<Complex>& num);
typedef Matrix<Complex> (*MatrixComplexBinaryFunc)(const Matrix<Complex>& num1, const Matrix<Complex>& num2);
typedef Matrix<Complex> (*MatrixComplexPrecisionVariable)(const int precision, AngleMeasure angle_measure);
typedef Matrix<Complex> (*MatrixComplexResPosUnaryFunc)(const Matrix<Complex>& num, int& res_pos);
typedef Matrix<Complex> (*MatrixComplexResPosBinaryFunc)(const Matrix<Complex>& num1, const Matrix<Complex>& num2, int& res_pos);

typedef Vector<Real> (*VectorRealUnaryFunc)(const Vector<Real>& num);
typedef Vector<Real> (*VectorRealBinaryFunc)(const Vector<Real>& num1, const Vector<Real>& num2);
typedef Vector<Real> (*VectorRealTrigonometricFunc)(const Vector<Real>& num);
typedef Vector<Real> (*VectorRealPrecisionVariable)(const int precision);
typedef Vector<Rational> (*VectorRationalUnaryFunc)(const Vector<Rational>& num);
typedef Vector<Rational> (*VectorRationalBinaryFunc)(const Vector<Rational>& num1, const Vector<Rational>& num2);
typedef Vector<Complex> (*VectorComplexUnaryFunc)(const Vector<Complex>& num);
typedef Vector<Complex> (*VectorComplexBinaryFunc)(const Vector<Complex>& num1, const Vector<Complex>& num2);
typedef Vector<Complex> (*VectorComplexPrecisionVariable)(const int precision, AngleMeasure angle_measure);
typedef Vector<Complex> (*VectorComplexResPosUnaryFunc)(const Vector<Complex>& num, int& res_pos);
typedef Vector<Complex> (*VectorComplexResPosBinaryFunc)(const Vector<Complex>& num1, const Vector<Complex>& num2, int& res_pos);

typedef Symbolic<Real> (*SymbolicUnaryFunc)(const Symbolic<Real>& num);
typedef Symbolic<Real> (*SymbolicBinaryFunc)(const Symbolic<Real>& num1, const Symbolic<Real>& num2);
typedef Symbolic<Real> (*SymbolicTernaryFunc)(const Symbolic<Real>& num1, const Symbolic<Real>& num2, const Symbolic<Real>& num3);
typedef Symbolic<Real> (*SymbolicQuaternaryFunc)(const Symbolic<Real>& num1, const Symbolic<Real>& num2, const Symbolic<Real>& num3, const Symbolic<Real>& num4);

typedef Symbolic<Rational> (*SymbolicRationalUnaryFunc)(const Symbolic<Rational>& num);
typedef Symbolic<Rational> (*SymbolicRationalBinaryFunc)(const Symbolic<Rational>& num1, const Symbolic<Rational>& num2);
typedef Symbolic<Rational> (*SymbolicRationalTernaryFunc)(const Symbolic<Rational>& num1, const Symbolic<Rational>& num2, const Symbolic<Rational>& num3);
typedef Symbolic<Rational> (*SymbolicRationalQuaternaryFunc)(const Symbolic<Rational>& num1, const Symbolic<Rational>& num2, const Symbolic<Rational>& num3, const Symbolic<Rational>& num4);

typedef Symbolic<Complex> (*SymbolicComplexUnaryFunc)(const Symbolic<Complex>& num);
typedef Symbolic<Complex> (*SymbolicComplexBinaryFunc)(const Symbolic<Complex>& num1, const Symbolic<Complex>& num2);
typedef Symbolic<Complex> (*SymbolicComplexTernaryFunc)(const Symbolic<Complex>& num1, const Symbolic<Complex>& num2, const Symbolic<Complex>& num3);
typedef Symbolic<Complex> (*SymbolicComplexQuaternaryFunc)(const Symbolic<Complex>& num1, const Symbolic<Complex>& num2, const Symbolic<Complex>& num3, const Symbolic<Complex>& num4);

typedef std::vector<std::u32string> Dependencies;

//A name whose declaration failed: remembers the solve position of the failure and its error
struct UndeclaredName
{
    LogicalId position;
    ParserException source;
};

template<typename Number>
struct SolverSymbols
{
    typedef std::pair<std::u32string, Number> TempVariable;

    //build-in functions' typedefs
    typedef Number (*UnaryFunction)(const Number& num);
    typedef Number (*BinaryFunction)(const Number& num1, const Number& num2);
    typedef Number (*TernaryFunction)(const Number& num1, const Number& num2, const Number& num3);
    typedef Number (*QuaternaryFunction)(const Number& num1, const Number& num2, const Number& num3, const Number& num4);
    typedef Number (*StringFunction)(const std::u32string& str);
    typedef Number (*TrigonometricFunction)(const Number& num);
    typedef Number (*ComplexUnaryFunction)(const Number& num, int& res_pos);
    typedef Number (*ComplexBinaryFunction)(const Number& num1, const Number& num2, int& res_pos);

    typedef std::variant<UnaryFunction, BinaryFunction, TernaryFunction, QuaternaryFunction, StringFunction, ComplexUnaryFunction, ComplexBinaryFunction> BuiltinFunction;
    typedef std::variant<TrigonometricFunction, ComplexUnaryFunction> BuiltinTrigonometricFunction;
    
    //build-in variables' typedefs
    typedef Number (*Variable)();
    typedef Number (*PrecisionVariable)(const int precision);
    typedef Number (*ComplexPrecisionVariable)(const int precision, AngleMeasure angle_measure);
    typedef std::variant<Variable, PrecisionVariable, ComplexPrecisionVariable> BuiltinVariable;

    mutable std::deque<TempVariable> temp_variables;
    mutable std::deque<VariableNode<Number>> variables; //user variables
    mutable std::vector<FunctionNode<Number>> functions; //user functions
    mutable std::map<std::pair<std::u32string, std::u32string>, UndeclaredName> undeclared_variables; //names whose declaration failed
    mutable std::map<std::pair<std::u32string, std::u32string>, UndeclaredName> undeclared_functions;
    mutable std::map<std::u32string, std::vector<std::u32string>> lists; //user lists
    mutable std::map<std::u32string, std::u32string> strings; //user strings
    mutable std::deque<std::pair<LogicalId, Number>> equations; //remembered equations of the document to solve their variables later

    std::map<std::u32string, BuiltinFunction> buildin_functions;
    std::map<std::u32string, BuiltinTrigonometricFunction> trigonometric_functions;
    std::map<std::u32string, BuiltinVariable> buildin_variables;
    std::vector<Unit> buildin_units;
    std::vector<CustomUnit<Number>> units;
    std::map<std::u32string, Number> builtin_identifiers;

    std::vector<std::u32string> builtin_operations;
    std::vector<std::u32string> builtin_statements;

    std::u32string last_unit_system;
    bool buildin_elements = false;
};

template<typename Number>
struct Solver : public boost::static_visitor<Number>
{
    typedef typename std::list<ExpressionNode<Number> >::const_iterator ExpressionNodesIter;		
    typedef typename std::list<IdentifierNode<Number> >::const_iterator IdentifierNodesIter;
    
    typedef typename SolverSymbols<Number>::TempVariable TempVariable;
    typedef typename SolverSymbols<Number>::UnaryFunction UnaryFunction;
    typedef typename SolverSymbols<Number>::BinaryFunction BinaryFunction;
    typedef typename SolverSymbols<Number>::TernaryFunction TernaryFunction;
    typedef typename SolverSymbols<Number>::QuaternaryFunction QuaternaryFunction;
    typedef typename SolverSymbols<Number>::StringFunction StringFunction;
    typedef typename SolverSymbols<Number>::TrigonometricFunction TrigonometricFunction;
    typedef typename SolverSymbols<Number>::BuiltinFunction BuiltinFunction;
    typedef typename SolverSymbols<Number>::BuiltinTrigonometricFunction BuiltinTrigonometricFunction;
    typedef typename SolverSymbols<Number>::ComplexUnaryFunction ComplexUnaryFunction;
    typedef typename SolverSymbols<Number>::ComplexBinaryFunction ComplexBinaryFunction;
    
    typedef typename SolverSymbols<Number>::PrecisionVariable PrecisionVariable;
    typedef typename SolverSymbols<Number>::ComplexPrecisionVariable ComplexPrecisionVariable;
    typedef typename SolverSymbols<Number>::BuiltinVariable BuiltinVariable;
    typedef typename SolverSymbols<Number>::Variable Variable;
    
    std::shared_ptr<SolverSymbols<Number>> symbols;
    
    Solver(int _precision, AngleMeasure _default_angle_measure, std::u32string _im = U"i", Number _left_value = Number(), 
        std::shared_ptr<SolverSymbols<Number>> _symbols = nullptr) :
        precision(_precision),
        default_angle_measure(_default_angle_measure),
        left_value(_left_value),
        symbols(_symbols),
        im(_im)
    {
        if (!symbols)
            symbols.reset(new SolverSymbols<Number>());
        FillBuiltinOperations();
        FillBuiltinStatements();
    }

    Solver(int _precision, AngleMeasure _default_angle_measure, AngleMeasure _result_angle_measure, int _default_notation, const std::u32string& _im, 
        Number _left_value = Number(), std::shared_ptr<SolverSymbols<Number>> _symbols = nullptr) :
        precision(_precision),
        default_angle_measure(_default_angle_measure),
        result_angle_measure(_result_angle_measure),
        default_notation(_default_notation),
        left_value(_left_value),
        symbols(_symbols),
        im(_im)
    {
        if (!symbols)
            symbols.reset(new SolverSymbols<Number>());
        FillBuiltinOperations();
        FillBuiltinStatements();
    }
    
    Number operator()(Number n) const
    {
        n.SetPrecision(precision);
        return n;
    }

    Number operator()(NumberNode<Number> const& op) const
    {
        if constexpr (std::is_same_v<Number, Integer>)
        {
            return Integer(op.number, default_notation);
        }
        else if constexpr (std::is_same_v<Number, Rational>)
        {
            NumberNode<Rational> _op = op;
            auto p = _op.number.find(U'.');
            if (p != std::string::npos)
            {
                std::u32string d = U"1";
                for (int i = 0; i < _op.number.length() - p - 1; ++i)
                    d += U"0";
                return Rational(_op.number.substr(0, p)) + Rational(_op.number.substr(p + 1, _op.number.length() - p - 1)) / Rational(d);
            }
            return Rational(_op.number);
        }
        else if constexpr (std::is_same_v<Number, Complex> || std::is_same_v<Number, Real> || std::is_same_v<Number, Array<Real>>)
        {
            NumberNode<Number> _op = op;
            return Number(op.number);
        }
        else if constexpr (std::is_same_v<Number, Symbolic<Rational>>)
        {
            NumberNode<Number> _op = op;
            if (_op.number.find(U'.') != std::u32string::npos)
            {
                Rational r;
                r = _op.number;
                return Number(precision, r.ToString());
            }
            return Number(precision, _op.number);
        }
        else if constexpr (is_matrix_v<Number>)
        {
            //a number literal is a 1x1 matrix; its element follows the literal rules of the element type
            using Element = typename Number::value_type;
            if constexpr (std::is_same_v<Element, Rational>)
            {
                NumberNode<Number> _op = op;
                auto p = _op.number.find(U'.');
                if (p != std::string::npos)
                {
                    std::u32string d = U"1";
                    for (int i = 0; i < _op.number.length() - p - 1; ++i)
                        d += U"0";
                    return Number(Rational(_op.number.substr(0, p)) + Rational(_op.number.substr(p + 1, _op.number.length() - p - 1)) / Rational(d));
                }
                return Number(Rational(_op.number));
            }
            else
            {
                NumberNode<Number> _op = op;
                return Number(_op.number);
            }
        }
        else if constexpr (is_vector_v<Number>)
        {
            //a number literal is a one-element vector; its element follows the literal rules of the element type
            using Element = typename Number::value_type;
            if constexpr (std::is_same_v<Element, Rational>)
            {
                NumberNode<Number> _op = op;
                auto p = _op.number.find(U'.');
                if (p != std::string::npos)
                {
                    std::u32string d = U"1";
                    for (int i = 0; i < _op.number.length() - p - 1; ++i)
                        d += U"0";
                    return Number(Rational(_op.number.substr(0, p)) + Rational(_op.number.substr(p + 1, _op.number.length() - p - 1)) / Rational(d));
                }
                return Number(Rational(_op.number));
            }
            else
            {
                NumberNode<Number> _op = op;
                return Number(_op.number);
            }
        }
        else
        {
            NumberNode<Number> _op = op;
            return Number(precision, _op.number);
        }
    }

    Number operator()(ExpressionNode<Number> const& expr) const
    {
        //calculate all the expression's nodes
        Number res = boost::apply_visitor(*this, expr.first);
        BOOST_FOREACH(typename OperationNode<Number>::Operand const& op, expr.rest)
        {
            CheckBreak(parser_context);
            
            Solver<Number> solver(precision, default_angle_measure, result_angle_measure, default_notation, im, res, symbols);
            solver.parser_context = parser_context;
            solver.id = id;
            solver.exported_id = exported_id;
            solver.cast_units = cast_units;
            solver.max_cast_unit_size = max_cast_unit_size;
            solver.cur_subscript = cur_subscript;
            solver.dependencies = dependencies;
            res = boost::apply_visitor(solver, op);
        }
        if (parser_context)
            parser_context->no_result = false;
        return res;
    }
    
    Number operator()(DefinitionNode<Number> const& op) const
    {
        //pass the definition to the special functor
        boost::apply_visitor(*this, op.definition);
        if (parser_context)
            parser_context->no_result = true;
        return Number();
    }

    Number operator()(GraphNode<Number> const& op) const
    {
        return boost::apply_visitor(*this, op.graph);
    }

    Number operator()(LineGraphNode<Number> const& op) const
    {
        throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
    }

    Number operator()(SurfaceGraphNode<Number> const& op) const
    {
        throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
    }

    Number operator()(BarGraphNode<Number> const& op) const
    {
        return Number();
    }

    Number operator()(VariableNode<Number> const& op) const
    {
        //store the variable
        AddVariable(op);
        return Number();
    }

    Number operator()(UnitNode<Number> const& op) const
    {
        CheckBreak(parser_context);
        throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
    }

    Number operator()(ListNode<Number> const& op) const
    {
        AddList(op);
        return Number();
    }

    Number operator()(StringNode<Number> const& op) const
    {
        AddString(op);
        return Number();
    }

    Number operator()(FunctionNode<Number> const& op) const
    {
        //store the function
        AddFunction(op);
        return Number();
    }

    Number operator()(UnaryOperationNode<Number> const& op) const
    {
        CheckBreak(parser_context);
        if constexpr (is_symbolic_v<Number>)
        {
            Number arg = boost::apply_visitor(*this, op.operand);
            switch (op.op)
            {
            case U'+':
                return +arg;
            case U'-':
                return -arg;
            default:
                throw SyntaxException(op.id, IncorrectOperation, op.pos, 1, op.line);
            }
        }
        else
        {
            throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
        }
    }

    Number operator()(OperationNode<Number> const& op) const
    {
        CheckBreak(parser_context);
        if constexpr (is_symbolic_v<Number>)
        {
            Number right = boost::apply_visitor(*this, op.operand);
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
            case U'&':
            case U'|':
                throw SyntaxException(op.id, IncorrectOperation, op.pos, 1, op.line);
            default:
                throw SyntaxException(op.id, IncorrectOperation, op.pos, 1, op.line);
            }
        }
        else
        {
            throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
        }
    }

    Number operator()(ModuleNode<Number> const& op) const
    {
        CheckBreak(parser_context);
        Number value = (*this)(op.operand);
        try
        {
            if constexpr (is_symbolic_v<Number>)
            {
                //a square matrix is a determinant, a non-square matrix has no module, everything else is the absolute value
                if (value.IsSquareMatrix())
                    return det(value);
                if (value.IsMatrix())
                    throw MathException(IncorrectOperation);
                return abs(value);
            }
            else if constexpr (std::is_same_v<Number, Matrix<Real>> || std::is_same_v<Number, Matrix<Rational>> || 
                std::is_same_v<Number, Matrix<Complex>>)
                return det(value);
            else
                return abs(value);
        }
        catch (const MathException& e)
        {
            throw MathException(op.id, e.ex_id, op.pos, op.line);
        }
    }

    Number operator()(PostfixOperationNode<Number> const& op) const
    {
        CheckBreak(parser_context);
        if constexpr (is_symbolic_v<Number>)
        {
            throw SyntaxException(op.id, IncorrectOperation, op.pos, 1, op.line);
        }
        else
        {
            throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
        }
    }

    Number operator()(MixedDivivsionNode<Number> const& op) const
    {
        return (*this)(op.left) + (*this)(op.numerator) / (*this)(op.denominator);
    }

    Number operator()(FunctionCallNode<Number> const& op) const
    {
        CheckBreak(parser_context);
        if constexpr (is_symbolic_v<Number>)
        {
            AddDependency(op.name);
            Number res;
            try
            {
                FunctionNode<Number>* user_func = FindFunction(op);
                if (user_func)
                {
                    IdentifierNodesIter funcIter = user_func->arguments.begin();
                    for (ExpressionNodesIter iter = op.arguments.begin(); iter != op.arguments.end(); ++iter, ++funcIter)
                    {
                        CheckBreak(parser_context);
                        Number arg = (*this)(*iter);
                        PushTempVariable(funcIter->name, arg);
                    }
                    bool _exported_id = exported_id;
                    exported_id = user_func->exported;
                    try
                    {
                        res = (*this)(user_func->return_expression);
                    }
                    catch (...)
                    {
                        exported_id = _exported_id;
                        PopTempVariables(op.arguments.size());
                        throw;
                    }
                    exported_id = _exported_id;
                    PopTempVariables(op.arguments.size());
                    return res;
                }
                BuiltinFunction* func = FindBuiltinFunction(op.name.name);
                if (func)
                {
                    if (op.name.name == U"log" && op.arguments.size() == 1 && language != Language::Russian)
                        return NaturalLog(op);
                    try
                    {
                        auto u = std::get<typename SolverSymbols<Number>::UnaryFunction>(*func);
                        if (op.arguments.size() != 1)
                            throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos, 
                                CallSize(op), op.line);
                        ExpressionNodesIter iter = op.arguments.begin();
                        Number arg = (*this)(*iter);
                        return (*u)(arg);
                    }
                    catch (const std::bad_variant_access&)
                    {
                    }
                    try
                    {
                        auto b = std::get<typename SolverSymbols<Number>::BinaryFunction>(*func);
                        if (op.arguments.size() != 2)
                            throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos, CallSize(op), op.line);
                        ExpressionNodesIter iter = op.arguments.begin();
                        Number arg1 = (*this)(*iter++);
                        Number arg2 = (*this)(*iter);
                        return (*b)(arg1, arg2);
                    }
                    catch (const std::bad_variant_access&)
                    {
                    }
                    try
                    {
                        auto t = std::get<typename SolverSymbols<Number>::TernaryFunction>(*func);
                        if (op.arguments.size() != 3)
                            throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos,
                                CallSize(op), op.line);
                        ExpressionNodesIter iter = op.arguments.begin();
                        Number arg1 = (*this)(*iter++);
                        Number arg2 = (*this)(*iter++);
                        Number arg3 = (*this)(*iter);
                        return (*t)(arg1, arg2, arg3);
                    }
                    catch (const std::bad_variant_access&)
                    {
                    }
                    try
                    {
                        auto q = std::get<typename SolverSymbols<Number>::QuaternaryFunction>(*func);
                        if (op.arguments.size() != 4)
                            throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos,
                                CallSize(op), op.line);
                        ExpressionNodesIter iter = op.arguments.begin();
                        Number arg1 = (*this)(*iter++);
                        Number arg2 = (*this)(*iter++);
                        Number arg3 = (*this)(*iter++);
                        Number arg4 = (*this)(*iter);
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
            catch (const ParserException&)
            {
                throw;
            }
            catch (...)
            {
                if constexpr (is_symbolic_v<Number> && (std::is_same_v<Number, Symbolic<Real>> || std::is_same_v<Number, Symbolic<Complex>>))
                    return Number(precision, std::u32string(U"nan"));
                throw MathException(op.id, IncorrectOperation, op.pos, op.line);
            }
            throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.name.name + U"' not found", op.pos, op.name.name.length(), op.line);
        }
        else
        {
            throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
        }
    }

    Number operator()(FunctionCallStringNode<Number> const& op) const
    {
        CheckBreak(parser_context);
        if constexpr (is_symbolic_v<Number>)
        {
            AddDependency(op.name);
            if (op.name.name == U"subs")
            {
                BuiltinFunction* func = FindBuiltinFunction(op.name.name);
                if (func)
                {
                    Number var(precision, op.argument);
                    throw SyntaxException(op.id, WrongArgumentsCount, U"Incorrect subs arguments", op.pos, CallSize(op), op.line);
                }
            }
            ThrowUndeclaredFunction(op.name.name);
            throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.name.name + U"' not found", op.pos, op.name.name.length(), op.line);
        }
        else
        {
            throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
        }
    }

    Number operator()(DefiniteIntegralNode<Number> const& op) const
    {
        if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Complex> ||
            std::is_same_v<Number, Rational> || std::is_same_v<Number, Array<Real>>)
        {
            std::lock_guard<std::mutex> lock(giac_evaluation_mutex);
            try
            {
                Number lower = (*this)(op.lower);
                Number upper = (*this)(op.upper);

                if constexpr (std::is_same_v<Number, Array<Real>>)
                {
                    if (lower.Size() != 1 || upper.Size() != 1)
                        throw MathException(op.id, IncorrectOperation, op.pos, op.line);
                }

                auto limit_has_unit =
                    [](const Number& value) -> bool
                    {
                        if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Rational>)
                            return !value.unit.IsEmpty();
                        else if constexpr (std::is_same_v<Number, Array<Real>>)
                            return value.Size() > 0 && !value[0].unit.IsEmpty();
                        else
                            return false;
                    };

                //validate the integrand with our own grammar: giac accepts identifiers unknown to us (e.g. i in the real parser)
                {
                    Solver<Number> validation_solver(precision, default_angle_measure, result_angle_measure, default_notation, im, Number(), symbols);
                    validation_solver.parser_context = parser_context;
                    validation_solver.id = id;
                    validation_solver.dependencies = dependencies;

                    std::u32string validation_str = op.expression;
                    Expression<Number> validation_expression(validation_solver.id, validation_str, &validation_solver);
                    ExpressionNode<Number> validation_node;
                    std::u32string::iterator validation_iter = validation_str.begin();
                    std::u32string::iterator validation_end = validation_str.end();
                    unicode::space_type validation_space;
                    if (!phrase_parse(validation_iter, validation_end, validation_expression, validation_space, validation_node))
                        throw SyntaxException(op.id, SyntaxError, U"Invalid integrand expression", op.pos, op.size, op.line);

                    Number validation_value = upper;
                    validation_solver.PushTempVariable(op.variable, validation_value);
                    try
                    {
                        validation_solver(validation_node);
                    }
                    catch (const SyntaxException& ex)
                    {
                        if (ex.ex_id == UnknownIdentifier || ex.ex_id == WrongArgumentsCount)
                        {
                            //the exception position is relative to the integrand substring, remap it into the full expression:
                            //the call ends with ',' + variable + ')', so the integrand occupies expression_end - expression.length() ..
                            int expression_end = op.pos + op.size - static_cast<int>(op.variable.length()) - 2;
                            int expression_start = expression_end - static_cast<int>(op.expression.length());
                            if (op.size > 0 && expression_start >= op.pos && ex.pos >= 0 && expression_start + ex.pos <= expression_end)
                                throw SyntaxException(op.id, ex.ex_id, ex.description, expression_start + ex.pos, ex.size, op.line);
                            throw SyntaxException(op.id, ex.ex_id, ex.description, op.pos, op.size, op.line);
                        }
                    }
                    catch (...)
                    {
                    }
                }

                GiacMpfrStateGuard mpfr_guard;
                GiacOutputGuard output_guard;

                giac::context ctx;
                if constexpr (!std::is_same_v<Number, Rational>)
                    giac::decimal_digits(std::max(1, precision + 1), &ctx);

                auto limit_string = [](const Number& value) -> std::u32string {
                    if constexpr (std::is_same_v<Number, Array<Real>>)
                    {
                        if (value[0].IsInfinity())
                            return value[0].GetSign() ? U"-inf" : U"+inf";
                        return value[0].ToString();
                    }
                    else if constexpr (std::is_same_v<Number, Real>)
                    {
                        if (value.IsInfinity())
                            return value.GetSign() ? U"-inf" : U"+inf";
                        return value.ToString();
                    }
                    else if constexpr (std::is_same_v<Number, Complex>)
                    {
                        if (value.IsInfinity())
                            return value.GetRe().GetSign() ? U"-inf" : U"+inf";
                        return value.ToString();
                    }
                    else
                    {
                        return value.ToString();
                    }
                };

                std::u32string lower_str = limit_string(lower);
                std::u32string upper_str = limit_string(upper);

                std::string expression_str = ToBasicString(op.expression);
                //giac knows only i as the imaginary unit
                if (im == U"j")
                    expression_str = ReplaceImaginaryUnit(expression_str, 'j', 'i');
                expression_str = TranslateGiacFunctionNames(expression_str);

                giac::gen lower_gen = ParseGen(ToBasicString(lower_str), &ctx);
                giac::gen upper_gen = ParseGen(ToBasicString(upper_str), &ctx);
                giac::gen expr_gen = ParseGen(expression_str, &ctx);
                giac::gen var_gen = ParseGen(ToBasicString(op.variable), &ctx);

                if (var_gen.type != giac::_IDNT)
                    throw MathException(IncorrectOperation);

                giac::vecteur args;
                args.push_back(expr_gen);
                args.push_back(var_gen);
                args.push_back(lower_gen);
                args.push_back(upper_gen);

                if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Complex>)
                {
                    if (HasUserFunctionCall(op.expression) || limit_has_unit(lower) || limit_has_unit(upper))
                        return NumericalDefiniteIntegral(op.expression, op.variable, lower, upper);
                }
                else if constexpr (std::is_same_v<Number, Rational> || std::is_same_v<Number, Array<Real>>)
                {
                    //these types have no numerical integration fallback: dimensioned limits cannot be integrated without losing the unit
                    if (limit_has_unit(lower) || limit_has_unit(upper))
                        throw MathException(op.id, IncorrectOperation, op.pos, op.size, op.line);
                }

                giac::gen res;
                try
                {
                    res = giac::_integrate(args, &ctx);
                    if (res.type == giac::_SYMB || res == giac::undef)
                        res = giac::_romberg(args, &ctx);
                    if constexpr (std::is_same_v<Number, Rational>)
                        res = giac::normal(res, &ctx);
                    else
                        res = giac::evalf(res, 1, &ctx);
                }
                catch (...)
                {
                    if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Complex>)
                        return NumericalDefiniteIntegral(op.expression, op.variable, lower, upper);
                    throw MathException(IncorrectOperation);
                }

                return FromGiac<Number>(res, precision);
            }
            catch (const MathException& e)
            {
                throw MathException(op.id, e.ex_id, op.pos, op.size, op.line);
            }
            catch (...)
            {
                throw;
            }
        }
        else
        {
            throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
        }
    }

    Number operator()(DerivativeAtPointNode<Number> const& op) const
    {
        if constexpr (is_symbolic_v<Number>)
        {
            try
            {
                if (op.variables.empty())
                    throw ParserException({}, ParserExceptionCode::IncorrectOperation);

                const std::u32string& expression_str = boost::get<std::u32string>(op.function);
                std::u32string expr = expression_str;
                Expression<Number> expression(op.id, expr, const_cast<Solver<Number>*>(this));
                ExpressionNode<Number> function_expr;
                std::u32string::iterator iter = expr.begin();
                std::u32string::iterator end = expr.end();
                unicode::space_type space;
                if (!phrase_parse(iter, end, expression, space, function_expr))
                    throw MathException(IncorrectOperation);
                Number function = (*this)(function_expr);

                auto var_iter = op.variables.begin();
                Number var(precision, var_iter->name);
                Number result = derivative(function, var);
                for (const auto& variable : op.variables)
                {
                    Number value = (*this)(variable.value);
                    Number variable_symbol(precision, variable.name);
                    result = subs(result, variable_symbol, value);
                }
                return result;
            }
            catch (const MathException& e)
            {
                throw MathException(op.id, e.ex_id, op.pos, op.line);
            }
            catch (const ParserException&)
            {
                throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
            }
            catch (const std::bad_variant_access&)
            {
                throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
            }
            catch (...)
            {
                if constexpr (std::is_same_v<Number, Symbolic<Real>> || std::is_same_v<Number, Symbolic<Complex>>)
                    return Number(precision, std::u32string(U"nan"));
                throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
            }
        }
        else if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Complex> || std::is_same_v<Number, Rational>)
        {
            try
            {
                if (op.variables.empty())
                    throw ParserException({}, ParserExceptionCode::IncorrectOperation);
                const std::u32string& expression_str = boost::get<std::u32string>(op.function);
                try
                {
                    return EvaluateDerivativeAtPoint(expression_str, op.variables);
                }
                catch (...)
                {
                    return NumericalDerivativeAtPoint(expression_str, op.variables);
                }
            }
            catch (const MathException& e)
            {
                throw MathException(op.id, e.ex_id, op.pos, op.line);
            }
            catch (const ParserException&)
            {
                throw;
            }
            catch (const std::bad_variant_access&)
            {
                throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
            }
            catch (...)
            {
                throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
            }
        }
        else
        {
            throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, 1, op.line);
        }
    }

    Number operator()(EvaluateAtPointNode<Number> const& op) const
    {
        if constexpr (is_symbolic_v<Number>)
        {
            try
            {
                if (op.variables.empty())
                    throw ParserException({}, ParserExceptionCode::IncorrectOperation);

                const std::u32string& s = boost::get<std::u32string>(op.function);
                std::u32string expr = s;
                Expression<Number> expression(op.id, expr, const_cast<Solver<Number>*>(this));
                ExpressionNode<Number> func;
                std::u32string::iterator iter = expr.begin();
                std::u32string::iterator end = expr.end();
                unicode::space_type space;
                if (!phrase_parse(iter, end, expression, space, func))
                    throw MathException(IncorrectOperation);

                Number result = (*this)(func);
                for (const auto& var : op.variables)
                {
                    Number value = (*this)(var.value);
                    result = subs(result, Number(precision, var.name), value);
                }
                return result;
            }
            catch (const MathException& e)
            {
                throw MathException(op.id, e.ex_id, op.pos, op.line);
            }
            catch (const ParserException&)
            {
                throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
            }
            catch (const std::bad_variant_access&)
            {
                throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
            }
            catch (...)
            {
                if constexpr (std::is_same_v<Number, Symbolic<Real>> || std::is_same_v<Number, Symbolic<Complex>>)
                    return Number(precision, std::u32string(U"nan"));
                throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
            }
        }
        else if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Complex> || std::is_same_v<Number, Rational>)
        {
            try
            {
                if (op.variables.empty())
                    throw ParserException({}, ParserExceptionCode::IncorrectOperation);
                const std::u32string& s = boost::get<std::u32string>(op.function);
                std::list<std::pair<std::u32string, Number>> values;
                for (const auto& var : op.variables)
                    values.emplace_back(var.name, (*this)(var.value));
                return EvaluateWithTempVariables(s, values);
            }
            catch (const MathException& e)
            {
                throw MathException(op.id, e.ex_id, op.pos, op.line);
            }
            catch (const ParserException&)
            {
                throw;
            }
            catch (const std::bad_variant_access&)
            {
                throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
            }
            catch (...)
            {
                throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
            }
        }
        else
        {
            throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, 1, op.line);
        }
    }

    //Limit doesn't carry units
    bool LimitPointHasUnitOrMeasure(const Number& value) const
    {
        if constexpr (std::is_same_v<Number, Rational>)
            return !value.unit.IsEmpty();
        else if constexpr (std::is_same_v<Number, Real>)
        {
            Number value_copy = value;
            return !value.unit.IsEmpty() || value_copy.GetAngleMeasure() != AngleMeasure::None;
        }
        else if constexpr (std::is_same_v<Number, Complex>)
        {
            Number value_copy = value;
            return value_copy.GetAngleMeasure() != AngleMeasure::None;
        }
        else
        {
            return false;
        }
    }

    int LimitDirection(ExpressionNode<Number> const& direction_expression) const
    {
        Number value = (*this)(direction_expression);
        if constexpr (std::is_same_v<Number, Complex>)
        {
            if (!value.GetIm().IsZero() || !value.GetRe().IsInteger())
                throw MathException(IncorrectOperation);
            return LimitDirectionFromGen(NumberToGiac(value.GetRe()), nullptr);
        }
        else
        {
            return LimitDirectionFromGen(NumberToGiac(value), nullptr);
        }
    }

    //Converts a limit point into a giac value
    giac::gen LimitPointToGiac(const Number& value, const giac::context* ctx) const
    {
        if constexpr (std::is_same_v<Number, Rational>)
        {
            return NumberToGiac(value);
        }
        else
        {
            if (value.IsInfinity())
            {
                bool negative;
                if constexpr (std::is_same_v<Number, Complex>)
                    negative = value.GetRe().GetSign();
                else
                    negative = value.GetSign();
                return ParseGen(std::string(negative ? "-inf" : "+inf"), ctx);
            }
            return giac::exact(NumberToGiac(value), ctx);
        }
    }

    Number EvaluateLimitAtPoint(const std::u32string& expression_str, const std::list<DerivativeVariableNode<Number>>& variables,
        int direction) const
    {
        std::lock_guard<std::mutex> lock(giac_evaluation_mutex);
        GiacMpfrStateGuard mpfr_guard;
        GiacOutputGuard output_guard;
        giac::context ctx;
        if constexpr (!std::is_same_v<Number, Rational>)
            giac::decimal_digits(std::max(1, precision + 1), &ctx);
        giac::gen expr_gen = ParseGen(TranslateGiacFunctionNames(ToBasicString(expression_str)), &ctx);

        //iterated limits: the variables are applied from the last one to the first one, so the first variable
        //is the outermost limit and owns the requested direction
        int index = 0;
        int count = static_cast<int>(variables.size());
        giac::gen res = expr_gen;
        for (auto var_iter = variables.rbegin(); var_iter != variables.rend(); ++var_iter, ++index)
        {
            Number value = (*this)(var_iter->value);
            int var_direction = (index == count - 1) ? direction : 0;
            giac::identificateur var_id(ToBasicString(var_iter->name));
            res = giac::limit(res, var_id, LimitPointToGiac(value, &ctx), var_direction, &ctx);
        }

        if (res == giac::plus_inf || res == giac::minus_inf)
        {
            //an infinite limit is a value for Real/Complex and is not representable for Rational
            if constexpr (std::is_same_v<Number, Rational>)
                throw MathException(IncorrectOperation);
            return FromGiac<Number>(res, precision);
        }
        if (res == giac::unsigned_inf || giac::is_undef(res) || (res.type == giac::_SYMB && res._SYMBptr->sommet == giac::at_bounded_function))
        {
            //unsigned infinity, an undefined value or a bounded non-convergent value means the limit does not exist
            if constexpr (std::is_same_v<Number, Rational>)
                throw MathException(IncorrectOperation);
            else
                return Number(precision, "nan");
        }
        if constexpr (std::is_same_v<Number, Rational>)
            res = giac::normal(res, &ctx);
        else
            res = giac::evalf(res, 1, &ctx);
        return FromGiac<Number>(res, precision);
    }

    Number NumericalLimitAtPoint(const std::u32string& expression_str, const std::list<DerivativeVariableNode<Number>>& variables,
        int direction) const
    {
        if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Complex>)
        {
            auto var_iter = variables.begin();
            std::u32string first_variable = var_iter->name;
            Number first_value = RaiseDerivativePrecision((*this)(var_iter->value));

            std::list<std::pair<std::u32string, Number>> other_variables;
            ++var_iter;
            for (; var_iter != variables.end(); ++var_iter)
                other_variables.emplace_back(var_iter->name, (*this)(var_iter->value));

            auto evaluate_at =
                [&](const Number& value) -> Number
                {
                    std::list<std::pair<std::u32string, Number>> variable_values = other_variables;
                    variable_values.emplace_front(first_variable, value);
                    return EvaluateWithTempVariables(expression_str, variable_values);
                };

            auto magnitude =
                [&](const Number& value) -> Real
                {
                    if constexpr (std::is_same_v<Number, Complex>)
                        return abs(value).GetRe();
                    else
                        return abs(value);
                };

            //the sign of an infinite value: for a complex value the sign of its real part
            auto infinity_sign =
                [&](const Number& value) -> int
                {
                    if constexpr (std::is_same_v<Number, Complex>)
                        return value.GetRe().GetSign() ? -1 : 1;
                    else
                        return value.GetSign() ? -1 : 1;
                };

            int tolerance_digits = std::max(1, precision);
            std::string tolerance_str = std::string("1e-") + std::to_string(tolerance_digits);
            Real tolerance(precision, tolerance_str.c_str());
            Real one(precision, 1);
            int stable_steps_required = 3;
            int max_steps = std::min(200, 3 * tolerance_digits + 60);

            //Runs the sequence of sample points until the values stabilize or run away to infinity
            auto converge =
                [&](const std::function<Number()>& sample) -> Number
                {
                    Number previous;
                    bool has_previous = false;
                    int stable = 0;
                    int run_infinity_sign = 0;
                    int infinity_steps = 0;
                    //a monotone divergence (the magnitude at least doubles every step, like 1/h for halving h)
                    //never reaches an MPFR overflow within the step budget, so it is detected by the growth itself
                    Real growth_factor(precision, 2);
                    int growth_steps = 0;
                    int growth_steps_required = 10;
                    for (int step = 0; step <= max_steps; ++step)
                    {
                        CheckBreak(parser_context);
                        Number value = sample();
                        Real value_magnitude = magnitude(value);
                        if (value_magnitude.IsInfinity())
                        {
                            int sign = infinity_sign(value);
                            if (run_infinity_sign == 0)
                                run_infinity_sign = sign;
                            else if (run_infinity_sign != sign)
                                throw MathException(IncorrectOperation);
                            ++infinity_steps;
                            if (infinity_steps >= stable_steps_required)
                                return Number(precision, run_infinity_sign < 0 ? "-inf" : "inf");
                            has_previous = false;
                            stable = 0;
                            growth_steps = 0;
                            continue;
                        }
                        infinity_steps = 0;
                        if (has_previous)
                        {
                            Real previous_magnitude = magnitude(previous);
                            if (value_magnitude >= previous_magnitude * growth_factor && !previous_magnitude.IsZero())
                            {
                                ++growth_steps;
                                if (growth_steps >= growth_steps_required)
                                {
                                    int sign = infinity_sign(value);
                                    return Number(precision, sign < 0 ? "-inf" : "inf");
                                }
                            }
                            else
                            {
                                growth_steps = 0;
                            }
                            Real scale = value_magnitude > one ? value_magnitude : one;
                            if (magnitude(value - previous) <= tolerance * scale)
                            {
                                ++stable;
                                if (stable >= stable_steps_required)
                                    return value;
                            }
                            else
                            {
                                stable = 0;
                            }
                        }
                        previous = value;
                        has_previous = true;
                    }
                    throw MathException(IncorrectOperation);
                };

            if (first_value.IsInfinity())
            {
                bool negative;
                if constexpr (std::is_same_v<Number, Complex>)
                    negative = first_value.GetRe().GetSign();
                else
                    negative = first_value.GetSign();
                //the sequence doubles the magnitude of the point: sign, 2*sign, 4*sign, ...
                Number point = Number(Real(precision, negative ? -1 : 1));
                Number two = Number(Real(precision, 2));
                return converge(
                    [&]() -> Number
                    {
                        Number value = evaluate_at(point);
                        point = point * two;
                        return value;
                    });
            }

            auto finite_side_limit =
                [&](int side) -> Number
                {
                    //the step starts at the scale of the point and halves on every iteration
                    Real point_magnitude = magnitude(first_value);
                    Real scale = point_magnitude > one ? point_magnitude : one;
                    Number step_value = Number(scale);
                    Number half = Number(Real(precision, "0.5"));
                    return converge(
                        [&]() -> Number
                        {
                            Number point = side > 0 ? first_value + step_value : first_value - step_value;
                            step_value = step_value * half;
                            return evaluate_at(point);
                        });
                };

            if (direction == 1)
                return finite_side_limit(1);
            if (direction == -1)
                return finite_side_limit(-1);

            Number upper = finite_side_limit(1);
            Number lower = finite_side_limit(-1);
            Real upper_magnitude = magnitude(upper);
            if (upper_magnitude.IsInfinity() || magnitude(lower).IsInfinity())
            {
                //a two-sided limit at infinity of the same sign on both sides is that infinity
                if (upper_magnitude.IsInfinity() && magnitude(lower).IsInfinity())
                {
                    int upper_sign = infinity_sign(upper);
                    int lower_sign = infinity_sign(lower);
                    if (upper_sign == lower_sign)
                        return Number(precision, upper_sign < 0 ? "-inf" : "inf");
                }
                throw MathException(IncorrectOperation);
            }
            Real scale = upper_magnitude > one ? upper_magnitude : one;
            if (magnitude(upper - lower) <= tolerance * scale)
                return (upper + lower) * Number(Real(precision, "0.5"));
            throw MathException(IncorrectOperation);
        }
        else
        {
            throw MathException(IncorrectOperation);
        }
    }

    Number operator()(LimitAtPointNode<Number> const& op) const
    {
        if constexpr (is_symbolic_v<Number>)
        {
            try
            {
                if (op.variables.empty())
                    throw ParserException({}, ParserExceptionCode::IncorrectOperation);

                const std::u32string& expression_str = boost::get<std::u32string>(op.function);
                std::u32string expr = expression_str;
                Expression<Number> expression(op.id, expr, const_cast<Solver<Number>*>(this));
                ExpressionNode<Number> function_expr;
                std::u32string::iterator iter = expr.begin();
                std::u32string::iterator end = expr.end();
                unicode::space_type space;
                if (!phrase_parse(iter, end, expression, space, function_expr))
                    throw MathException(IncorrectOperation);
                //the limit variables shadow same-named user variables inside the limited expression:
                //each of them is bound to its own identifier, not to the user's value
                for (const auto& variable : op.variables)
                {
                    Number v = Number(precision, variable.name);
                    PushTempVariable(variable.name, v);
                }
                Number result;
                try
                {
                    result = (*this)(function_expr);
                }
                catch (...)
                {
                    PopTempVariables(op.variables.size());
                    throw;
                }
                PopTempVariables(op.variables.size());

                Number direction_value = (*this)(op.direction);
                Number zero_direction(precision, U"0");
                //iterated limits: the variables are applied from the last one to the first one, so the first
                //variable is the outermost limit and owns the requested direction
                for (auto var_iter = op.variables.rbegin(); var_iter != op.variables.rend(); ++var_iter)
                {
                    Number value = (*this)(var_iter->value);
                    const Number& var_direction = (std::next(var_iter) == op.variables.rend()) ? direction_value : zero_direction;
                    result = limit(result, Number(precision, var_iter->name), value, var_direction);
                }
                return result;
            }
            catch (const MathException& e)
            {
                throw MathException(op.id, e.ex_id, op.pos, op.line);
            }
            catch (const ParserException&)
            {
                throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
            }
            catch (const std::bad_variant_access&)
            {
                throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
            }
            catch (...)
            {
                if constexpr (std::is_same_v<Number, Symbolic<Real>> || std::is_same_v<Number, Symbolic<Complex>>)
                    return Number(precision, std::u32string(U"nan"));
                throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
            }
        }
        else if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Complex> || std::is_same_v<Number, Rational>)
        {
            try
            {
                if (op.variables.empty())
                    throw ParserException({}, ParserExceptionCode::IncorrectOperation);
                const std::u32string& expression_str = boost::get<std::u32string>(op.function);
                int direction = LimitDirection(op.direction);
                bool point_has_unit_or_measure = false;
                for (const auto& variable : op.variables)
                    point_has_unit_or_measure = point_has_unit_or_measure || LimitPointHasUnitOrMeasure((*this)(variable.value));
                Number result{};
                if (point_has_unit_or_measure)
                {
                    if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Complex>)
                        result = NumericalLimitAtPoint(expression_str, op.variables, direction);
                    else
                        throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
                }
                else
                {
                    try
                    {
                        result = EvaluateLimitAtPoint(expression_str, op.variables, direction);
                    }
                    catch (...)
                    {
                        if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Complex>)
                            result = NumericalLimitAtPoint(expression_str, op.variables, direction);
                        else
                            throw;
                    }
                }
                //a numeric result cannot be infinite or undefined - the same overflow as everywhere else
                if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Complex>)
                {
                    if (result.IsInfinity() || result.IsNaN())
                        throw MathException(Overflow);
                }
                return result;
            }
            catch (const MathException& e)
            {
                throw MathException(op.id, e.ex_id, op.pos, op.line);
            }
            catch (const ParserException&)
            {
                throw;
            }
            catch (const std::bad_variant_access&)
            {
                throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
            }
            catch (...)
            {
                throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, op.line);
            }
        }
        else
        {
            throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, 1, op.line);
        }
    }

    Number operator()(DegreeMinuteSecondNode<Number> const& op) const
    {
        if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Array<Real>>)
        {
            Number res = (*this)(op.degrees).ToDegree() + minute((*this)(op.minutes));
            if (!op.seconds.number.empty())
                res = res + second((*this)(op.seconds));
            return res;
        }
        else
        {
            throw MathException(op.id, ParserExceptionCode::IncorrectOperation, op.pos, 1, op.line);
        }
    }

    Number RaiseDerivativePrecision(const Number& value) const
    {
        if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Complex>)
        {
            //the central difference keeps only about two thirds of the significant digits, so the function
            //is evaluated at a point raised to one and a half times the bit precision
            Number raised(value);
            int bits = raised.GetBitPrecision();
            raised.SetBitPrecision(bits + bits / 2 + 16);
            return raised;
        }
        else
        {
            return value;
        }
    }

    Number StepForNumericalDerivative(const Number& value) const
    {
        if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Complex>)
        {
            //the truncation error of the central difference is O(h^2), the rounding error is O(epsilon / h) with
            //epsilon = 10^(-decimal precision of the evaluation point); they balance at h ~ cbrt(epsilon) * max(|value|, 1)
            int bits = value.GetBitPrecision();
            int step_digits = std::max(1, MathHelper::ToDecimalPrecision(bits) / 3);
            int value_exponent = 0;
            if constexpr (std::is_same_v<Number, Real>)
                value_exponent = value.GetExp();
            else
                value_exponent = std::max(value.GetRe().GetExp(), value.GetIm().GetExp());
            int step_exponent = std::max(0, value_exponent) - step_digits;
            std::string step_str = std::string("1e") + std::to_string(step_exponent);
            if constexpr (std::is_same_v<Number, Real>)
                return Number(bits, step_str.c_str());
            else
                return Number(Real(bits, step_str.c_str()), Real(bits, "0"));
        }
        else
        {
            //Rational arithmetic is exact, there is no cancellation: only the O(h^2) truncation remains
            return Number(U"1/1000000000");
        }
    }

    Number EvaluateWithTempVariable(const std::u32string& expression_str, const std::u32string& variable, const Number& value) const
    {
        Solver<Number> sub_solver(precision, default_angle_measure, result_angle_measure, default_notation, im, Number(), symbols);
        sub_solver.parser_context = parser_context;
        sub_solver.id = id;
        sub_solver.exported_id = exported_id;
        sub_solver.res_pos = res_pos;
        sub_solver.cast_units = cast_units;
        sub_solver.max_cast_unit_size = max_cast_unit_size;
        sub_solver.cur_subscript = cur_subscript;
        sub_solver.dependencies = dependencies;
        Number value_copy = value;
        sub_solver.PushTempVariable(variable, value_copy);
        Number res;
        try
        {
            std::u32string expr = expression_str;
            Expression<Number> expression(id, expr, &sub_solver);
            ExpressionNode<Number> node;
            std::u32string::iterator iter = expr.begin();
            std::u32string::iterator end = expr.end();
            unicode::space_type space;
            if (!phrase_parse(iter, end, expression, space, node))
                throw MathException(IncorrectOperation);
            res = sub_solver(node);
        }
        catch (...)
        {
            sub_solver.PopTempVariables(1);
            throw;
        }
        sub_solver.PopTempVariables(1);
        return res;
    }

    Number NumericalDerivativeAtPoint(const std::u32string& expression_str, const std::u32string& variable, const Number& value) const
    {
        Number point = RaiseDerivativePrecision(value);
        Number h = StepForNumericalDerivative(point);
        Number plus = point + h;
        Number minus = point - h;
        Number f_plus = EvaluateWithTempVariable(expression_str, variable, plus);
        Number f_minus = EvaluateWithTempVariable(expression_str, variable, minus);
        return (f_plus - f_minus) / (h + h);
    }

    Number EvaluateWithTempVariables(const std::u32string& expression_str, const std::list<std::pair<std::u32string, Number>>& variable_values) const
    {
        Solver<Number> sub_solver(precision, default_angle_measure, result_angle_measure, default_notation, im, Number(), symbols);
        sub_solver.parser_context = parser_context;
        sub_solver.id = id;
        sub_solver.exported_id = exported_id;
        sub_solver.res_pos = res_pos;
        sub_solver.cast_units = cast_units;
        sub_solver.max_cast_unit_size = max_cast_unit_size;
        sub_solver.cur_subscript = cur_subscript;
        sub_solver.dependencies = dependencies;

        for (const auto& variable_value : variable_values)
        {
            Number value_copy = variable_value.second;
            sub_solver.PushTempVariable(variable_value.first, value_copy);
        }

        Number res;
        try
        {
            std::u32string expr = expression_str;
            Expression<Number> expression(id, expr, &sub_solver);
            ExpressionNode<Number> node;
            std::u32string::iterator iter = expr.begin();
            std::u32string::iterator end = expr.end();
            unicode::space_type space;
            if (!phrase_parse(iter, end, expression, space, node))
                throw MathException(IncorrectOperation);
            res = sub_solver(node);
        }
        catch (...)
        {
            sub_solver.PopTempVariables(variable_values.size());
            throw;
        }
        sub_solver.PopTempVariables(variable_values.size());
        return res;
    }

    Number ArrayElementBySubscript(const Number& array, const IdentifierNode<Number>& identifier, LogicalId error_id, int error_pos, 
        int error_line) const;

    Number MatrixElementBySubscript(const Number& matrix, const IdentifierNode<Number>& identifier, LogicalId error_id, int error_pos, 
        int error_line) const
    {
        //the matrix itself is a dependency, so its redefinition re-solves the expression
        IdentifierNode<Number> matrix_identifier;
        matrix_identifier.name = identifier.name;
        AddDependency(matrix_identifier);

        //split the subscript at the top-level comma into the row and the column part
        int depth = 0;
        size_t comma = std::u32string::npos;
        for (size_t i = 0; i < identifier.subscript.size(); ++i)
        {
            char32_t symbol = identifier.subscript[i];
            if (symbol == U'(' || symbol == U'[' || symbol == U'{')
                ++depth;
            else if (symbol == U')' || symbol == U']' || symbol == U'}')
                --depth;
            else if (symbol == U',' && depth == 0)
            {
                comma = i;
                break;
            }
        }

        if (comma == std::u32string::npos)
            throw SyntaxException(error_id, IncorrectOperation, U"Index of '" + identifier.name + U"' is not a pair", error_pos, 
                identifier.name.length(), error_line);

        std::u32string row_subscript = identifier.subscript.substr(0, comma);
        std::u32string column_subscript = identifier.subscript.substr(comma + 1);

        int indices[2] = {0, 0};
        const std::u32string* parts[2] = {&row_subscript, &column_subscript};
        for (int part = 0; part < 2; ++part)
        {
            const std::u32string& subscript = *parts[part];
            Number index_value;
            bool resolved = false;

            VariableNode<Number>* index_variable = FindVariable(subscript, U"");
            if (index_variable)
            {
                //a declared index variable is a dependency too, so its redefinition re-solves the expression
                IdentifierNode<Number> dependency;
                dependency.name = subscript;
                AddDependency(dependency);
                index_value = (*this)(index_variable->expression);
                resolved = true;
            }
            else
            {
                TempVariable* index_temp = FindTempVariable(subscript);
                if (index_temp)
                {
                    index_value = index_temp->second;
                    resolved = true;
                }
            }

            if (!resolved)
            {
                try
                {
                    indices[part] = StringToInt(subscript);
                    continue;
                }
                catch (const std::exception&)
                {
                    //the subscript part is an arbitrary expression; its result must be an integer
                    try
                    {
                        index_value = EvaluateWithTempVariables(subscript, {});
                        resolved = true;
                    }
                    catch (...)
                    {
                        throw SyntaxException(error_id, ArgumentIsOver, U"Index of '" + identifier.name + U"' is over", error_pos,
                            identifier.name.length(), error_line);
                    }
                }
            }

            if (resolved)
            {
                if (!index_value.IsSingleValue())
                    throw SyntaxException(error_id, IncorrectOperation, U"Index of '" + identifier.name + U"' is not an integer", error_pos,
                        identifier.name.length(), error_line);

                const typename Number::value_type& element = index_value.GetScalar();
                if constexpr (std::is_same_v<typename Number::value_type, Real>)
                {
                    if (!element.IsInteger())
                        throw SyntaxException(error_id, IncorrectOperation, U"Index of '" + identifier.name + U"' is not an integer", error_pos,
                            identifier.name.length(), error_line);
                }
                else
                {
                    //Rational and Complex elements are converted through their magnitude
                }
                try
                {
                    indices[part] = Number::MatrixElementToInt(element);
                }
                catch (const MathException&)
                {
                    throw SyntaxException(error_id, ArgumentIsOver, U"Index of '" + identifier.name + U"' is over", error_pos,
                        identifier.name.length(), error_line);
                }
            }
        }

        if (indices[0] < matrix.Rows() && indices[0] >= 0 && indices[1] < matrix.Columns() && indices[1] >= 0)
            return Number(matrix.Get(indices[0], indices[1]));
        throw SyntaxException(error_id, ArgumentIsOver, U"Index of '" + identifier.name + U"' is over", error_pos, identifier.name.length(), 
            error_line);
    }

    //Resolves the single subscript expression of a vector element access v{i}
    Number VectorElementBySubscript(const Number& vector_value, const IdentifierNode<Number>& identifier, LogicalId error_id, int error_pos,
        int error_line) const
    {
        //the vector itself is a dependency, so its redefinition re-solves the expression
        IdentifierNode<Number> vector_identifier;
        vector_identifier.name = identifier.name;
        AddDependency(vector_identifier);

        const std::u32string& subscript = identifier.subscript;
        Number index_value;
        bool resolved = false;

        //the subscript is looked up as a declared variable, a temp variable, a literal or an expression
        VariableNode<Number>* index_variable = FindVariable(subscript, U"");
        if (index_variable)
        {
            //a declared index variable is a dependency too, so its redefinition re-solves the expression
            IdentifierNode<Number> dependency;
            dependency.name = subscript;
            AddDependency(dependency);
            index_value = (*this)(index_variable->expression);
            resolved = true;
        }
        else
        {
            TempVariable* index_temp = FindTempVariable(subscript);
            if (index_temp)
            {
                index_value = index_temp->second;
                resolved = true;
            }
        }

        int index = 0;
        if (!resolved)
        {
            try
            {
                index = StringToInt(subscript);
            }
            catch (const std::exception&)
            {
                //the subscript is an arbitrary expression; its result must be an integer
                try
                {
                    index_value = EvaluateWithTempVariables(subscript, {});
                }
                catch (...)
                {
                    throw SyntaxException(error_id, ArgumentIsOver, U"Index of '" + identifier.name + U"' is over", error_pos,
                        identifier.name.length(), error_line);
                }
                resolved = true;
            }
        }

        if (resolved)
        {
            if (!index_value.IsSingleValue())
                throw SyntaxException(error_id, IncorrectOperation, U"Index of '" + identifier.name + U"' is not an integer", error_pos,
                    identifier.name.length(), error_line);
            const typename Number::value_type& element = index_value.GetScalar();
            if constexpr (std::is_same_v<typename Number::value_type, Real>)
            {
                if (!element.IsInteger())
                    throw SyntaxException(error_id, IncorrectOperation, U"Index of '" + identifier.name + U"' is not an integer", error_pos,
                        identifier.name.length(), error_line);
            }
            else
            {
                //Rational and Complex elements are converted through their magnitude
            }
            try
            {
                index = Number::VectorElementToInt(element);
            }
            catch (const MathException&)
            {
                throw SyntaxException(error_id, ArgumentIsOver, U"Index of '" + identifier.name + U"' is over", error_pos,
                    identifier.name.length(), error_line);
            }
        }

        if (index < vector_value.Size() && index >= 0)
            return Number(vector_value.Get(index));

        throw SyntaxException(error_id, ArgumentIsOver, U"Index of '" + identifier.name + U"' is over", error_pos, identifier.name.length(), 
            error_line);
    }

    Number NumericalDerivativeAtPoint(const std::u32string& expression_str, const std::list<DerivativeVariableNode<Number>>& variables) const
    {
        auto var_iter = variables.begin();
        std::u32string first_variable = var_iter->name;
        Number first_value = RaiseDerivativePrecision((*this)(var_iter->value));

        std::list<std::pair<std::u32string, Number>> other_variables;
        ++var_iter;
        for (; var_iter != variables.end(); ++var_iter)
        {
            Number value = (*this)(var_iter->value);
            other_variables.emplace_back(var_iter->name, value);
        }

        auto evaluate_at =
            [&](const Number& value) -> Number
            {
                std::list<std::pair<std::u32string, Number>> variable_values = other_variables;
                variable_values.emplace_front(first_variable, value);
                return EvaluateWithTempVariables(expression_str, variable_values);
            };

        Number h = StepForNumericalDerivative(first_value);
        Number plus = first_value + h;
        Number minus = first_value - h;
        Number f_plus = evaluate_at(plus);
        Number f_minus = evaluate_at(minus);
        return (f_plus - f_minus) / (h + h);
    }

    bool HasUserFunctionCall(const std::u32string& expression_str) const
    {
        auto is_identifier_char =
            [](char32_t c) -> bool
            {
                return (c >= U'a' && c <= U'z') || (c >= U'A' && c <= U'Z') || (c >= U'0' && c <= U'9') || c == U'_';
            };

        for (const auto& func : symbols->functions)
        {
            const std::u32string& name = func.name.name;
            size_t pos = 0;
            while ((pos = expression_str.find(name, pos)) != std::u32string::npos)
            {
                size_t name_end = pos + name.size();
                bool prev_ok = (pos == 0) || !is_identifier_char(expression_str[pos - 1]);
                size_t after = name_end;
                while (after < expression_str.size() && expression_str[after] == U' ')
                    ++after;
                bool is_call = (after < expression_str.size()) && (expression_str[after] == U'(');
                if (prev_ok && is_call)
                    return true;
                ++pos;
            }
        }
        return false;
    }

    Number NumericalDefiniteIntegral(const std::u32string& expression_str, const std::u32string& variable,
        const Number& lower, const Number& upper) const
    {
        if constexpr (!std::is_same_v<Number, Real> && !std::is_same_v<Number, Complex>)
            throw MathException(IncorrectOperation);

        if (lower.IsInfinity() || upper.IsInfinity())
            throw MathException(IncorrectOperation);

        Solver<Number> sub_solver(precision, default_angle_measure, result_angle_measure, default_notation, im, Number(), symbols);
        sub_solver.parser_context = parser_context;
        sub_solver.id = id;
        sub_solver.exported_id = exported_id;
        sub_solver.res_pos = res_pos;
        sub_solver.cast_units = cast_units;
        sub_solver.max_cast_unit_size = max_cast_unit_size;
        sub_solver.cur_subscript = cur_subscript;
        sub_solver.dependencies = dependencies;

        std::u32string expr = expression_str;
        Expression<Number> expression(sub_solver.id, expr, &sub_solver);
        ExpressionNode<Number> node;
        std::u32string::iterator iter = expr.begin();
        std::u32string::iterator end = expr.end();
        unicode::space_type space;
        if (!phrase_parse(iter, end, expression, space, node))
            throw MathException(IncorrectOperation);

        auto evaluate_at =
            [&](const Number& value) -> Number
            {
                Number value_copy = value;
                sub_solver.PushTempVariable(variable, value_copy);
                Number res;
                try
                {
                    res = sub_solver(node);
                }
                catch (...)
                {
                    sub_solver.PopTempVariables(1);
                    throw;
                }
                sub_solver.PopTempVariables(1);
                return res;
            };

        auto make_number =
            [&](const Real& re) -> Number
            {
                return Number(re);
            };

        auto magnitude =
            [&](const Number& value) -> Real
            {
                if constexpr (std::is_same_v<Number, Complex>)
                    return abs(value).GetRe();
                else
                    return abs(value);
            };

        Number a = lower;
        Number b = upper;
        Number two = make_number(Real(precision, 2));
        Number six = make_number(Real(precision, 6));
        Number fifteen = make_number(Real(precision, 15));

        Number c = (a + b) / two;
        Number fa = evaluate_at(a);
        Number fb = evaluate_at(b);
        Number fc = evaluate_at(c);

        auto simpson =
            [&](const Number& left, const Number& right, const Number& f_left, const Number& f_mid, const Number& f_right) -> Number
            {
                return (right - left) / six * (f_left + f_right + f_mid * two + f_mid * two);
            };

        Number S = simpson(a, b, fa, fc, fb);
        std::string tol_str = std::string("1e-") + std::to_string(precision + 2);
        Number eps = make_number(Real(precision, tol_str.c_str()));

        std::function<Number(const Number&, const Number&, const Number&, const Number&,
            const Number&, const Number&, const Number&, int)> adaptive =
            [&](const Number& left, const Number& right, const Number& tol, const Number& estimate, const Number& f_left,
                const Number& f_right, const Number& f_mid, int depth) -> Number
            {
                Number mid = (left + right) / two;
                Number left_mid = (left + mid) / two;
                Number right_mid = (mid + right) / two;
                Number f_left_mid = evaluate_at(left_mid);
                Number f_right_mid = evaluate_at(right_mid);
                Number left_estimate = simpson(left, mid, f_left, f_left_mid, f_mid);
                Number right_estimate = simpson(mid, right, f_mid, f_right_mid, f_right);
                Number total_estimate = left_estimate + right_estimate;
                if (depth <= 0 || magnitude(total_estimate - estimate) <= magnitude(tol * fifteen))
                    return total_estimate + (total_estimate - estimate) / fifteen;
                Number half_tol = tol / two;
                return adaptive(left, mid, half_tol, left_estimate, f_left, f_mid, f_left_mid, depth - 1) + 
                    adaptive(mid, right, half_tol, right_estimate, f_mid, f_right, f_right_mid, depth - 1);
            };

        return adaptive(a, b, eps, S, fa, fb, fc, 20);
    }

    Number EvaluateDerivativeAtPoint(const std::u32string& expression_str, const std::u32string& variable, const Number& value) const
    {
        std::lock_guard<std::mutex> lock(giac_evaluation_mutex);
        GiacMpfrStateGuard mpfr_guard;
        GiacOutputGuard output_guard;
        giac::context ctx;
        if constexpr (!std::is_same_v<Number, Rational>)
            giac::decimal_digits(std::max(1, precision + 1), &ctx);
        giac::gen expr_gen = ParseGen(TranslateGiacFunctionNames(ToBasicString(expression_str)), &ctx);
        giac::identificateur var_id(ToBasicString(variable));
        giac::gen var_gen(var_id);
        giac::gen value_gen = NumberToGiac(value);
        giac::gen derivative = giac::derive(expr_gen, var_gen, &ctx);
        giac::gen res = giac::subst(derivative, var_gen, value_gen, false, &ctx);
        if constexpr (std::is_same_v<Number, Rational>)
            res = giac::normal(res, &ctx);
        else
            res = giac::evalf(res, 1, &ctx);
        return FromGiac<Number>(res, precision);
    }

    Number EvaluateDerivativeAtPoint(const std::u32string& expression_str, const std::list<DerivativeVariableNode<Number>>& variables) const
    {
        std::lock_guard<std::mutex> lock(giac_evaluation_mutex);
        GiacMpfrStateGuard mpfr_guard;
        GiacOutputGuard output_guard;
        giac::context ctx;
        if constexpr (!std::is_same_v<Number, Rational>)
            giac::decimal_digits(std::max(1, precision + 1), &ctx);
        giac::gen expr_gen = ParseGen(TranslateGiacFunctionNames(ToBasicString(expression_str)), &ctx);

        auto var_iter = variables.begin();
        giac::identificateur first_var_id(ToBasicString(var_iter->name));
        giac::gen first_var_gen(first_var_id);
        Number first_value = (*this)(var_iter->value);
        giac::gen first_value_gen = NumberToGiac(first_value);

        giac::gen res = giac::derive(expr_gen, first_var_gen, &ctx);
        res = giac::subst(res, first_var_gen, first_value_gen, false, &ctx);

        ++var_iter;
        for (; var_iter != variables.end(); ++var_iter)
        {
            giac::identificateur var_id(ToBasicString(var_iter->name));
            giac::gen var_gen(var_id);
            Number value = (*this)(var_iter->value);
            giac::gen value_gen = NumberToGiac(value);
            res = giac::subst(res, var_gen, value_gen, false, &ctx);
        }

        if constexpr (std::is_same_v<Number, Rational>)
            res = giac::normal(res, &ctx);
        else
            res = giac::evalf(res, 1, &ctx);
        return FromGiac<Number>(res, precision);
    }

    Number operator()(FunctionParamNode<Number> const& expr) const
    {
        return boost::apply_visitor(*this, expr.op);
    }

    Number operator()(NoFencesFunctionCallNode<Number> const& op) const
    {
        CheckBreak(parser_context);
        throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
    }

    Number operator()(IdentifierNode<Number> const& op) const
    {
        CheckBreak(parser_context);
        if constexpr (is_symbolic_v<Number>)
        {
            if (!op.subscript.empty())
                throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.name + U"' not found", op.pos, op.name.length(), op.line);
            AddDependency(op);
            auto* t = FindTempVariable(op.name);
            if (t)
                return t->second;
            auto* v = FindVariable(op.name, op.subscript);
            if (v)
            {
                LogicalId _id = id;
                bool _exported_id = exported_id;
                id = v->id;
                exported_id = v->exported;
                try
                {
                    Number res = (*this)(v->expression);
                    id = _id;
                    exported_id = _exported_id;
                    return res;
                }
                catch (...)
                {
                    id = _id;
                    exported_id = _exported_id;
                    throw;
                }
            }
            auto* var = FindBuiltinVariable(op.name);
            if (var)
            {
                try
                {
                    auto pv = std::get<typename SolverSymbols<Number>::PrecisionVariable>(*var);
                    return (*pv)(precision);
                }
                catch (const std::bad_variant_access&)
                {
                }
            }
            Number builtin_id_val;
            if (FindBuiltinIdentifier(op.name, builtin_id_val))
                return builtin_id_val;
            if constexpr (is_symbolic_v<Number>)
            {
                if (op.name == U"I" ||
                    (op.name == U"i" && im == U"i") ||
                    (op.name == U"j" && im == U"j"))
                    return Number(precision, std::string("I"));
            }
            return Number(precision, op.name);
        }
        else
        {
            throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
        }
    }

    Number operator()(ImplicitStringMulNode<Number> const& op) const
    {
        CheckBreak(parser_context);
        if constexpr (is_symbolic_v<Number>)
        {
            if (op.identifier.name == std::u32string(1, 0x221E))
                throw SyntaxException(op.id, SyntaxError, op.pos, static_cast<int>(op.identifier.name.length()), op.line);
            if (!op.identifier.subscript.empty())
                throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.identifier.name + U"' not found", op.pos, op.identifier.name.length(), op.line);
            AddDependency(op.identifier);
            auto* t = FindTempVariable(op.identifier.name);
            if (t)
                return (*this)(op.left) * t->second;
            auto* v = FindVariable(op.identifier.name, op.identifier.subscript);
            if (v)
            {
                LogicalId _id = id;
                id = v->id;
                Number res = (*this)(v->expression);
                id = _id;
                return (*this)(op.left) * res;
            }
            auto* var = FindBuiltinVariable(op.identifier.name);
            if (var)
            {
                try
                {
                    auto pv = std::get<typename SolverSymbols<Number>::PrecisionVariable>(*var);
                    return (*this)(op.left) * (*pv)(precision);
                }
                catch (const std::bad_variant_access&)
                {
                }
            }
            Number builtin_id_val;
            if (FindBuiltinIdentifier(op.identifier.name, builtin_id_val))
                return (*this)(op.left) * builtin_id_val;
            if constexpr (is_symbolic_v<Number>)
            {
                if (op.identifier.name == U"I" ||
                    (op.identifier.name == U"i" && im == U"i") ||
                    (op.identifier.name == U"j" && im == U"j"))
                    return (*this)(op.left) * Number(precision, std::string("I"));
            }
            return (*this)(op.left) * Number(precision, op.identifier.name);
        }
        else
        {
            throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
        }
    }

    Number operator()(ImplicitDivMulNode<Number> const& op) const
    {
        CheckBreak(parser_context);
        if constexpr (is_symbolic_v<Number>)
        {
            AddDependency(op.identifier);
            auto* t = FindTempVariable(op.identifier.name);
            if (t)
            {
                return (*this)(op.upper) / (*this)(op.lower) * t->second;
            }
            auto* v = FindVariable(op.identifier.name, op.identifier.subscript);
            if (v)
            {
                LogicalId _id = id;
                id = v->id;
                Number res = (*this)(v->expression);
                id = _id;
                return (*this)(op.upper) / (*this)(op.lower) * res;
            }
            auto* var = FindBuiltinVariable(op.identifier.name);
            if (var)
            {
                try
                {
                    auto pv = std::get<typename SolverSymbols<Number>::PrecisionVariable>(*var);
                    return (*this)(op.upper) / (*this)(op.lower) * (*pv)(precision);
                }
                catch (const std::bad_variant_access&)
                {
                }
            }
            Number val;
            if (FindBuiltinIdentifier(op.identifier.name, val))
            {
                return (*this)(op.upper) / (*this)(op.lower) * val;
            }
            if constexpr (is_symbolic_v<Number>)
            {
                if (op.identifier.name == U"I" ||
                    (op.identifier.name == U"i" && im == U"i") ||
                    (op.identifier.name == U"j" && im == U"j"))
                    return (*this)(op.upper) / (*this)(op.lower) * Number(precision, std::string("I"));
            }
            return (*this)(op.upper) / (*this)(op.lower) * Number(precision, op.identifier.name);
        }
        else
        {
            throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
        }
    }

    Number operator()(ImplicitMulNode<Number> const& op) const
    {
        Number arg1 = (*this)(op.before);
        Number arg2 = (*this)(op.inside_braces);
        return arg1 * arg2;
    }

    Number operator()(ImplicitFractionMulNode<Number> const& op) const
    {
        Number arg1 = (*this)(op.numerator);
        Number arg2 = (*this)(op.denominator);
        return arg1 / arg2 * (*this)(op.identifier);
    }

    Number operator()(ImplicitFunctionMulNode<Number> const& op) const
    {
        return (*this)(op.left) * (*this)(op.function_call);
    }

    Number operator()(ImplicitPostFunctionMulNode<Number> const& op) const
    {
        return (*this)(op.function_call) * (*this)(op.right);
    }

    Number operator()(CompareNode<Number> const& op) const
    {
        Number left = (*this)(op.left);
        Number right = (*this)(op.right);
        if (op.sign == U"<")
            return left < right ? Number(precision, 1) : Number(precision, 0);
        else if (op.sign == U">")
            return left > right ? Number(precision, 1) : Number(precision, 0);
        else if (op.sign == U"<=")
            return left <= right ? Number(precision, 1) : Number(precision, 0);
        else if (op.sign == U">=")
            return left >= right ? Number(precision, 1) : Number(precision, 0);
        else if (op.sign == U"==")
            return left == right ? Number(precision, 1) : Number(precision, 0);
        else if (op.sign == U"<>")
            return left != right ? Number(precision, 1) : Number(precision, 0);
        throw SyntaxException(op.id, ArgumentIsOver, op.pos, op.line);
    }

    Number operator()(LoopNode<Number> const& op) const
    {
        if constexpr (is_symbolic_v<Number>)
        {
            throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
        }
        else
        {
            Number counter = (*this)(op.counter.expression);
            PushTempVariable(op.counter.name.name, counter);
            Number counter_max;
            Number res;
            try
            {
                counter_max = (*this)(op.counter_max);
                res = (*this)(op.loop_var.expression);
            }
            catch (...)
            {
                PopTempVariables(1);
                throw;
            }
            PushTempVariable(op.loop_var.name.name, res);
            while (counter_max != 0)
            {
                CheckBreak(parser_context);

                try
                {
                    res = (*this)(op.loop_expression.expression);
                    SetTempVariable(op.loop_expression.name.name, res);
                    counter = (*this)(op.counter_increment.expression);
                    SetTempVariable(op.counter.name.name, counter);
                    counter_max = (*this)(op.counter_max);
                }
                catch (...)
                {
                    PopTempVariables(2);
                    throw;
                }
            }
            PopTempVariables(2);
            return res;
        }
    }

    Number operator()(ForLoopNode<Number> const& op) const
    {
        if (op.statements.back().type() == typeid(FunctionNode<Number>))
            throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);

        Number counter = (*this)(op.counter.expression);
        PushTempVariable(op.counter.name.name, counter);
        size_t pushed = 1;
        Number condition_value;
        try
        {
            condition_value = (*this)(op.condition);
        }
        catch (...)
        {
            PopTempVariables(pushed);
            throw;
        }
        //the body never executes, so the value of the loop is undefined
        if (condition_value == 0)
        {
            PopTempVariables(pushed);
            throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
        }

        LogicalId outer_id = id;
        LogicalId base_id = outer_id;
        base_id.push_back(0);

        Number res;
        while (condition_value != 0)
        {
            CheckBreak(parser_context);

            //block statements run with synthesized ids (the statement's id + [0, index]) so that a function
            //defined by one statement is visible to the following statements through FindFunction's IsLess gate
            int statement_index = 0;
            try
            {
                for (const auto& statement : op.statements)
                {
                    LogicalId statement_id = base_id;
                    statement_id.push_back(statement_index);
                    ++statement_index;
                    id = statement_id;
                    if (statement.type() == typeid(VariableNode<Number>))
                    {
                        //an assignment writes to a loop-local temp variable: it is created on the first write, so the right side reads 
                        //the outer user variable in the first iteration and the accumulated value in the following ones
                        const VariableNode<Number>& assignment = boost::get<VariableNode<Number>>(statement);
                        res = (*this)(assignment.expression);
                        if (FindTempVariable(assignment.name.name))
                            SetTempVariable(assignment.name.name, res);
                        else
                        {
                            PushTempVariable(assignment.name.name, res);
                            ++pushed;
                        }
                    }
                    else if (statement.type() == typeid(FunctionNode<Number>))
                    {
                        AddFunction(boost::get<FunctionNode<Number>>(statement));
                    }
                    else
                    {
                        res = (*this)(boost::get<ExpressionNode<Number>>(statement));
                    }
                }
                id = outer_id;
                counter = (*this)(op.counter_increment.expression);
                SetTempVariable(op.counter.name.name, counter);
                condition_value = (*this)(op.condition);
            }
            catch (...)
            {
                id = outer_id;
                PopTempVariables(pushed);
                throw;
            }
        }
        id = outer_id;
        PopTempVariables(pushed);
        return res;
    }

    Number operator()(IfNode<Number> const& op) const
    {
        //the value of the expression is the value of the last statement of the executed branch, so neither branch can end with a function definition
        if (op.then_statements.back().type() == typeid(FunctionNode<Number>) || op.else_statements.back().type() == typeid(FunctionNode<Number>))
            throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);

        //the condition works for the symbolic parsers as well: the comparisons (the Symbolic ordering operators) are exact for numeric values
        Number condition_value = (*this)(op.condition);
        const typename IfNode<Number>::BlockStatements& statements = condition_value != 0 ? op.then_statements : op.else_statements;

        LogicalId outer_id = id;
        LogicalId base_id = outer_id;
        base_id.push_back(0);

        size_t pushed = 0;
        Number res;
        //branch statements run with synthesized ids (the statement's id + [0, index]) so that a function
        //defined by one statement is visible to the following statements through FindFunction's IsLess gate
        int statement_index = 0;
        try
        {
            for (const auto& statement : statements)
            {
                LogicalId statement_id = base_id;
                statement_id.push_back(statement_index);
                ++statement_index;
                id = statement_id;
                if (statement.type() == typeid(VariableNode<Number>))
                {
                    //an assignment writes to an if-local temp variable: it is created on the first write,
                    //so the right side reads the outer user variable before the first assignment and the assigned value after it
                    const VariableNode<Number>& assignment = boost::get<VariableNode<Number>>(statement);
                    res = (*this)(assignment.expression);
                    if (FindTempVariable(assignment.name.name))
                        SetTempVariable(assignment.name.name, res);
                    else
                    {
                        PushTempVariable(assignment.name.name, res);
                        ++pushed;
                    }
                }
                else if (statement.type() == typeid(FunctionNode<Number>))
                {
                    AddFunction(boost::get<FunctionNode<Number>>(statement));
                }
                else
                {
                    res = (*this)(boost::get<ExpressionNode<Number>>(statement));
                }
            }
        }
        catch (...)
        {
            id = outer_id;
            PopTempVariables(pushed);
            throw;
        }
        id = outer_id;
        PopTempVariables(pushed);
        return res;
    }

    Number operator()(ArrayNode<Number> const& op) const
    {
        if constexpr (std::is_same_v<Number, Array<Real>>)
        {
            CheckBreak(parser_context);
            Number res;
            for (auto& operand : op.array)
            {
                CheckBreak(parser_context);
                res.Add((*this)(operand));
            }
            return res;
        }
        else if constexpr (is_matrix_v<Number>)
        {
            CheckBreak(parser_context);
            if (op.array.empty())
                throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);

            //a literal whose operands are all plain scalars (no nested groups) is a single row (a,b,c);
            //a literal with nested groups stacks the evaluated blocks vertically (((a),(b))), all blocks must share the column count
            bool has_array_group = false;
            for (auto& operand : op.array)
            {
                //a nested group may sit inside ExpressionNode wrappers, they are skipped;
                //an operation chain that starts with a parenthesized operand is not a group
                const ExpressionNode<Number>* current = &operand;
                while (true)
                {
                    if (!current->rest.empty())
                        break;
                    if (current->first.type() == typeid(ArrayNode<Number>))
                    {
                        has_array_group = true;
                        break;
                    }
                    if (current->first.type() == typeid(ExpressionNode<Number>))
                    {
                        current = &boost::get<ExpressionNode<Number>>(current->first);
                        continue;
                    }
                    break;
                }
                if (has_array_group)
                    break;
            }

            std::vector<Number> values;
            for (auto& operand : op.array)
            {
                CheckBreak(parser_context);
                values.push_back((*this)(operand));
            }

            if (!has_array_group)
            {
                bool all_single_values = true;
                for (auto& value : values)
                {
                    if (!value.IsSingleValue())
                    {
                        all_single_values = false;
                        break;
                    }
                }
                if (all_single_values)
                {
                    Number res;
                    res.Resize(1, (int)values.size(), values[0].GetScalar());
                    for (int column = 0; column < (int)values.size(); ++column)
                        res.Element(0, column) = values[column].GetScalar();
                    return res;
                }
            }

            Number res = values[0];
            for (size_t i = 1; i < values.size(); ++i)
            {
                if (values[i].Columns() != res.Columns())
                    throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
                res.AppendRows(values[i]);
            }
            if (res.Rows() == 0 || res.Columns() == 0)
                throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
            return res;
        }
        else if constexpr (is_vector_v<Number>)
        {
            CheckBreak(parser_context);
            if (op.array.empty())
                throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);

            //a single operand is a parenthesized vector, not a wrapping group: ((a,b)) is the same vector as (a,b)
            if (op.array.size() == 1)
            {
                Number value = (*this)(op.array.front());
                if (!value.IsEmpty())
                    return value;
            }

            //a literal builds a column vector: every operand contributes exactly one element
            Number res;
            for (auto& operand : op.array)
            {
                CheckBreak(parser_context);
                Number value = (*this)(operand);
                if (!value.IsSingleValue())
                    throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
                res.Add(value.GetScalar());
            }
            return res;
        }
        else if constexpr (is_symbolic_v<Number>)
        {
            //the literal is built directly as a giac matrix: flat scalars form a single row,
            //nested groups contribute their rows; all rows must have the same length
            CheckBreak(parser_context);
            if (op.array.empty())
                throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);

            bool h = false;
            for (auto& operand : op.array)
            {
                //a nested group may sit inside ExpressionNode wrappers, they are skipped;
                //an operation chain that starts with a parenthesized operand is not a group
                const ExpressionNode<Number>* current = &operand;
                while (true)
                {
                    if (!current->rest.empty())
                        break;
                    if (current->first.type() == typeid(ArrayNode<Number>))
                    {
                        h = true;
                        break;
                    }
                    if (current->first.type() == typeid(ExpressionNode<Number>))
                    {
                        current = &boost::get<ExpressionNode<Number>>(current->first);
                        continue;
                    }
                    break;
                }
                if (h)
                    break;
            }

            std::vector<Number> values;
            for (auto& operand : op.array)
            {
                CheckBreak(parser_context);
                values.push_back((*this)(operand));
            }

            //a single operand is a parenthesized expression, not a one-element matrix:
            //a plain operand like (x) and a group whose value is a scalar like ((x)) or ((2)*3) both return that scalar
            if (values.size() == 1 && (!h || values[0].expr->type != giac::_VECT))
                return values[0];

            bool all_scalars = true;
            for (auto& value : values)
            {
                if (value.expr->type == giac::_VECT)
                {
                    all_scalars = false;
                    break;
                }
            }

            giac::vecteur rows;
            if (!h && all_scalars)
            {
                giac::vecteur row;
                for (auto& value : values)
                    row.push_back(*value.expr);
                rows.push_back(giac::gen(row));
            }
            else
            {
                for (auto& value : values)
                {
                    if (value.expr->type == giac::_VECT)
                    {
                        for (const auto& block : *value.expr->_VECTptr)
                        {
                            if (block.type == giac::_VECT)
                                rows.push_back(block);
                            else
                                rows.push_back(giac::gen(giac::vecteur(1, block)));
                        }
                    }
                    else
                        rows.push_back(giac::gen(giac::vecteur(1, *value.expr)));
                }
            }

            if (!rows.empty() && rows[0].type == giac::_VECT)
            {
                size_t columns = rows[0]._VECTptr->size();
                if (columns == 0)
                    throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
                for (const auto& row : rows)
                {
                    if (row.type != giac::_VECT || row._VECTptr->size() != columns)
                        throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
                }
            }
            else
            {
                throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
            }

            Number res(precision);
            *res.expr = giac::gen(rows, giac::_MATRIX__VECT);
            return res;
        }
        else
        {
            throw MathException(op.id, IncorrectOperation, op.pos, 1, op.line);
        }
    }

    Number operator()(ScriptNode<Number> const& script, LogicalId _id, AngleMeasure _default_angle_measure,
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

        Number res;
        if constexpr (is_symbolic_v<Number>)
        {
            try
            {
                BOOST_FOREACH(typename ScriptNode<Number>::Operand const& op, script.list)
                {
                    CheckBreak(parser_context);
                    //an equation statement or a system of them at the top level of the script is remembered to solve
                    //its variables later, a bare identifier statement asks the remembered equations for the variable's value
                    if (op.type() == typeid(ExpressionNode<Number>))
                    {
                        const ExpressionNode<Number>& root = RootOperand(boost::get<ExpressionNode<Number>>(op));
                        if (root.rest.empty())
                        {
                            if (root.first.type() == typeid(CompareNode<Number>))
                            {
                                const CompareNode<Number>& compare = boost::get<CompareNode<Number>>(root.first);
                                if (compare.sign == U"==")
                                {
                                    res = RememberEquation(compare);
                                    continue;
                                }
                            }
                            else if (root.first.type() == typeid(ArrayNode<Number>))
                            {
                                const ArrayNode<Number>& array = boost::get<ArrayNode<Number>>(root.first);
                                //a system is a literal whose every element is an equation
                                bool equations = !array.array.empty();
                                BOOST_FOREACH(const ExpressionNode<Number>& element, array.array)
                                {
                                    const ExpressionNode<Number>& element_root = RootOperand(element);
                                    if (!element_root.rest.empty() || element_root.first.type() != typeid(CompareNode<Number>) ||
                                        boost::get<CompareNode<Number>>(element_root.first).sign != U"==")
                                    {
                                        equations = false;
                                        break;
                                    }
                                }
                                if (equations)
                                {
                                    res = RememberEquations(array);
                                    continue;
                                }
                            }
                            else if (root.first.type() == typeid(IdentifierNode<Number>))
                            {
                                Number value;
                                if (SolveEquationsForIdentifier(boost::get<IdentifierNode<Number>>(root.first), value))
                                {
                                    res = value;
                                    continue;
                                }
                            }
                        }
                    }
                    res = boost::apply_visitor(*this, op);
                }
            }
            catch (const MathException& e)
            {
                throw MathException(id, e.ex_id, -1, -1);
            }
            catch (const ParserException&)
            {
                throw;
            }
            catch (...)
            {
                if constexpr (std::is_same_v<Number, Symbolic<Real>> || std::is_same_v<Number, Symbolic<Complex>>)
                    return Number(precision, std::u32string(U"nan"));
                throw;
            }
        }
        else
        {
            BOOST_FOREACH(typename ScriptNode<Number>::Operand const& op, script.list)
            {
                CheckBreak(parser_context);
                res = boost::apply_visitor(*this, op);
            }
        }

        if constexpr (std::is_same_v<Number, Real> || std::is_same_v<Number, Matrix<Real>> || std::is_same_v<Number, Matrix<Complex>> ||
            std::is_same_v<Number, Vector<Real>> || std::is_same_v<Number, Vector<Complex>>)
        {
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
        }
        return res;
    }

    void PushTempVariable(const std::u32string& name, Number& value) const
    {
        symbols->temp_variables.push_back(TempVariable(name, value));
    }

    //Builds the giac equation of the comparison's sides
    giac::gen EquationValue(const ExpressionNode<Number>& left, const ExpressionNode<Number>& right) const
    {
        Number first = (*this)(left);
        Number second = (*this)(right);
        return giac::symb_equal(*first.expr, *second.expr);
    }

    //The grammar wraps a statement's operand in an extra ExpressionNode, the root operand stands after unwrapping it
    static const ExpressionNode<Number>& RootOperand(const ExpressionNode<Number>& statement)
    {
        const ExpressionNode<Number>* root = &statement;
        while (root->rest.empty() && root->first.type() == typeid(ExpressionNode<Number>))
            root = &boost::get<ExpressionNode<Number>>(root->first);
        return *root;
    }

    //The equations are remembered per the statement's position: re-parsing the same row replaces its equations
    void RememberEquationValue(const LogicalId& position, const Number& value) const
    {
        for (auto& equation : symbols->equations)
        {
            if (equation.first == position)
            {
                equation.second = value;
                return;
            }
        }
        symbols->equations.push_back(std::make_pair(position, value));
    }

    //The equation statement is remembered to solve its variables later, the result prints the equation like a vector literal
    Number RememberEquation(const CompareNode<Number>& compare) const
    {
        giac::vecteur equations;
        equations.push_back(EquationValue(compare.left, compare.right));
        AddEquationDependencies(equations);
        Number res(precision);
        *res.expr = giac::gen(equations);
        RememberEquationValue(compare.id, res);
        Number echo(precision);
        //the single-row matrix form prints the equation bypassing the format pipeline, which cannot parse the equal sign
        *echo.expr = Number::SymbolicVectorResult(equations);
        return echo;
    }

    //The system statement is remembered as one entry holding all its equations, the result prints them like a vector literal
    Number RememberEquations(const ArrayNode<Number>& system) const
    {
        giac::vecteur equations;
        BOOST_FOREACH(const ExpressionNode<Number>& element, system.array)
        {
            const ExpressionNode<Number>& element_root = RootOperand(element);
            const CompareNode<Number>& compare = boost::get<CompareNode<Number>>(element_root.first);
            equations.push_back(EquationValue(compare.left, compare.right));
        }
        AddEquationDependencies(equations);
        Number res(precision);
        *res.expr = giac::gen(equations);
        RememberEquationValue(system.id, res);
        Number echo(precision);
        *echo.expr = Number::SymbolicVectorResult(equations);
        return echo;
    }

    //The unknowns of the equations become dependencies of the statement, so the rows using them re-solve when the equations change
    void AddEquationDependencies(const giac::vecteur& equations) const
    {
        if (!dependencies)
            return;
        for (const auto& equation : equations)
        {
            for (auto& name : giac::lidnt(equation))
            {
                std::u32string unknown = ToUtfString(name._IDNTptr->name());
                if (std::find(dependencies->begin(), dependencies->end(), unknown) == dependencies->end())
                    dependencies->push_back(unknown);
            }
        }
    }

    //Tells whether the equations of a remembered statement mention the unknown
    static bool MentionsUnknown(const Number& equations, const std::u32string& name)
    {
        const giac::gen& value = *equations.expr;
        if (value.type == giac::_VECT)
        {
            for (const auto& equation : *value._VECTptr)
                for (const auto& unknown : giac::lidnt(equation))
                    if (ToUtfString(unknown._IDNTptr->name()) == name)
                        return true;
            return false;
        }
        for (const auto& unknown : giac::lidnt(value))
            if (ToUtfString(unknown._IDNTptr->name()) == name)
                return true;
        return false;
    }

    //A bare identifier statement asks the remembered equations for the value of the variable,
    //a name that is a variable of any kind keeps its normal meaning
    bool SolveEquationsForIdentifier(const IdentifierNode<Number>& identifier, Number& res) const
    {
        Number builtin_value;
        if (!identifier.subscript.empty() || FindTempVariable(identifier.name) || FindVariable(identifier.name, identifier.subscript) ||
            FindBuiltinVariable(identifier.name) || FindBuiltinIdentifier(identifier.name, builtin_value))
            return false;
        AddDependency(identifier);
        //the latest statement defining the variable supersedes the earlier ones, like an assignment redefines it
        bool found = false;
        LogicalId statement_id;
        for (const auto& remembered : symbols->equations)
        {
            if (!IsLess(remembered.first, id) || !MentionsUnknown(remembered.second, identifier.name))
                continue;
            if (!found || IsLess(statement_id, remembered.first))
            {
                found = true;
                statement_id = remembered.first;
            }
        }
        if (!found)
            return false;
        giac::vecteur equations;
        for (const auto& remembered : symbols->equations)
        {
            if (remembered.first != statement_id)
                continue;
            const giac::gen& value = *remembered.second.expr;
            if (value.type == giac::_VECT)
            {
                for (const auto& equation : *value._VECTptr)
                    equations.push_back(equation);
            }
            else
                equations.push_back(value);
        }
        if (equations.empty())
            return false;
        return Number::SolveEquations(precision, equations, identifier.name, res);
    }

    void SetTempVariable(const std::u32string& name, Number& value) const
    {
        auto it = std::find_if(symbols->temp_variables.begin(), symbols->temp_variables.end(), 
            [name](TempVariable& var)
            {
                return var.first == name;
            });
        if (it != symbols->temp_variables.end())
            it->second = value;
    }

    void PopTempVariables(size_t count) const
    {
        for (int i = 0; i < count && !symbols->temp_variables.empty(); ++i)
            symbols->temp_variables.pop_back();
    }

    void ClearTempVariables()
    {
        symbols->temp_variables.clear();
    }

    TempVariable* FindTempVariable(const std::u32string& name) const
    {
        for (int i = (int)symbols->temp_variables.size() - 1; i >= 0; --i)
        {
            if (symbols->temp_variables[i].first == name)
                return &symbols->temp_variables[i];
        }
        
        return nullptr;
    }

    void AddVariable(VariableNode<Number> const& var) const
    {
        int j = -1;
        LogicalId min_same_name_id;
        for (size_t i = 0; i < symbols->variables.size(); ++i)
        {
            auto& v = symbols->variables[i];
            if (v.id == id)
            {
                v = var;
                v.id = id;
                (*this)(var.expression); //for adding dependencies and throwing exceptions
                if (parser_context && parser_context->exports && parser_context->include_document)
                    parser_context->exports->AddVariable<Number>(var);
                RemoveVisible(symbols->functions, var.name, id);
                return;
            }
            if (v.name.name == var.name.name)
            {
                if (IsLess(v.id, id))
                    j = i + 1;
                else
                {
                    if (!min_same_name_id.empty())
                    {
                        if (IsLess(v.id, min_same_name_id))
                        {
                            min_same_name_id = v.id;
                            j = i;
                        }
                    }
                    else
                    {
                        min_same_name_id = v.id;
                        j = i;
                    }
                }
            }
        }
        var.id = id;
        if (!parser_context || (parser_context && parser_context->exports && !parser_context->include_document))
        {
            if (j == -1)
                symbols->variables.push_back(var);
            else
                symbols->variables.insert(symbols->variables.begin() + j, var);
        }

        cur_subscript = var.name.subscript;
        (*this)(var.expression); //for adding dependencies and throwing exceptions
        if (parser_context && parser_context->exports && parser_context->include_document)
            parser_context->exports->AddVariable<Number>(var);
        RemoveVisible(symbols->functions, var.name, id);
    }

    //Remove all variables and functions with the given name visible at the given position, definitions placed after this position are kept
    template<typename Container>
    void RemoveVisible(Container& container, const IdentifierNode<Number>& name, const LogicalId& position_id) const
    {
        container.erase(std::remove_if(container.begin(), container.end(),
            [&name, &position_id](auto const& node)
            {
                return node.name.name == name.name && node.name.subscript == name.subscript &&
                    (node.id == position_id || IsLess(node.id, position_id));
            }),
            container.end());
    }

    void AddDeclaringVariable(const IdentifierNode<Number>& name)
    {
        declaring_variables.push_back(name);
    }

    void AddDeclaringFunction(const IdentifierNode<Number>& name)
    {
        declaring_functions.push_back(name);
    }

    void ClearDeclaringIdentifiers()
    {
        declaring_variables.clear();
        declaring_functions.clear();
    }

    typedef std::map<std::pair<std::u32string, std::u32string>, UndeclaredName> UndeclaredNames;

    //Remember that the declaration of the name failed at the position; the older definitions of the name stay invisible from this position
    void AddUndeclaredName(UndeclaredNames& undeclared, const IdentifierNode<Number>& name, const LogicalId& position_id, const ParserException& source) const
    {
        auto key = std::make_pair(name.name, name.subscript);
        auto it = undeclared.find(key);
        if (it == undeclared.end() || IsLess(it->second.position, position_id))
            undeclared[key] = UndeclaredName{position_id, source};
    }

    bool IsUndeclaredName(const UndeclaredNames& undeclared, const IdentifierNode<Number>& name, const LogicalId& definition_id) const
    {
        auto it = undeclared.find(std::make_pair(name.name, name.subscript));
        return it != undeclared.end() && IsLess(definition_id, it->second.position);
    }

    void EraseUndeclaredNames(UndeclaredNames& undeclared, const LogicalId& position_id) const
    {
        for (auto it = undeclared.begin(); it != undeclared.end();)
        {
            if (it->second.position == position_id)
                it = undeclared.erase(it);
            else
                ++it;
        }
    }

    //Using a name whose declaration failed reports the error of that failed declaration
    void ThrowUndeclaredName(const ParserException& source) const
    {
        //a syntactically wrong declaration makes the name unknown, an evaluation error of the declaration is reported as is
        ParserExceptionCode code = source.ex_id <= ParserExceptionCode::IncorrectIdentifier ? UnknownIdentifier : source.ex_id;
        throw SyntaxException(source.id, code, source.description, source.pos, source.size, source.line);
    }

    void ThrowUndeclaredVariable(const std::u32string& name, const std::u32string& subscript) const
    {
        auto it = symbols->undeclared_variables.find(std::make_pair(name, subscript));
        if (it != symbols->undeclared_variables.end() && IsLess(it->second.position, id))
            ThrowUndeclaredName(it->second.source);
    }

    void ThrowUndeclaredFunction(const std::u32string& name) const
    {
        auto it = symbols->undeclared_functions.find(std::make_pair(name, std::u32string()));
        if (it != symbols->undeclared_functions.end() && IsLess(it->second.position, id))
            ThrowUndeclaredName(it->second.source);
    }

    //Remove the variables and functions that a failed script attempted to declare
    void RemoveDeclaringIdentifiers(const LogicalId& position_id, const ParserException& source) const
    {
        for (const IdentifierNode<Number>& name : declaring_variables)
        {
            RemoveVisible(symbols->variables, name, position_id);
            AddUndeclaredName(symbols->undeclared_variables, name, position_id, source);
        }
        for (const IdentifierNode<Number>& name : declaring_functions)
        {
            RemoveVisible(symbols->functions, name, position_id);
            AddUndeclaredName(symbols->undeclared_functions, name, position_id, source);
        }
    }

    void AddUnit(UnitNode<Number> const& unit) const
    {
        auto it = std::find_if(symbols->units.begin(), symbols->units.end(), 
            [id = id](const CustomUnit<Number>& u)
            {
                return u.id == id;
            });
        if (it != symbols->units.end())
            symbols->units.erase(it);

        AddDependency(unit.name);
        Number res = (*this)(unit.expression);
        auto c = CustomUnit<Number>(id, unit.name.name, unit.name.subscript, res, symbols->buildin_elements);
        c.description = unit.name.description;

        if (parser_context && parser_context->exports && parser_context->include_document)
            parser_context->exports->AddUnit<Number>(c);
        else
            symbols->units.emplace_back(c);
    }

    void AddList(ListNode<Number> const& list) const
    {
        if (list.name.name.empty())
            return;
        symbols->lists[list.name.name] = list.list;
        if (parser_context && parser_context->exports && parser_context->include_document)
            parser_context->exports->AddList<Number>(list);
    }

    void AddString(StringNode<Number> const& str) const
    {
        if (str.name.name.empty())
            return;
        symbols->strings[str.name.name] = str.str;
        if (parser_context && parser_context->exports && parser_context->include_document)
            parser_context->exports->AddString<Number>(str);
    }

    VariableNode<Number>* FindVariable(const std::u32string& name, const std::u32string& subscript) const
    {
        std::u32string s = subscript;
        if (!subscript.empty())
        {
            auto it = symbols->strings.find(subscript);
            if (it != symbols->strings.end())
                s = it->second;
        }
        
        for (int i = (int)symbols->variables.size() - 1; i >= 0; --i)
        {
            auto& var = symbols->variables[i];
            if (var.name.name == name && var.name.subscript == s)
            {
                if ((exported_id || IsLess(var.id, id)) && !IsUndeclaredName(symbols->undeclared_variables, var.name, var.id))
                    return &var;
            }
        }

        return FindExportVariable(name, s);
    }

    VariableNode<Number>* FindExportVariable(const std::u32string& name, const std::u32string& subscript) const
    {
        if (!parser_context)
            return nullptr;
        return parser_context->exports->FindVariable<Number>(name, subscript);
    }

    FunctionNode<Number>* FindFunction(FunctionCallNode<Number> const& op) const
    {
        for (int i = (int)symbols->functions.size() - 1; i >= 0; --i)
        {
            auto& func = symbols->functions[i];
            if (func.name.name == op.name.name)
            {
                if ((exported_id || IsLess(func.id, id)) && !IsUndeclaredName(symbols->undeclared_functions, func.name, func.id))
                {
                    if (func.arguments.size() != op.arguments.size())
                        throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos, CallSize(op), op.line);
                    return &func;
                }
            }
        }
        return FindExportFunction(op);
    }

    FunctionNode<Number>* FindExportFunction(FunctionCallNode<Number> const& op) const
    {
        if (!parser_context)
            return nullptr;
        return parser_context->exports->FindFunction<Number>(op.name.name);
    }

    void AddFunction(FunctionNode<Number> const& func) const
    {
        int j = -1;
        LogicalId min_same_name_id;
        for (size_t i = 0; i < symbols->functions.size(); ++i)
        {
            auto& f = symbols->functions[i];
            if (f.id == id)
            {
                f = func;
                f.id = id;
                RemoveVisible(symbols->variables, func.name, id);
                return;
            }
            if (f.name.name == func.name.name)
            {
                if (IsLess(f.id, id))
                    j = i + 1;
                else
                {
                    if (!min_same_name_id.empty())
                    {
                        if (IsLess(f.id, min_same_name_id))
                        {
                            min_same_name_id = f.id;
                            j = i;
                        }
                    }
                    else
                    {
                        min_same_name_id = f.id;
                        j = i;
                    }
                }
            }
        }

        func.id = id;

        if (parser_context && parser_context->exports && parser_context->include_document)
            parser_context->exports->AddFunction<Number>(func);
        else
        {
            if (j == -1)
                symbols->functions.push_back(func);
            else
                symbols->functions.insert(symbols->functions.begin() + j, func);
        }

        //parse for adding dependencies; the arguments are bound to the value 1: an int assignment on Array would call the precision constructor of the element and bind them to 0, killing every division by an argument already at the declaration
        Number arg(precision, 1);
        for (IdentifierNodesIter iter = func.arguments.begin(); iter != func.arguments.end(); ++iter)
            PushTempVariable(iter->name, arg);
        (*this)(func.return_expression);
        PopTempVariables(func.arguments.size());
        RemoveVisible(symbols->variables, func.name, id);
    }

    void AddBuiltinFunction(const char32_t* name, UnaryFunction& func)
    {
        symbols->buildin_functions[name] = func;
    }

    void AddBuiltinFunction(const char32_t* name, BinaryFunction& func)
    {
        symbols->buildin_functions[name] = func;
    }

    void AddBuiltinFunction(const char32_t* name, TernaryFunction& func)
    {
        symbols->buildin_functions[name] = func;
    }

    void AddBuiltinFunction(const char32_t* name, QuaternaryFunction& func)
    {
        symbols->buildin_functions[name] = func;
    }

    void AddBuiltinFunction(const char32_t* name, StringFunction& func)
    {
        symbols->buildin_functions[name] = func;
    }

    void AddTrigonometricFunction(const char32_t* name, TrigonometricFunction& func)
    {
        symbols->trigonometric_functions[name] = func;
    }

    void AddBuiltinFunction(const char32_t* name, ComplexUnaryFunction& func)
    {
        symbols->buildin_functions[name] = func;
    }

    void AddBuiltinFunction(const char32_t* name, ComplexBinaryFunction& func)
    {
        symbols->buildin_functions[name] = func;
    }

    void FillBuiltinOperations()
    {
        if (!symbols->builtin_operations.empty())
            return;
        symbols->builtin_operations.push_back(U"plus");
        symbols->builtin_operations.push_back(U"minus");
        symbols->builtin_operations.push_back(U"mul");
        symbols->builtin_operations.push_back(U"div");
        symbols->builtin_operations.push_back(U"power");
        symbols->builtin_operations.push_back(U"sub");
        symbols->builtin_operations.push_back(U"sum");
        symbols->builtin_operations.push_back(U"prod");
    }

    void FillBuiltinStatements()
    {
        if (!symbols->builtin_statements.empty())
            return;
        symbols->builtin_statements.push_back(U"for");
        symbols->builtin_statements.push_back(U"if");
        symbols->builtin_statements.push_back(U"loop");
    }

    BuiltinFunction* FindBuiltinFunction(const std::u32string& name) const
    {
        typename std::map<std::u32string, BuiltinFunction>::const_iterator iter = symbols->buildin_functions.find(name);
        if (iter == symbols->buildin_functions.end())
            return nullptr;
        return (BuiltinFunction*)&(*iter).second;
    }

    BuiltinTrigonometricFunction* FindTrigonometricFunction(const std::u32string& name) const
    {
        typename std::map<std::u32string, BuiltinTrigonometricFunction>::const_iterator iter = symbols->trigonometric_functions.find(name);
        if (iter == symbols->trigonometric_functions.end())
            return nullptr;
        return (BuiltinTrigonometricFunction*)&(*iter).second;
    }
    
    void AddBuiltinVariable(const char32_t* name, PrecisionVariable& var)
    {
        symbols->buildin_variables[name] = var;
    }

    void AddBuiltinVariable(const char32_t* name, ComplexPrecisionVariable& var)
    {
        symbols->buildin_variables[name] = var;
    }

    BuiltinVariable* FindBuiltinVariable(const std::u32string& name) const
    {
        typename std::map<std::u32string, BuiltinVariable>::const_iterator iter = symbols->buildin_variables.find(name);
        if (iter == symbols->buildin_variables.end())
            return nullptr;
        return (BuiltinVariable*)&(*iter).second;
    }

    bool RemoveIdentifier(LogicalId id, const std::u32string& name)
    {
        //declarations that failed at this position are not actual anymore
        EraseUndeclaredNames(symbols->undeclared_variables, id);
        EraseUndeclaredNames(symbols->undeclared_functions, id);
        symbols->equations.erase(std::remove_if(symbols->equations.begin(), symbols->equations.end(),
            [id](auto const& equation)
            {
                return equation.first == id;
            }),
            symbols->equations.end());

        auto var_it = symbols->variables.erase(std::remove_if(symbols->variables.begin(), symbols->variables.end(), 
            [id, name](auto& var)
            {
                if (var.id != id)
                    return false;
                if (var.name.subscript.empty())
                    return var.name.name == name;
                return var.name.name + U"{" + var.name.subscript + U"}" == name;
            }), 
            symbols->variables.end());
        if (var_it != symbols->variables.end())
            return true;

        auto func_it = symbols->functions.erase(std::remove_if(symbols->functions.begin(), symbols->functions.end(), 
            [id, name](auto& func)
            {
                if (func.id != id)
                    return false;
                if (func.name.subscript.empty())
                    return func.name.name == name && func.id == id;;
                return func.name.name + U"{" + func.name.subscript + U"}" == name;
            }), 
            symbols->functions.end());
        if (func_it != symbols->functions.end())
            return true;

        auto unit_it = symbols->units.erase(std::remove_if(symbols->units.begin(), symbols->units.end(), 
            [id, name](auto& unit)
            {
                return unit.name == name && unit.id == id;
            }), 
            symbols->units.end());
        return unit_it != symbols->units.end();
    }

    bool RemoveIdentifier(LogicalId id) const
    {
        symbols->equations.erase(std::remove_if(symbols->equations.begin(), symbols->equations.end(),
            [id](auto const& equation)
            {
                return equation.first == id;
            }),
            symbols->equations.end());
        auto var_it = symbols->variables.erase(std::remove_if(symbols->variables.begin(), symbols->variables.end(),
            [id](auto& var)
            {
                return var.id == id;
            }), 
            symbols->variables.end());
        if (var_it != symbols->variables.end())
            return true;

        auto func_it = symbols->functions.erase(std::remove_if(symbols->functions.begin(), symbols->functions.end(), 
            [id](auto& func)
            {
                return func.id == id;;
            }), 
            symbols->functions.end());
        if (func_it != symbols->functions.end())
            return true;

        auto unit_it = symbols->units.erase(std::remove_if(symbols->units.begin(), symbols->units.end(), 
            [id](auto& unit)
            {
                return unit.id == id;;
            }), 
            symbols->units.end());
        return unit_it != symbols->units.end();
    }

    void AddBuiltinUnit(const Unit& unit)
    {
        symbols->buildin_units.push_back(unit);
    }

    void ResetBuildinUnits()
    {
        symbols->buildin_units.clear();
    }

    void AddBuiltinIdentifier(const std::u32string& name, const Number& value)
    {
        symbols->builtin_identifiers[name] = value;
    }

    void ResetBuiltinIdentifiers()
    {
        symbols->builtin_identifiers.clear();
    }

    bool FindBuiltinIdentifier(const std::u32string& name, Number& value) const
    {
        auto iter = symbols->builtin_identifiers.find(name);
        if (iter == symbols->builtin_identifiers.end())
            return false;
        value = iter->second;
        return true;
    }

    void RemoveUserIdentifiers()
    {
        //user identifiers have ids' positions >= 0
        symbols->units.erase(std::remove_if(symbols->units.begin(), symbols->units.end(), 
            [](auto& unit)
            {
                for (int p : unit.id)
                {
                    if (p < 0)
                        return false;
                }
                return true;
            }), 
            symbols->units.end());

        symbols->variables.erase(std::remove_if(symbols->variables.begin(), symbols->variables.end(), 
            [](auto& var)
            {
                for (int p : var.id)
                {
                    if (p < 0)
                        return false;
                }
                return true;
            }), 
            symbols->variables.end());

        symbols->functions.erase(std::remove_if(symbols->functions.begin(), symbols->functions.end(), 
            [](auto& func)
            {
                for (int p : func.id)
                {
                    if (p < 0)
                        return false;
                }
                return true;
            }), 
            symbols->functions.end());
    }

    Unit* FindBuiltinUnit(const std::u32string& name) const
    {
        auto iter = std::find_if(symbols->buildin_units.begin(), symbols->buildin_units.end(), 
            [name](Unit& unit)
            {
                return unit == name;
            });
        if (iter == symbols->buildin_units.end())
            return nullptr;
        return &(*iter);
    }

    CustomUnit<Number>* FindUnit(const std::u32string& name, const std::u32string& system) const
    {
        CustomUnit<Number>* res = nullptr;
        LogicalId unit_id;
        auto _system = system;
        if (_system.empty())
            _system = U"SI";
        for (int i = symbols->units.size() - 1; i >= 0; --i)
        {
            CustomUnit<Number>& unit = symbols->units[i];
            auto s = unit.system;
            if (s.empty())
                s = U"SI";
            if (_system != s)
                continue;
            if (unit.buildin && symbols->buildin_elements && !IsLess(unit.id, id))
                continue;
            if (!unit.buildin && !symbols->buildin_elements && !IsLess(unit.id, id))
                continue;
            if (!unit.buildin && symbols->buildin_elements)
                continue;
            if (unit.name == name)
            {
                if (unit.buildin || IsLess(unit.id, id))
                {
                    if (!unit_id.empty())
                    {
                        if (unit.buildin || IsLess(unit.id, unit_id))
                            continue;
                    }
                    unit_id = unit.id;
                    res = &unit;
                }
            }
        }
        if (!res)
            return FindExportUnit(name, system);
        return res;
    }

    CustomUnit<Number>* FindExportUnit(const std::u32string& name, const std::u32string& system) const
    {
        if (!parser_context)
            return nullptr;
        return parser_context->exports->FindUnit<Number>(name, system);
    }

    void GetCastUnits(const LogicalId _id, const Number& val, std::vector<Unit>& _cast_units)
    {
        if (val.unit.IsEmpty())
            return;

        GetCastUnits(_id, val, U"SI", _cast_units);
        GetCastUnits(_id, val, U"rus", _cast_units);
        GetCastUnits(_id, val, U"us", _cast_units);
        std::sort(_cast_units.begin(), _cast_units.end());
    }

    void GetCastUnits(const LogicalId _id, const Number& val, const std::u32string& system, std::vector<Unit>& _cast_units)
    {
        auto it = cast_units.find(system);
        if (it != cast_units.end())
        {
            auto& v = it->second;
            for (auto& n : v)
                _cast_units.push_back(n.unit);
            return;
        }

        GetCastUnitsImpl(_id, val, system, _cast_units);
    }

    void GetCastUnits(const LogicalId _id, const Number& val, const std::u32string& system, std::vector<Number>& _cast_units) const
    {
        auto it = cast_units.find(system);
        if (it != cast_units.end())
        {
            _cast_units = it->second;
            return;
        }

        GetCastUnitsImpl(_id, val, system, _cast_units);

        cast_units[system] = _cast_units;
    }

    void GetCastUnitsImpl(const LogicalId _id, const Number& val, const std::u32string& system, std::vector<Unit>& _cast_units)
    {
        std::set<LogicalId> visited;
        GetCastUnitsImpl(_id, val, system, _cast_units, visited);
    }

    void GetCastUnitsImpl(const LogicalId _id, const Number& val, const std::u32string& system, std::vector<Unit>& _cast_units, std::set<LogicalId>& visited)
    {
        if (val.unit.IsEmpty())
            return;

        CheckBreak(parser_context);

        if (val.unit.system == system)
        {
            //add the cast unit if all of its parts have the same system
            size_t i = 0;
            for (; i < val.unit.unit.size(); ++i)
            {
                auto& u = val.unit.unit[i];
                if (system == U"SI" && FindBuiltinUnit(u.first))
                    continue;
                if (FindUnit(u.first, system) == nullptr)
                    break;
            }
            if (i == val.unit.unit.size())
            {
                Unit _unit = val.unit;
                _unit.Sort();
                _cast_units.push_back(_unit);
            }
        }

        for (size_t i = 0; i < symbols->units.size(); ++i)
        {
            CustomUnit<Number>& custom_unit = symbols->units[i];
            if ((!custom_unit.buildin && !IsLess(custom_unit.id, _id)) || custom_unit.value.unit.IsEmpty())
                continue;
            Number t = val;
            if (custom_unit.system == system)
            {
                if (custom_unit.Cast(t))
                {
                    if (system != U"SI")
                    {
                        //check all the unit parts are present in this system
                        size_t j = 0;
                        for (; j < t.unit.unit.size(); ++j)
                        {
                            std::pair<std::u32string, int>& p = t.unit.unit[j];
                            if (std::find_if(symbols->units.begin(), symbols->units.end(), 
                                [system, p](const CustomUnit<Number>& c)
                                {
                                    return c.system == system && c.name == p.first;
                                }
                                ) == symbols->units.end())
                            {
                                break;
                            }
                        }
                        if (j != t.unit.unit.size())
                            continue;
                    }

                    if (visited.count(custom_unit.id))
                        continue;
                    visited.insert(custom_unit.id);
                    if (t.unit.unit.size() <= max_cast_unit_size)
                        GetCastUnitsImpl(_id, t, system, _cast_units, visited);
                    else
                    {
                        Unit _unit = t.unit;
                        _unit.Sort();
                        _cast_units.push_back(_unit);
                    }
                    visited.erase(custom_unit.id);
                }
            }
        }
    }

    void GetCastUnitsImpl(const LogicalId _id, const Number& val, const std::u32string& system, std::vector<Number>& _cast_units) const
    {
        std::set<LogicalId> visited;
        GetCastUnitsImpl(_id, val, system, _cast_units, visited);
    }

    void GetCastUnitsImpl(const LogicalId _id, const Number& val, const std::u32string& system, std::vector<Number>& _cast_units, std::set<LogicalId>& visited) const
    {
        if (val.unit.IsEmpty())
            return;

        CheckBreak(parser_context);

        if (val.unit.system == system)
            _cast_units.push_back(val);
        for (size_t i = 0; i < symbols->units.size(); ++i)
        {
            CustomUnit<Number>& custom_unit = symbols->units[i];
            if ((!custom_unit.buildin && !IsLess(custom_unit.id, _id)) || custom_unit.value.unit.IsEmpty())
                continue;
            if (custom_unit.system == system)
            {
                Number t = val;
                if (custom_unit.Cast(t))
                {
                    if (visited.count(custom_unit.id))
                        continue;
                    visited.insert(custom_unit.id);
                    if (t.unit.unit.size() <= max_cast_unit_size)
                        GetCastUnitsImpl(_id, t, system, _cast_units, visited);
                    else
                        _cast_units.push_back(t);
                    visited.erase(custom_unit.id);
                }
            }
        }

        GetCastExportUnitsImpl(_id, val, system, _cast_units, visited);
    }

    void GetCastExportUnitsImpl(const LogicalId _id, const Number& val, const std::u32string& system, std::vector<Number>& _cast_units, std::set<LogicalId>& visited) const
    {
        if (!parser_context)
            return;
        std::vector<CustomUnit<Number>> units;
        parser_context->exports->GetUnits(system, units);
        for (auto& unit : units)
        {
            Number t = val;
            if (unit.Cast(t))
            {
                if (visited.count(unit.id))
                    continue;
                visited.insert(unit.id);
                if (t.unit.unit.size() <= max_cast_unit_size)
                    GetCastUnitsImpl(_id, t, system, _cast_units, visited);
                else
                    _cast_units.push_back(t);
                visited.erase(unit.id);
            }
        }
    }

    Number GetSuitableUnit(const LogicalId _id, const Number& val, const std::u32string& system, const bool buildin) const;

    Number CastToUnit(const LogicalId id, const Number& val, const Unit& unit) const;

    void ClearCastUnits()
    {
        cast_units.clear();
    }

    void ListBuiltinVariables(std::vector<std::u32string>& variables)
    {
        for (auto& v : symbols->buildin_variables)
            variables.push_back(v.first);
    }

    void ListBuiltinFunctions(std::vector<std::u32string>& functions)
    {
        for (auto& p : symbols->buildin_functions)
            functions.push_back(p.first);
        for (auto& p : symbols->trigonometric_functions)
            functions.push_back(p.first);
    }

    void ListUserVariables(std::vector<std::pair<std::u32string, std::u32string>>& variables)
    {
        for (auto& var : symbols->variables)
        {
            if (var.name.subscript.empty())
                variables.push_back(std::make_pair(var.name.name, var.name.description));
            else
                variables.push_back(std::make_pair(var.name.name + U"{" + var.name.subscript + U"}", var.name.description));
        }
    }

    void ListUserFunctions(std::vector<std::u32string>& functions)
    {
        for (auto& func : symbols->functions)
        {
            if (func.name.subscript.empty())
                functions.push_back(func.name.name);
            else
                functions.push_back(func.name.name + U"{" + func.name.subscript + U"}");
        }
    }

    void ListBuiltinUnits(std::vector<std::pair<std::u32string, std::u32string>>& units)
    {
        for (auto& u : symbols->buildin_units)
            units.push_back(std::make_pair(u.ToString(false), u.description));
    }

    void ListUserUnits(std::vector<CustomUnit<Number>>& units)
    {
        for (auto& u : symbols->buildin_units)
        {
            CustomUnit<Number> c(LogicalId{0, 0, 1}, u.unit[0].first, u.system, Number(precision, u), true);
            c.description = u.description;
            units.push_back(c);
        }
        units.insert(units.end(), symbols->units.begin(), symbols->units.end());
    }

    void ListBuiltinOperations(std::vector<std::u32string>& operations)
    {
        operations = symbols->builtin_operations;
    }

    void ListBuiltinStatements(std::vector<std::u32string>& statements)
    {
        statements = symbols->builtin_statements;
    }

    void ListUserStrings(std::vector<std::u32string>& strings)
    {
        for (auto& str : symbols->strings)
        {
            strings.push_back(str.first);
            strings.push_back(str.second);
        }
    }

    void SetDefaultNotation(Notation notation)
    {
        switch (notation)
        {
        case Notation::Binary:
            default_notation = 2;
            break;
        case Notation::Octal:
            default_notation = 8;
            break;
        case Notation::Decimal:
            default_notation = 10;
            break;
        case Notation::Hexadecimal:
            default_notation = 16;
            break;
        default:
            throw MathException(ParserExceptionCode::ArgumentIsOver);
        }
    }

    void SetMaxCastUnitSize(int _max_cast_unit_size)
    {
        max_cast_unit_size = _max_cast_unit_size;
    }

    void SetParserContext(ParserContext* _context)
    {
        parser_context = _context;
    }

public:
    ParserContext* parser_context = nullptr;

    mutable std::u32string im;
    mutable Language language = Language::English;
    mutable int res_pos = 0;

private:
    Number GetSuitableUnitImpl(const LogicalId _id, const Number& val, const std::u32string& system, const bool buildin) const
    {
        if (val.unit.IsEmpty())
            return val;
        
        //check all the custom units to be suitable for the current one
        Number res = val;
        int m = val.ToString(10, 10, false).length();
        int s = val.unit.unit.size();
        int p1 = val.unit.GetPower();

        std::vector<Number> _cast_units;
        auto it = cast_units.find(system);
        if (it != cast_units.end())
            _cast_units = it->second;
        else
            GetCastUnits(_id, val, system, _cast_units);
        Number eps;
        eps = 0.999;

        for (Number& c : _cast_units)
        {
            CheckBreak(parser_context);

            if (c.unit.unit.size() <= s) //a unit should have minimal size
            {
                int exp = c.GetExp();
                if (exp > m + 2)
                    continue;
                size_t m2 = c.ToString(::abs(exp) + 1, ::abs(exp) + 1, false).length();
                if (c.unit.unit.size() == 1 && c.unit.unit[0].second == 1) //choose the simplest one
                {
                    if (!(res.unit.unit.size() == 1 && res.unit.unit[0].first.size() < c.unit.unit[0].first.size()))
                    {
                        if (s > 1 || m2 < m || res.unit.unit[0].second < 1 || (m2 == m && (c < res || res < 1) && c >= eps))
                        {
                            res = c;
                            m = m2;
                            s = c.unit.unit.size();
                        }
                        continue;
                    }
                }

                //result string should have minimal length and should have the simpliest unit
                if (m2 > m)
                    continue;
                if (m2 == m)
                {
                    if (p1 < 0 && c.unit.GetPower() < 0)
                        continue;
                    if (c.unit.unit.size() > s)
                        continue;
                    int base_units1 = 0, base_units2 = 0;
                    for (auto& u : res.unit.unit)
                    {
                        if (FindBuiltinUnit(u.first))
                            ++base_units1;
                    }
                    for (auto& u : c.unit.unit)
                    {
                        if (FindBuiltinUnit(u.first))
                            ++base_units2;
                    }
                    if (res.unit.unit.size() == c.unit.unit.size())
                    {
                        if (base_units1 > base_units2)
                        {
                            if (c.unit.unit.size() == 1 && res.unit.unit[0].second < 0)
                            {
                                res = c;
                                m = m2;
                                s = c.unit.unit.size();
                            }
                            continue;
                        }
                        if ((res.IsZero() || c.IsZero()) || ((res < 1 || c < 1) && (1 / res < 1 / c)))
                            continue;
                        if (res.unit.unit.size() == 1 && res.unit.unit[0].second == 1 && c.unit.unit[0].second == -1)
                            continue;
                    }
                }
                else
                {
                    if (res.unit.unit.size() == c.unit.unit.size())
                    {
                        if (res.unit.GetPower() < c.unit.GetPower())
                            continue;
                    }
                }

                if (res.unit.unit.size() == c.unit.unit.size())
                {
                    auto res_str = res.ToString(10, 10, false);
                    auto c_str = c.ToString(10, 10, false);
                    if (res_str == c_str)
                    {
                        //choose more convinient unit, which has to be before the current one
                        size_t i;
                        for (i = 0; i < c.unit.unit.size(); ++i)
                        {
                            auto& u1 = c.unit.unit[i];
                            auto& u2 = res.unit.unit[i];
                            auto* unit1 = FindUnit(u1.first, c.unit.system);
                            auto* unit2 = FindUnit(u2.first, res.unit.system);
                            if (unit1 && unit2 && IsLess(unit2->id, unit1->id))
                                break;
                        }
                        if (i < c.unit.unit.size())
                            continue;
                    }
                    else if (res_str.length() < c_str.length())
                        continue;
                }

                res = c;
                m = m2;
                s = c.unit.unit.size();
            }
        }

        cast_units[system] = _cast_units;

        return res;
    }

    Number CastToUnitImpl(const LogicalId id, const Number& val, const Unit& unit) const
    {
        if (val.unit == unit)
            return val;

        //cast to base units
        Number u(precision, 1);
        for (auto& p : unit.unit)
        {
            CheckBreak(parser_context);

            Number unit_val;
            if (unit.system == U"SI")
            {
                Unit* base_unit = FindBuiltinUnit(p.first);
                if (base_unit)
                    unit_val = Number(precision, *base_unit);
            }
            if (unit_val.unit.IsEmpty())
            {
                CustomUnit<Number>* custom_unit = FindUnit(p.first, unit.system);
                if (!custom_unit)
                    throw MathException(id, ParserExceptionCode::UnknownIdentifier);
                unit_val = custom_unit->value;
            }

            if (p.second == 1)
                u *= unit_val;
            else if (p.second == -1)
                u /= unit_val;
            else if (p.second > 1)
                u *= pow(unit_val, p.second);
            else
                u /= pow(unit_val, -p.second);
        }

        if (u.unit != val.unit)
            throw MathException(id, ParserExceptionCode::CannotCastToUnit);

        Number res = val / u;
        res.unit = unit;
        return res;
    }

    void AddDependency(const IdentifierNode<Number>& identifier) const
    {
        if (identifier.subscript.empty())
        {
            if (std::find(dependencies->begin(), dependencies->end(), identifier.name) == dependencies->end())
                dependencies->push_back(identifier.name);
        }
        else
        {
            auto name = identifier.name + U"{" + identifier.subscript + U"}";
            if (std::find(dependencies->begin(), dependencies->end(), name) == dependencies->end())
                dependencies->push_back(name);

            auto it = symbols->strings.find(identifier.subscript);
            if (it != symbols->strings.end())
            {
                if (std::find(dependencies->begin(), dependencies->end(), identifier.subscript) == dependencies->end())
                    dependencies->push_back(identifier.subscript);
            }
        }
    }

    bool FindAngleMeasure(const std::u32string& name, Number& res) const
    {
        return false;
    }

    Number NaturalLog(FunctionCallNode<Number> const& op) const
    {
        BuiltinFunction* ln_func = FindBuiltinFunction(U"ln");
        if (ln_func)
        {
            try
            {
                UnaryFunction u = std::get<UnaryFunction>(*ln_func);
                ExpressionNodesIter iter = op.arguments.begin();
                return (*u)((*this)(*iter));
            }
            catch (const std::bad_variant_access&)
            {
            }
            if constexpr (!is_symbolic_v<Number>)
            {
                try
                {
                    ComplexUnaryFunction u = std::get<ComplexUnaryFunction>(*ln_func);
                    ExpressionNodesIter iter = op.arguments.begin();
                    Number arg = (*this)(*iter);
                    if (arg.GetAngleMeasure() == AngleMeasure::None)
                        arg.SetAngleMeasure(default_angle_measure);
                    return (*u)(arg, res_pos);
                }
                catch (const std::bad_variant_access&)
                {
                }
            }
        }
        throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos, CallSize(op), op.line);
    }

    Number FunctionCall(FunctionCallNode<Number> const& op) const
    {
        CheckBreak(parser_context);

        AddDependency(op.name);

        Number res;
        
        try
        {
            //find in the user defined functions
            FunctionNode<Number>* user_func = FindFunction(op);
            if (user_func)
            {
                IdentifierNodesIter func_iter = user_func->arguments.begin();
                for (ExpressionNodesIter iter = op.arguments.begin(); iter != op.arguments.end(); ++iter, ++func_iter)
                {
                    Number arg = (*this)(*iter);
                    PushTempVariable(func_iter->name, arg);
                }

                bool _exported_id = exported_id;
                exported_id = user_func->exported;
                try
                {
                    res = (*this)(user_func->return_expression);
                }
                catch (...)
                {
                    exported_id = _exported_id;
                    PopTempVariables(op.arguments.size());
                    throw;
                }
                exported_id = _exported_id;
                PopTempVariables(op.arguments.size());
                return res;
            }

            BuiltinTrigonometricFunction* t_func = FindTrigonometricFunction(op.name.name);
            if (t_func)
            {
                try
                {
                    TrigonometricFunction u = std::get<TrigonometricFunction>(*t_func);
                    if (op.arguments.size() != 1)
                        throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos, CallSize(op), op.line);
                    
                    ExpressionNodesIter iter = op.arguments.begin();
                    Number arg = (*this)(*iter);
                    if (arg.GetAngleMeasure() == AngleMeasure::None)
                        arg.SetAngleMeasure(default_angle_measure);
                    return (*u)(arg);
                }
                catch (const std::bad_variant_access&)
                {
                }
            }
            
            //find in the build-in functions		
            BuiltinFunction* func = FindBuiltinFunction(op.name.name);
            if (func)
            {
                if (op.name.name == U"log" && op.arguments.size() == 1 && language != Language::Russian)
                    return NaturalLog(op);
                try
                {
                    UnaryFunction u = std::get<UnaryFunction>(*func);
                    if (op.arguments.size() != 1)
                        throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos, 
                            CallSize(op), op.line);
                    
                    ExpressionNodesIter iter = op.arguments.begin();
                    Number arg = (*this)(*iter);
                    return (*u)(arg);
                }
                catch (const std::bad_variant_access&)
                {
                }

                try
                {
                    ComplexUnaryFunction u = std::get<ComplexUnaryFunction>(*func);
                    if (op.arguments.size() != 1)
                        throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos, CallSize(op), op.line);
                    
                    ExpressionNodesIter iter = op.arguments.begin();
                    Number arg = (*this)(*iter);
                    if (arg.GetAngleMeasure() == AngleMeasure::None)
                        arg.SetAngleMeasure(default_angle_measure);
                    return (*u)(arg, res_pos);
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
                    Number arg1 = (*this)(*iter++);
                    Number arg2 = (*this)(*iter);
                    return (*b)(arg1, arg2);
                }
                catch (const std::bad_variant_access&)
                {
                }

                try
                {
                    ComplexBinaryFunction b = std::get<ComplexBinaryFunction>(*func);
                    if (op.arguments.size() != 2)
                        throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos, CallSize(op), op.line);
                    
                    ExpressionNodesIter iter = op.arguments.begin();
                    Number arg1 = (*this)(*iter++);
                    Number arg2 = (*this)(*iter);
                    return (*b)(arg1, arg2, res_pos);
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
                    Number arg1 = (*this)(*iter++);
                    Number arg2 = (*this)(*iter++);
                    Number arg3 = (*this)(*iter);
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
                    Number arg1 = (*this)(*iter++);
                    Number arg2 = (*this)(*iter++);
                    Number arg3 = (*this)(*iter++);
                    Number arg4 = (*this)(*iter);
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
        throw SyntaxException(op.id, UnknownIdentifier, op.pos, op.line);
    }

    Number NoFencesFunctionCall(NoFencesFunctionCallNode<Number> const& op) const
    {
        AddDependency(op.name);

        Number res;
        
        //find in the build-in functions		
        BuiltinFunction* func = FindBuiltinFunction(op.name.name);
        if (func)
        {
            try
            {
                BinaryFunction b = std::get<BinaryFunction>(*func);
                if (op.arguments.size() != 1)
                    throw SyntaxException(op.id, WrongArgumentsCount, U"Wrong arguments count in '" + op.name.name + U"'", op.pos, CallSize(op), op.line);
                
                ExpressionNodesIter iter = op.arguments.begin();
                Number arg1 = (*this)(*iter++);
                Number arg2 = (*this)(op.last_argument);
                return (*b)(arg1, arg2);
            }
            catch (std::bad_variant_access)
            {
            }
        }

        //there is no such a function
        ThrowUndeclaredFunction(op.name.name);
        throw SyntaxException(op.id, UnknownIdentifier, U"Identifier '" + op.name.name + U"' not found", op.pos, op.line);
    }

    template<typename Node>
    int CallSize(const Node& op) const
    {
        if (op.size > 0)
            return op.size;
        return static_cast<int>(op.name.name.length());
    }

    friend struct Expression<Number>;

    static Number MatrixUnaryOperation(const Solver<Number>& solver, UnaryOperationNode<Number> const& op);
    static Number MatrixOperation(const Solver<Number>& solver, OperationNode<Number> const& op);
    static Number MatrixIdentifier(const Solver<Number>& solver, IdentifierNode<Number> const& op);
    static Number MatrixImplicitStringMul(const Solver<Number>& solver, ImplicitStringMulNode<Number> const& op);
    static Number MatrixImplicitDivMul(const Solver<Number>& solver, ImplicitDivMulNode<Number> const& op);
    static VariableNode<Number>* MatrixFindVariable(const Solver<Number>& solver, const std::u32string& name, const std::u32string& subscript);

    static Number VectorUnaryOperation(const Solver<Number>& solver, UnaryOperationNode<Number> const& op);
    static Number VectorOperation(const Solver<Number>& solver, OperationNode<Number> const& op);
    static Number VectorIdentifier(const Solver<Number>& solver, IdentifierNode<Number> const& op);
    static Number VectorImplicitStringMul(const Solver<Number>& solver, ImplicitStringMulNode<Number> const& op);
    static Number VectorImplicitDivMul(const Solver<Number>& solver, ImplicitDivMulNode<Number> const& op);
    static VariableNode<Number>* VectorFindVariable(const Solver<Number>& solver, const std::u32string& name, const std::u32string& subscript);

    mutable LogicalId id;
    mutable int precision;
    mutable AngleMeasure default_angle_measure;
    mutable AngleMeasure result_angle_measure;
    mutable int default_notation = 10;
    Number left_value; //left solved value
    mutable Dependencies* dependencies = nullptr;
    mutable std::map<std::u32string, std::vector<Number>> cast_units;
    mutable bool exported_id = false;
    mutable std::u32string cur_subscript;
    std::vector<IdentifierNode<Number>> declaring_variables; //identifiers parsed as "name=" before the whole script is parsed
    std::vector<IdentifierNode<Number>> declaring_functions; //identifiers parsed as "name(args)=" before the whole script is parsed

    int max_cast_unit_size = 2; //max size of each unit in the cast vector
};

//explicit specializations declared here so dependent TUs link to the definitions in solver.cpp instead of inlining the primary template
template<> Array<Real> Solver<Array<Real>>::operator()(LineGraphNode<Array<Real>> const& op) const;
template<> Array<Real> Solver<Array<Real>>::operator()(SurfaceGraphNode<Array<Real>> const& op) const;
template<> Array<Real> Solver<Array<Real>>::operator()(BarGraphNode<Array<Real>> const& op) const;
template<> Real Solver<Real>::operator()(UnitNode<Real> const& op) const;
template<> Rational Solver<Rational>::operator()(UnitNode<Rational> const& op) const;
template<> Array<Real> Solver<Array<Real>>::operator()(UnitNode<Array<Real>> const& op) const;
template<> Integer Solver<Integer>::operator()(UnitNode<Integer> const& op) const;
template<> Integer Solver<Integer>::operator()(UnaryOperationNode<Integer> const& op) const;
template<> Real Solver<Real>::operator()(UnaryOperationNode<Real> const& op) const;
template<> Rational Solver<Rational>::operator()(UnaryOperationNode<Rational> const& op) const;
template<> Complex Solver<Complex>::operator()(UnaryOperationNode<Complex> const& op) const;
template<> Array<Real> Solver<Array<Real>>::operator()(UnaryOperationNode<Array<Real>> const& op) const;
template<> Integer Solver<Integer>::operator()(OperationNode<Integer> const& op) const;
template<> Real Solver<Real>::operator()(OperationNode<Real> const& op) const;
template<> Rational Solver<Rational>::operator()(OperationNode<Rational> const& op) const;
template<> Complex Solver<Complex>::operator()(OperationNode<Complex> const& op) const;
template<> Array<Real> Solver<Array<Real>>::operator()(OperationNode<Array<Real>> const& op) const;
template<> Integer Solver<Integer>::operator()(PostfixOperationNode<Integer> const& op) const;
template<> Real Solver<Real>::operator()(PostfixOperationNode<Real> const& op) const;
template<> Rational Solver<Rational>::operator()(PostfixOperationNode<Rational> const& op) const;
template<> Complex Solver<Complex>::operator()(PostfixOperationNode<Complex> const& op) const;
template<> Symbolic<Real> Solver<Symbolic<Real>>::operator()(PostfixOperationNode<Symbolic<Real>> const& op) const;
template<> Symbolic<Rational> Solver<Symbolic<Rational>>::operator()(PostfixOperationNode<Symbolic<Rational>> const& op) const;
template<> Symbolic<Complex> Solver<Symbolic<Complex>>::operator()(PostfixOperationNode<Symbolic<Complex>> const& op) const;
template<> Integer Solver<Integer>::operator()(FunctionCallNode<Integer> const& op) const;
template<> Real Solver<Real>::operator()(FunctionCallNode<Real> const& op) const;
template<> Rational Solver<Rational>::operator()(FunctionCallNode<Rational> const& op) const;
template<> Complex Solver<Complex>::operator()(FunctionCallNode<Complex> const& op) const;
template<> Array<Real> Solver<Array<Real>>::operator()(FunctionCallNode<Array<Real>> const& op) const;
template<> Integer Solver<Integer>::operator()(FunctionCallStringNode<Integer> const& op) const;
template<> Real Solver<Real>::operator()(FunctionCallStringNode<Real> const& op) const;
template<> Rational Solver<Rational>::operator()(FunctionCallStringNode<Rational> const& op) const;
template<> Complex Solver<Complex>::operator()(FunctionCallStringNode<Complex> const& op) const;
template<> VariableNode<Array<Real>>* Solver<Array<Real>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const;
template<> Array<Real> Solver<Array<Real>>::ArrayElementBySubscript(const Array<Real>& array, const IdentifierNode<Array<Real>>& identifier,
    LogicalId error_id, int error_pos, int error_line) const;
template<> Integer Solver<Integer>::operator()(NoFencesFunctionCallNode<Integer> const& op) const;
template<> Real Solver<Real>::operator()(NoFencesFunctionCallNode<Real> const& op) const;
template<> Rational Solver<Rational>::operator()(NoFencesFunctionCallNode<Rational> const& op) const;
template<> Complex Solver<Complex>::operator()(NoFencesFunctionCallNode<Complex> const& op) const;
template<> Array<Real> Solver<Array<Real>>::operator()(NoFencesFunctionCallNode<Array<Real>> const& op) const;
template<> Symbolic<Real> Solver<Symbolic<Real>>::operator()(NoFencesFunctionCallNode<Symbolic<Real>> const& op) const;
template<> Symbolic<Rational> Solver<Symbolic<Rational>>::operator()(NoFencesFunctionCallNode<Symbolic<Rational>> const& op) const;
template<> Symbolic<Complex> Solver<Symbolic<Complex>>::operator()(NoFencesFunctionCallNode<Symbolic<Complex>> const& op) const;
template<> Integer Solver<Integer>::operator()(IdentifierNode<Integer> const& op) const;
template<> Real Solver<Real>::operator()(IdentifierNode<Real> const& op) const;
template<> Rational Solver<Rational>::operator()(IdentifierNode<Rational> const& op) const;
template<> Complex Solver<Complex>::operator()(IdentifierNode<Complex> const& op) const;
template<> Array<Real> Solver<Array<Real>>::operator()(IdentifierNode<Array<Real>> const& op) const;
template<> Integer Solver<Integer>::operator()(ImplicitStringMulNode<Integer> const& op) const;
template<> Real Solver<Real>::operator()(ImplicitStringMulNode<Real> const& op) const;
template<> Rational Solver<Rational>::operator()(ImplicitStringMulNode<Rational> const& op) const;
template<> Complex Solver<Complex>::operator()(ImplicitStringMulNode<Complex> const& op) const;
template<> Array<Real> Solver<Array<Real>>::operator()(ImplicitStringMulNode<Array<Real>> const& op) const;
template<> Integer Solver<Integer>::operator()(ImplicitDivMulNode<Integer> const& op) const;
template<> Real Solver<Real>::operator()(ImplicitDivMulNode<Real> const& op) const;
template<> Rational Solver<Rational>::operator()(ImplicitDivMulNode<Rational> const& op) const;
template<> Complex Solver<Complex>::operator()(ImplicitDivMulNode<Complex> const& op) const;
template<> Array<Real> Solver<Array<Real>>::operator()(ImplicitDivMulNode<Array<Real>> const& op) const;
template<> Array<Real> Solver<Array<Real>>::operator()(ArrayNode<Array<Real>> const& op) const;
template<> Integer Solver<Integer>::operator()(ScriptNode<Integer> const& script, LogicalId _id, AngleMeasure _default_angle_measure, 
    AngleMeasure _result_angle_measure, int _precision, Dependencies* _dependencies) const;
template<> Rational Solver<Rational>::operator()(ScriptNode<Rational> const& script, LogicalId _id, AngleMeasure _default_angle_measure, 
    AngleMeasure _result_angle_measure, int _precision, Dependencies* _dependencies) const;
template<> Complex Solver<Complex>::operator()(ScriptNode<Complex> const& script, LogicalId _id, AngleMeasure _default_angle_measure, 
    AngleMeasure _result_angle_measure, int _precision, Dependencies* _dependencies) const;
template<> Array<Real> Solver<Array<Real>>::operator()(ScriptNode<Array<Real>> const& script, LogicalId _id, AngleMeasure _default_angle_measure, 
    AngleMeasure _result_angle_measure, int _precision, Dependencies* _dependencies) const;
template<> Real Solver<Real>::GetSuitableUnit(const LogicalId _id, const Real& val, const std::u32string& system, const bool buildin) const;
template<> Rational Solver<Rational>::GetSuitableUnit(const LogicalId _id, const Rational& val, const std::u32string& system, const bool buildin) const;
template<> Integer Solver<Integer>::GetSuitableUnit(const LogicalId _id, const Integer& val, const std::u32string& system, const bool buildin) const;
template<> Complex Solver<Complex>::GetSuitableUnit(const LogicalId _id, const Complex& val, const std::u32string& system, const bool buildin) const;
template<> Symbolic<Real> Solver<Symbolic<Real>>::GetSuitableUnit(const LogicalId _id, const Symbolic<Real>& val, const std::u32string& system, 
    const bool buildin) const;
template<> Real Solver<Real>::CastToUnit(const LogicalId id, const Real& val, const Unit& unit) const;
template<> Rational Solver<Rational>::CastToUnit(const LogicalId id, const Rational& val, const Unit& unit) const;
template<> Integer Solver<Integer>::CastToUnit(const LogicalId id, const Integer& val, const Unit& unit) const;
template<> Complex Solver<Complex>::CastToUnit(const LogicalId id, const Complex& val, const Unit& unit) const;
template<> Symbolic<Real> Solver<Symbolic<Real>>::CastToUnit(const LogicalId id, const Symbolic<Real>& val, const Unit& unit) const;
template<> void Solver<Symbolic<Rational>>::FillBuiltinOperations();
template<> Symbolic<Rational> Solver<Symbolic<Rational>>::GetSuitableUnit(const LogicalId _id, const Symbolic<Rational>& val, const std::u32string& system, 
    const bool buildin) const;
template<> Symbolic<Rational> Solver<Symbolic<Rational>>::CastToUnit(const LogicalId id, const Symbolic<Rational>& val, const Unit& unit) const;
template<> void Solver<Symbolic<Complex>>::FillBuiltinOperations();
template<> Symbolic<Complex> Solver<Symbolic<Complex>>::GetSuitableUnit(const LogicalId _id, const Symbolic<Complex>& val, const std::u32string& system, 
    const bool buildin) const;
template<> Symbolic<Complex> Solver<Symbolic<Complex>>::CastToUnit(const LogicalId id, const Symbolic<Complex>& val, const Unit& unit) const;

template<> Matrix<Real> Solver<Matrix<Real>>::operator()(UnaryOperationNode<Matrix<Real>> const& op) const;
template<> Matrix<Real> Solver<Matrix<Real>>::operator()(OperationNode<Matrix<Real>> const& op) const;
template<> Matrix<Real> Solver<Matrix<Real>>::operator()(PostfixOperationNode<Matrix<Real>> const& op) const;
template<> Matrix<Real> Solver<Matrix<Real>>::operator()(FunctionCallNode<Matrix<Real>> const& op) const;
template<> Matrix<Real> Solver<Matrix<Real>>::operator()(FunctionCallStringNode<Matrix<Real>> const& op) const;
template<> Matrix<Real> Solver<Matrix<Real>>::operator()(NoFencesFunctionCallNode<Matrix<Real>> const& op) const;
template<> Matrix<Real> Solver<Matrix<Real>>::operator()(IdentifierNode<Matrix<Real>> const& op) const;
template<> Matrix<Real> Solver<Matrix<Real>>::operator()(ImplicitStringMulNode<Matrix<Real>> const& op) const;
template<> Matrix<Real> Solver<Matrix<Real>>::operator()(ImplicitDivMulNode<Matrix<Real>> const& op) const;
template<> VariableNode<Matrix<Real>>* Solver<Matrix<Real>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const;
template<> Matrix<Rational> Solver<Matrix<Rational>>::operator()(UnaryOperationNode<Matrix<Rational>> const& op) const;
template<> Matrix<Rational> Solver<Matrix<Rational>>::operator()(OperationNode<Matrix<Rational>> const& op) const;
template<> Matrix<Rational> Solver<Matrix<Rational>>::operator()(PostfixOperationNode<Matrix<Rational>> const& op) const;
template<> Matrix<Rational> Solver<Matrix<Rational>>::operator()(FunctionCallNode<Matrix<Rational>> const& op) const;
template<> Matrix<Rational> Solver<Matrix<Rational>>::operator()(FunctionCallStringNode<Matrix<Rational>> const& op) const;
template<> Matrix<Rational> Solver<Matrix<Rational>>::operator()(NoFencesFunctionCallNode<Matrix<Rational>> const& op) const;
template<> Matrix<Rational> Solver<Matrix<Rational>>::operator()(IdentifierNode<Matrix<Rational>> const& op) const;
template<> Matrix<Rational> Solver<Matrix<Rational>>::operator()(ImplicitStringMulNode<Matrix<Rational>> const& op) const;
template<> Matrix<Rational> Solver<Matrix<Rational>>::operator()(ImplicitDivMulNode<Matrix<Rational>> const& op) const;
template<> VariableNode<Matrix<Rational>>* Solver<Matrix<Rational>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const;
template<> Matrix<Complex> Solver<Matrix<Complex>>::operator()(UnaryOperationNode<Matrix<Complex>> const& op) const;
template<> Matrix<Complex> Solver<Matrix<Complex>>::operator()(OperationNode<Matrix<Complex>> const& op) const;
template<> Matrix<Complex> Solver<Matrix<Complex>>::operator()(PostfixOperationNode<Matrix<Complex>> const& op) const;
template<> Matrix<Complex> Solver<Matrix<Complex>>::operator()(FunctionCallNode<Matrix<Complex>> const& op) const;
template<> Matrix<Complex> Solver<Matrix<Complex>>::operator()(FunctionCallStringNode<Matrix<Complex>> const& op) const;
template<> Matrix<Complex> Solver<Matrix<Complex>>::operator()(NoFencesFunctionCallNode<Matrix<Complex>> const& op) const;
template<> Matrix<Complex> Solver<Matrix<Complex>>::operator()(IdentifierNode<Matrix<Complex>> const& op) const;
template<> Matrix<Complex> Solver<Matrix<Complex>>::operator()(ImplicitStringMulNode<Matrix<Complex>> const& op) const;
template<> Matrix<Complex> Solver<Matrix<Complex>>::operator()(ImplicitDivMulNode<Matrix<Complex>> const& op) const;
template<> VariableNode<Matrix<Complex>>* Solver<Matrix<Complex>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const;

template<> Vector<Real> Solver<Vector<Real>>::operator()(UnaryOperationNode<Vector<Real>> const& op) const;
template<> Vector<Real> Solver<Vector<Real>>::operator()(OperationNode<Vector<Real>> const& op) const;
template<> Vector<Real> Solver<Vector<Real>>::operator()(PostfixOperationNode<Vector<Real>> const& op) const;
template<> Vector<Real> Solver<Vector<Real>>::operator()(FunctionCallNode<Vector<Real>> const& op) const;
template<> Vector<Real> Solver<Vector<Real>>::operator()(FunctionCallStringNode<Vector<Real>> const& op) const;
template<> Vector<Real> Solver<Vector<Real>>::operator()(NoFencesFunctionCallNode<Vector<Real>> const& op) const;
template<> Vector<Real> Solver<Vector<Real>>::operator()(IdentifierNode<Vector<Real>> const& op) const;
template<> Vector<Real> Solver<Vector<Real>>::operator()(ImplicitStringMulNode<Vector<Real>> const& op) const;
template<> Vector<Real> Solver<Vector<Real>>::operator()(ImplicitDivMulNode<Vector<Real>> const& op) const;
template<> VariableNode<Vector<Real>>* Solver<Vector<Real>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const;
template<> Vector<Rational> Solver<Vector<Rational>>::operator()(UnaryOperationNode<Vector<Rational>> const& op) const;
template<> Vector<Rational> Solver<Vector<Rational>>::operator()(OperationNode<Vector<Rational>> const& op) const;
template<> Vector<Rational> Solver<Vector<Rational>>::operator()(PostfixOperationNode<Vector<Rational>> const& op) const;
template<> Vector<Rational> Solver<Vector<Rational>>::operator()(FunctionCallNode<Vector<Rational>> const& op) const;
template<> Vector<Rational> Solver<Vector<Rational>>::operator()(FunctionCallStringNode<Vector<Rational>> const& op) const;
template<> Vector<Rational> Solver<Vector<Rational>>::operator()(NoFencesFunctionCallNode<Vector<Rational>> const& op) const;
template<> Vector<Rational> Solver<Vector<Rational>>::operator()(IdentifierNode<Vector<Rational>> const& op) const;
template<> Vector<Rational> Solver<Vector<Rational>>::operator()(ImplicitStringMulNode<Vector<Rational>> const& op) const;
template<> Vector<Rational> Solver<Vector<Rational>>::operator()(ImplicitDivMulNode<Vector<Rational>> const& op) const;
template<> VariableNode<Vector<Rational>>* Solver<Vector<Rational>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const;
template<> Vector<Complex> Solver<Vector<Complex>>::operator()(UnaryOperationNode<Vector<Complex>> const& op) const;
template<> Vector<Complex> Solver<Vector<Complex>>::operator()(OperationNode<Vector<Complex>> const& op) const;
template<> Vector<Complex> Solver<Vector<Complex>>::operator()(PostfixOperationNode<Vector<Complex>> const& op) const;
template<> Vector<Complex> Solver<Vector<Complex>>::operator()(FunctionCallNode<Vector<Complex>> const& op) const;
template<> Vector<Complex> Solver<Vector<Complex>>::operator()(FunctionCallStringNode<Vector<Complex>> const& op) const;
template<> Vector<Complex> Solver<Vector<Complex>>::operator()(NoFencesFunctionCallNode<Vector<Complex>> const& op) const;
template<> Vector<Complex> Solver<Vector<Complex>>::operator()(IdentifierNode<Vector<Complex>> const& op) const;
template<> Vector<Complex> Solver<Vector<Complex>>::operator()(ImplicitStringMulNode<Vector<Complex>> const& op) const;
template<> Vector<Complex> Solver<Vector<Complex>>::operator()(ImplicitDivMulNode<Vector<Complex>> const& op) const;
template<> VariableNode<Vector<Complex>>* Solver<Vector<Complex>>::FindVariable(const std::u32string& name, const std::u32string& subscript) const;

};

#endif
