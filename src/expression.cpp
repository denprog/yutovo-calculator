/*
 * Yutovo Calculator
 * Copyright (C) 2022-2026 Yutovo developers. All rights reserved.
 * This file is a part of the Yutovo project
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include "stdafx.h"
#include "expression.h"
#include "solver.h"

namespace yutovo_calculator
{

//Expression

template<>
Expression<Integer>::Expression(LogicalId id, std::u32string& expr, Solver<Integer>* _solver) : 
    Expression::base_type(expression),
    solver(_solver)
{
    using unicode::char_;
    using boost::spirit::qi::raw;
    using boost::spirit::qi::lexeme;
    using boost::spirit::qi::hold;
    using unicode::alnum;
    using unicode::alpha;
    using boost::spirit::qi::omit;
    using boost::spirit::qi::on_error;
    using boost::spirit::qi::on_success;
    using boost::spirit::qi::fail;
    using boost::spirit::qi::eps;
    using boost::phoenix::function;
    using boost::phoenix::bind;
    using boost::phoenix::ref;
    using namespace boost::phoenix::arg_names;
    qi::_1_type _1;
    qi::_3_type _3;

    recursion_guard = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)];

    expression = addition.alias();

    addition = multiplication >> *((char_('+') > multiplication) | (char_('-') > multiplication));

    multiplication = unary >> *(multiply);

    multiply = char_(U'*') > unary | char_(U'/') > unary | char_(U'∧') > unary | char_(U'∨') > unary | char_(U'⊕') > unary;

    if (solver->default_notation == 16)
    {
        unary = recursion_guard >> (loop | for_loop | if_expression | array | compare | postfix_operation | implicit_mul | function_call | 
            function_call_string | no_fences_function_call | number | identifier | implicit_string_mul | unary_operation | module | 
            '(' > expression > ')');
    }
    else
    {
        unary = recursion_guard >> (loop | for_loop | if_expression | array | compare | implicit_function_mul | implicit_post_function_mul | 
            postfix_operation | implicit_string_mul | implicit_mul | number | function_call | function_call_string | no_fences_function_call |
            identifier | unary_operation | module | '(' > expression > ')');
    }
    
    if (solver->default_notation == 16)	
        number = hex_number;
    else
        number = dec_number;
    
    hex_number = +char_("0-9a-fA-F");

    dec_number = +char_("0-9");

    identifier = name >> -('{' > (dec_number | name) > '}');
    
    name = raw[lexeme[(alpha | char_(U'∞') | '_') >> *(alnum | '_')]];

    unary_operation = (char_(U'+') > unary) | (char_(U'-') > unary) | (char_(U'¬') > unary);

    module = '|' >> expression > '|';

    postfix_operation = (identifier >> char_(U'!')) | ((number | '(' > expression > ')') >> char_(U'!'));

    implicit_string_mul = (number >> identifier);
    
    implicit_mul = number >> '(' >> expression > ')';

    implicit_function_mul = dec_number >> function_call;

    implicit_post_function_mul = function_call >> identifier;

    function_call = identifier >> '(' >> -(expression % ',') > ')';

    function_call_string = identifier >> '[' >> +(alnum | '_') > ']';

    no_fences_function_call = (identifier >> ':' >> *(expression >> omit[',']) >> function_param);
    
    function_param = number | identifier | '(' > expression > ')';

    compare = '(' >> expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] | 
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression >> ')';

    loop = "loop(" > variable > ',' > compare > ',' > variable > ',' > variable > ',' > variable > ')';

    array = '[' >> -(expression % ',') > ']';

    variable = identifier >> ('=' > expression);

    //for(counter=init, condition, counter=increment, (statement, ...))
    for_loop = "for(" > variable > ',' > for_condition > ',' > variable > ',' > '(' > (block_statement % ',') > ')' > ')';

    for_condition = hold[compare] | (expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression);

    block_statement = variable | loop_function | expression;

    loop_function = identifier >> '(' >> argument_list >> ')' >> ('=' > expression);

    argument_list = -(identifier % ',');

    //if(condition, (statement, ...), (statement, ...))
    if_expression = "if(" > for_condition > ',' > '(' > (block_statement % ',') > ')' > ',' >
        '(' > (block_statement % ',') > ')' > ')';

    //annotate the items with an expression's position
    on_success(unary, 
        boost::phoenix::function<Annotation<yutovo_calculator::Integer>>(Annotation<yutovo_calculator::Integer>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(addition, 
        boost::phoenix::function<Annotation<yutovo_calculator::Integer>>(Annotation<yutovo_calculator::Integer>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(multiplication, 
        boost::phoenix::function<Annotation<yutovo_calculator::Integer>>(Annotation<yutovo_calculator::Integer>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(multiply, 
        boost::phoenix::function<Annotation<yutovo_calculator::Integer>>(Annotation<yutovo_calculator::Integer>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(identifier, 
        boost::phoenix::function<Annotation<yutovo_calculator::Integer>>(Annotation<yutovo_calculator::Integer>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_string_mul, 
        boost::phoenix::function<Annotation<yutovo_calculator::Integer>>(Annotation<yutovo_calculator::Integer>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(postfix_operation, 
        boost::phoenix::function<Annotation<yutovo_calculator::Integer>>(Annotation<yutovo_calculator::Integer>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_mul, 
        boost::phoenix::function<Annotation<yutovo_calculator::Integer>>(Annotation<yutovo_calculator::Integer>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(function_call_string, 
        boost::phoenix::function<Annotation<yutovo_calculator::Integer>>(Annotation<yutovo_calculator::Integer>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_fraction_mul, 
        boost::phoenix::function<Annotation<yutovo_calculator::Integer>>(Annotation<yutovo_calculator::Integer>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(compare,
        boost::phoenix::function<Annotation<yutovo_calculator::Integer>>(Annotation<yutovo_calculator::Integer>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));

    on_success(unary, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    //work out the exceptions
    on_error<fail>(expression,
        boost::phoenix::function<ErrorHandler<SyntaxException>>(ErrorHandler<SyntaxException>(id, expr.begin(), expr.end(), SyntaxError))(_3));
    
    // BOOST_SPIRIT_DEBUG_NODE(expression);
    // BOOST_SPIRIT_DEBUG_NODE(addition);
    // BOOST_SPIRIT_DEBUG_NODE(multiplication);
    // BOOST_SPIRIT_DEBUG_NODE(number);
    // BOOST_SPIRIT_DEBUG_NODE(function_call);
    // BOOST_SPIRIT_DEBUG_NODE(identifier);
    // BOOST_SPIRIT_DEBUG_NODE(unary);
    // BOOST_SPIRIT_DEBUG_NODE(unary_operation);
    // BOOST_SPIRIT_DEBUG_NODE(postfix_operation);
}

template<>
Expression<Real>::Expression(LogicalId id, std::u32string& expr, Solver<Real>* _solver) : 
    Expression::base_type(expression),
    solver(_solver)
{
    using unicode::char_;
    using boost::spirit::qi::raw;
    using boost::spirit::qi::lexeme;
    using unicode::alnum;
    using unicode::alpha;
    using boost::spirit::qi::omit;
    using boost::spirit::qi::no_case;
    using boost::spirit::qi::on_error;
    using boost::spirit::qi::fail;
    using boost::spirit::qi::lit;
    using boost::spirit::qi::hold;
    using boost::spirit::qi::attr;
    using boost::spirit::qi::eps;
    using boost::phoenix::function;
    using boost::phoenix::bind;
    using boost::phoenix::ref;
    using namespace boost::phoenix::arg_names;
    qi::_1_type _1;
    qi::_3_type _3;

    recursion_guard = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)];

    expression = addition.alias();

    addition = multiplication >> *((char_(U'+') > multiplication) | (char_(U'-') > multiplication));

    multiplication = unary >> *(multiply);

    multiply = char_(U'*') > unary | char_(U'/') > unary | char_(U'%') >> unary;

    unary = recursion_guard >> (hold[derivative_at_point] | hold[evaluate_at_point] | hold[limit_at_point] | definite_integral | loop | 
        for_loop | if_expression | compare | implicit_function_mul | implicit_post_function_mul | postfix_operation | implicit_div_mul | 
        degree_minute_second | implicit_string_mul | implicit_fraction_mul | mixed_division | implicit_mul | number | function_call | 
        no_fences_function_call | identifier | unary_operation | module | '(' > expression > ')');

    on_success(unary, bind(&LeaveRecursionDepth, ref(recursion_depth)));
    
    number = exp_number | digits_number;
    
    digits_number = (+char_(U'0', U'9') >> -(char_(U'.') >> *char_(U'0', U'9'))) | (char_(U'.') >> +char_(U'0', U'9'));

    integer_number_str = +char_(U'0', U'9');

    integer_number = integer_number_str;

    mixed_division = integer_number >> '(' >> integer_number >> '/' >> integer_number > ')';

    implicit_fraction_mul = '(' >> number >> '/' >> number >> ')' >> identifier;

    implicit_function_mul = digits_number >> function_call;

    implicit_post_function_mul = function_call >> identifier;

    real_number = digits_number;

    exp_number = digits_number >> raw[lexeme[no_case[char_(U'E')] >> (char_(U'+') | char_(U'-'))]] > +(char_(U'0', U'9'));

    identifier = name >> -('{' > (integer_number_str | name) > '}');

    implicit_div_mul = '(' >> expression >> ')' >> '/' >> '(' >> expression >> ')' >> identifier;

    implicit_string_mul = (number >> identifier);

    //0x00B0 = U'°', 39 = U'\''
    NumberNode<Real> zero_degrees;
    zero_degrees.number = U"0";
    degree_minute_second = (number >> omit[char_(0x00B0)] >> number >> omit[char_(39)] >> number >> omit[char_(39)] >> omit[char_(39)]) |
        (number >> omit[char_(0x00B0)] >> number >> omit[char_(39)]) |
        (attr(zero_degrees) >> number >> omit[char_(39)] >> number >> omit[char_(39)] >> omit[char_(39)]);

    implicit_mul = real_number >> '(' >> expression > ')';

    //0x00B0 = U'°', 39 = U'\'', 0x20BD = U'₽', 0x00A2 = U'¢', 0x0024 = U'$', 0x20AC = U'€', 0x00A5 = U'¥', 0x20B9 = U'₹'
    name = (raw[lexeme[(alpha | char_(U'∞') | char_(0x00B0) | char_(39) | char_(U'_') | char_(0x20BD) | char_(0x0024) | char_(0x00A2) |
        char_(0x20AC) | char_(0x00A5) | char_(0x20B9)) >> *(alnum | char_(39) | char_(U'_') | char_(0x0024))]]);

    unary_operation = (char_(U'+') > unary) | (char_(U'-') > unary);

    module = '|' >> expression > '|';

    postfix_operation = (identifier >> char_('!')) | ((number | '(' > expression > ')') >> char_('!'));

    symbolic_body = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)] >> +((char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U'(') - unicode::char_(U')')));

    on_success(symbolic_body, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    symbolic_arg = raw[+( (char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U',') - unicode::char_(U'(') - unicode::char_(U')')))];

    definite_integral = boost::spirit::qi::lit("definite_integral") >>
        '(' > expression > ',' > expression > ',' > symbolic_arg > ',' > name > ')';

    derivative_variable = name >> '=' > expression;

    derivative_at_point = lit("derivative") >> '(' >> symbolic_arg >> ',' >> '[' >> derivative_variable % ',' >> ']' >> ')';

    evaluate_at_point = lit("evaluate") >> '(' >> symbolic_arg >> ',' >> '[' >> derivative_variable % ',' >> ']' >> ')';

    ExpressionNode<Real> zero_limit_direction;
    NumberNode<Real> zero_direction_node;
    zero_direction_node.number = U"0";
    zero_limit_direction.first = zero_direction_node;
    //a single limit variable without brackets: the positional form limit(f, x, 0) and the equation form limit(f, x=0)
    limit_variable = name >> omit[char_(U'=') | char_(U',')] > expression;

    limit_at_point = lit("limit") >> '(' >> symbolic_arg >> ',' >> (('[' >> derivative_variable % ',' >> ']') | limit_variable) >>
        ((',' > expression) | attr(zero_limit_direction)) >> ')';

    function_call = identifier >> '(' >> -(expression % ',') > ')';
    
    no_fences_function_call = (identifier >> ':' >> *(expression >> omit[',']) >> function_param);
    
    function_param = number | identifier | '(' > expression > ')';

    compare = '(' >> expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] | 
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression >> ')';

    loop = "loop(" > variable > ',' > compare > ',' > variable > ',' > variable > ',' > variable > ')';

    variable = identifier >> ('=' > expression);

    //for(counter=init, condition, counter=increment, (statement, ...))
    for_loop = "for(" > variable > ',' > for_condition > ',' > variable > ',' > '(' > (block_statement % ',') > ')' > ')';

    for_condition = hold[compare] | (expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression);

    block_statement = variable | loop_function | expression;

    loop_function = identifier >> '(' >> argument_list >> ')' >> ('=' > expression);

    argument_list = -(identifier % ',');

    //if(condition, (statement, ...), (statement, ...))
    if_expression = "if(" > for_condition > ',' > '(' > (block_statement % ',') > ')' > ',' > '(' > (block_statement % ',') > ')' > ')';

    //annotate the items with the expression's position
    on_success(unary, 
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(addition, 
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(multiplication, 
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(multiply, 
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(function_call, 
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(definite_integral, 
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(derivative_at_point, 
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(evaluate_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(limit_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(no_fences_function_call, 
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(identifier, 
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(mixed_division, 
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_string_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(degree_minute_second,
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_div_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_mul, 
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_fraction_mul, 
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(compare, 
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(loop,
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(for_loop,
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(if_expression,
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(variable, 
        boost::phoenix::function<Annotation<yutovo_calculator::Real>>(Annotation<yutovo_calculator::Real>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    
    on_error<fail>(expression, 
        boost::phoenix::function<ErrorHandler<SyntaxException>>(ErrorHandler<SyntaxException>(id, expr.begin(), expr.end(), SyntaxError))(_3));
    
    // BOOST_SPIRIT_DEBUG_NODE(expression);
    // BOOST_SPIRIT_DEBUG_NODE(unary);
    // BOOST_SPIRIT_DEBUG_NODE(derivative_at_point);
    // BOOST_SPIRIT_DEBUG_NODE(number);
    // BOOST_SPIRIT_DEBUG_NODE(multiply);
    // BOOST_SPIRIT_DEBUG_NODE(addition);
    // BOOST_SPIRIT_DEBUG_NODE(unary_operation);
    // BOOST_SPIRIT_DEBUG_NODE(postfix_operation);
    // BOOST_SPIRIT_DEBUG_NODE(multiplication);
    // BOOST_SPIRIT_DEBUG_NODE(mixed_division);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_string_mul);
    // BOOST_SPIRIT_DEBUG_NODE(function_call);
    // BOOST_SPIRIT_DEBUG_NODE(function_param);
    // BOOST_SPIRIT_DEBUG_NODE(identifier);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_mul);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_div_mul);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_function_mul);
    // BOOST_SPIRIT_DEBUG_NODE(compare);
    // BOOST_SPIRIT_DEBUG_NODE(loop);
    // BOOST_SPIRIT_DEBUG_NODE(variable);
    // BOOST_SPIRIT_DEBUG_NODE(name);
}

template<>
Expression<yutovo_calculator::Rational>::Expression(LogicalId id, std::u32string& expr, Solver<Rational>* _solver) : 
    Expression::base_type(expression),
    solver(_solver)
{
    using unicode::char_;
    using boost::spirit::qi::raw;
    using boost::spirit::qi::lexeme;
    using unicode::alnum;
    using unicode::alpha;
    using boost::spirit::qi::omit;
    using boost::spirit::qi::on_error;
    using boost::spirit::qi::fail;
    using boost::spirit::qi::lit;
    using boost::spirit::qi::hold;
    using boost::spirit::qi::attr;
    using boost::spirit::qi::eps;
    using boost::phoenix::function;
    using boost::phoenix::bind;
    using boost::phoenix::ref;
    using namespace boost::phoenix::arg_names;
    qi::_1_type _1;
    qi::_3_type _3;

    recursion_guard = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)];

    expression = addition.alias();
    
    addition = multiplication >> *((char_('+') > multiplication) | (char_('-') > multiplication));
    
    multiplication = (unary >> *(multiply));

    multiply = (char_('*') > unary) | (char_('/') > unary) | (char_('%') > unary);

    symbolic_body = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)] >> +( (char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U'(') - unicode::char_(U')')) );

    on_success(symbolic_body, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    symbolic_arg = raw[ +( (char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U',') - unicode::char_(U'(') - unicode::char_(U')')) ) ];

    definite_integral = boost::spirit::qi::lit("definite_integral") >>
        '(' > expression > ',' > expression > ',' > symbolic_arg > ',' > name > ')';

    derivative_variable = name >> '=' > expression;
    
    derivative_at_point = lit("derivative") >> '(' >> symbolic_arg >> ',' >> '[' >> derivative_variable % ',' >> ']' >> ')';

    evaluate_at_point = lit("evaluate") >> '(' >> symbolic_arg >> ',' >> '[' >> derivative_variable % ',' >> ']' >> ')';
    
    ExpressionNode<yutovo_calculator::Rational> zero_limit_direction;
    NumberNode<yutovo_calculator::Rational> zero_direction_node;
    zero_direction_node.number = U"0";
    zero_limit_direction.first = zero_direction_node;
    //a single limit variable without brackets: the positional form limit(f, x, 0) and the equation form limit(f, x=0)
    limit_variable = name >> omit[char_(U'=') | char_(U',')] > expression;

    limit_at_point = lit("limit") >> '(' >> symbolic_arg >> ',' >>
        (('[' >> derivative_variable % ',' >> ']') | limit_variable) >>
        ((',' > expression) | attr(zero_limit_direction)) >> ')';

    unary = recursion_guard >> (hold[derivative_at_point] | hold[evaluate_at_point] | hold[limit_at_point] | definite_integral | 
        loop | for_loop | if_expression | array | compare | implicit_function_mul | implicit_post_function_mul | implicit_div_mul | 
        implicit_string_mul | implicit_fraction_mul | mixed_division | implicit_mul | number | function_call | no_fences_function_call | 
        identifier | unary_operation | module | '(' > expression > ')');

    on_success(unary, bind(&LeaveRecursionDepth, ref(recursion_depth)));
    
    number = digits_number;

    mixed_division = (number >> '(' >> number >> '/' >> number >> ')');

    implicit_div_mul = ('(' >> expression >> ')' >> '/' >> '(' >> expression >> ')' >> identifier);

    implicit_fraction_mul = '(' >> number >> '/' >> number >> ')' >> identifier;

    implicit_string_mul = (number >> identifier);

    implicit_mul = number >> '(' >> expression > ')';

    implicit_function_mul = digits_number >> function_call;

    implicit_post_function_mul = function_call >> identifier;
    
    digits_number = (+char_("0-9") >> -(char_('.') >> *char_("0-9"))) | (char_('.') >> +char_("0-9"));

    number = digits_number;

    identifier = name >> -('{' > (digits_number | name) > '}');
    
    //0x00B0 = U'°', 39 = U'\'', 0x20BD = U'₽', 0x00A2 = U'¢', 0x0024 = U'$', 0x00A2 = U'€', 0x00A5 = U'¥', 0x20B9 = U'₹'
    name = (raw[lexeme[(alpha | char_(U'∞') | char_(0x00B0) | char_(39) | char_(U'_') | char_(0x20BD) | char_(0x0024) | char_(0x00A2) | 
        char_(0x20AC) | char_(0x00A5) | char_(0x20B9)) >> *(alnum | char_(39) | char_(U'_') | char_(0x0024))]]);

    unary_operation = (char_('+') > unary) | (char_('-') > unary);

    module = '|' >> expression > '|';
    
    function_call = (identifier >> '(' >> -(expression % ',') > ')');

    no_fences_function_call = (identifier >> ':' >> *(expression >> omit[',']) >> function_param);
    
    function_param = number | identifier | '(' > expression > ')';

    compare = '(' >> expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] | 
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression >> ')';

    loop = "loop(" > variable > ',' > compare > ',' > variable > ',' > variable > ',' > variable > ')';

    array = '[' >> -(expression % ',') > ']';

    variable = identifier >> ('=' > expression);

    //for(counter=init, condition, counter=increment, (statement, ...))
    for_loop = "for(" > variable > ',' > for_condition > ',' > variable > ',' > '(' > (block_statement % ',') > ')' > ')';

    for_condition = hold[compare] | (expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression);

    block_statement = variable | loop_function | expression;

    loop_function = identifier >> '(' >> argument_list >> ')' >> ('=' > expression);

    argument_list = -(identifier % ',');

    //if(condition, (statement, ...), (statement, ...))
    if_expression = "if(" > for_condition > ',' > '(' > (block_statement % ',') > ')' > ',' >
        '(' > (block_statement % ',') > ')' > ')';

    //annotate the items with an expression's position
    on_success(unary, boost::phoenix::function<Annotation<yutovo_calculator::Rational>>(Annotation<yutovo_calculator::Rational>(expr.begin(), 
        expr.end(), id, &solver->parser_context))(qi::_val, _1));
    on_success(addition, boost::phoenix::function<Annotation<yutovo_calculator::Rational>>(Annotation<yutovo_calculator::Rational>(expr.begin(), 
        expr.end(), id, &solver->parser_context))(qi::_val, _1));
    on_success(multiplication, boost::phoenix::function<Annotation<yutovo_calculator::Rational>>(Annotation<yutovo_calculator::Rational>(expr.begin(), 
        expr.end(), id, &solver->parser_context))(qi::_val, _1));
    on_success(multiply, boost::phoenix::function<Annotation<yutovo_calculator::Rational>>(Annotation<yutovo_calculator::Rational>(expr.begin(), 
        expr.end(), id, &solver->parser_context))(qi::_val, _1));
    on_success(identifier, boost::phoenix::function<Annotation<yutovo_calculator::Rational>>(Annotation<yutovo_calculator::Rational>(expr.begin(), 
        expr.end(), id, &solver->parser_context))(qi::_val, _1));
    on_success(mixed_division, boost::phoenix::function<Annotation<yutovo_calculator::Rational>>(Annotation<yutovo_calculator::Rational>(expr.begin(), 
        expr.end(), id, &solver->parser_context))(qi::_val, _1));
    on_success(implicit_string_mul, boost::phoenix::function<Annotation<yutovo_calculator::Rational>>(Annotation<yutovo_calculator::Rational>(expr.begin(), 
        expr.end(), id, &solver->parser_context))(qi::_val, _1));
    on_success(implicit_div_mul, boost::phoenix::function<Annotation<yutovo_calculator::Rational>>(Annotation<yutovo_calculator::Rational>(expr.begin(), 
        expr.end(), id, &solver->parser_context))(qi::_val, _1));
    on_success(implicit_mul, boost::phoenix::function<Annotation<yutovo_calculator::Rational>>(Annotation<yutovo_calculator::Rational>(expr.begin(), 
        expr.end(), id, &solver->parser_context))(qi::_val, _1));
    on_success(implicit_fraction_mul, boost::phoenix::function<Annotation<yutovo_calculator::Rational>>(Annotation<yutovo_calculator::Rational>(expr.begin(), 
        expr.end(), id, &solver->parser_context))(qi::_val, _1));
    on_success(compare, 
        boost::phoenix::function<Annotation<yutovo_calculator::Rational>>(Annotation<yutovo_calculator::Rational>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(definite_integral,
        boost::phoenix::function<Annotation<yutovo_calculator::Rational>>(Annotation<yutovo_calculator::Rational>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(derivative_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Rational>>(Annotation<yutovo_calculator::Rational>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(evaluate_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Rational>>(Annotation<yutovo_calculator::Rational>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(limit_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Rational>>(Annotation<yutovo_calculator::Rational>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));

    //work out the exceptions
    on_error<fail>(expression, 
        boost::phoenix::function<ErrorHandler<SyntaxException>>(ErrorHandler<SyntaxException>(id, expr.begin(), expr.end(), SyntaxError))(_3));
    
    // BOOST_SPIRIT_DEBUG_NODE(expression);
    // BOOST_SPIRIT_DEBUG_NODE(addition);
    // BOOST_SPIRIT_DEBUG_NODE(mixed_division);
    // BOOST_SPIRIT_DEBUG_NODE(multiplication);
    // BOOST_SPIRIT_DEBUG_NODE(number);
    // BOOST_SPIRIT_DEBUG_NODE(function_call);
    // BOOST_SPIRIT_DEBUG_NODE(identifier);
}

template<>
Expression<Complex>::Expression(LogicalId id, std::u32string& expr, Solver<Complex>* _solver) : 
    Expression::base_type(expression),
    solver(_solver)
{
    using unicode::char_;
    using boost::spirit::qi::raw;
    using boost::spirit::qi::lexeme;
    using unicode::alnum;
    using unicode::alpha;
    using boost::spirit::qi::omit;
    using boost::spirit::qi::no_case;
    using boost::spirit::qi::on_error;
    using boost::spirit::qi::fail;
    using boost::spirit::qi::lit;
    using boost::spirit::qi::hold;
    using boost::spirit::qi::attr;
    using boost::spirit::qi::eps;
    using boost::phoenix::function;
    using boost::phoenix::bind;
    using boost::phoenix::ref;
    using namespace boost::phoenix::arg_names;
    qi::_1_type _1;
    qi::_3_type _3;

    recursion_guard = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)];

    expression = addition.alias();
    
    addition = multiplication >> *((char_('+') > multiplication) | (char_('-') > multiplication));
    
    multiplication = unary >> *(multiply);

    multiply = char_('*') > unary | char_('/') > unary | char_('%') > unary;

    unary = recursion_guard >> (hold[derivative_at_point] | hold[evaluate_at_point] | hold[limit_at_point] | definite_integral | 
        loop | for_loop | if_expression | array | compare | implicit_function_mul | implicit_post_function_mul | postfix_operation | 
        implicit_div_mul | implicit_string_mul | implicit_fraction_mul | mixed_division | implicit_mul | number | 
        function_call | no_fences_function_call | identifier | unary_operation | module | '(' > expression > ')');

    on_success(unary, bind(&LeaveRecursionDepth, ref(recursion_depth)));
    
    number = exp_number | digits_number;
    
    digits_number = (+char_("0-9") >> -(char_('.') >> *char_("0-9"))) | (char_('.') >> +char_("0-9"));

    integer_number_str = +char_("0-9");

    integer_number = integer_number_str;

    mixed_division = integer_number >> '(' >> integer_number >> '/' >> integer_number > ')';

    implicit_fraction_mul = '(' >> number >> '/' >> number >> ')' >> identifier;

    real_number = digits_number;

    exp_number = digits_number >> raw[lexeme[(no_case[char_("E")] > (char_('+') | char_('-')))]] > +(char_("0-9"));

    identifier = name >> -('{' > (integer_number_str | name) > '}');

    implicit_div_mul = '(' >> expression >> ')' >> '/' >> '(' >> expression >> ')' >> identifier;

    implicit_string_mul = (number >> identifier);

    implicit_mul = real_number >> '(' >> expression > ')';

    implicit_function_mul = digits_number >> function_call;

    implicit_post_function_mul = function_call >> identifier;

    name = raw[lexeme[(alpha | '_') >> *(alnum | '_')]];

    unary_operation = (char_('+') > unary) | (char_('-') > unary);

    module = '|' >> expression > '|';

    postfix_operation = ((number | '(' > expression > ')') >> char_('!'));
    
    symbolic_body = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)] >> +( (char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U'(') - unicode::char_(U')')) );

    on_success(symbolic_body, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    symbolic_arg = raw[ +( (char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U',') - unicode::char_(U'(') - unicode::char_(U')')) ) ];

    definite_integral = lit("definite_integral") >> '(' > expression > ',' > expression > ',' > symbolic_arg > ',' > name > ')';

    derivative_variable = name >> '=' > expression;

    derivative_at_point = lit("derivative") >> '(' >> symbolic_arg >> ',' >> '[' >> derivative_variable % ',' >> ']' >> ')';

    evaluate_at_point = lit("evaluate") >> '(' >> symbolic_arg >> ',' >> '[' >> derivative_variable % ',' >> ']' >> ')';

    ExpressionNode<yutovo_calculator::Complex> zero_limit_direction;
    NumberNode<yutovo_calculator::Complex> zero_direction_node;
    zero_direction_node.number = U"0";
    zero_limit_direction.first = zero_direction_node;
    //a single limit variable without brackets: the positional form limit(f, x, 0) and the equation form limit(f, x=0)
    limit_variable = name >> omit[char_(U'=') | char_(U',')] > expression;

    limit_at_point = lit("limit") >> '(' >> symbolic_arg >> ',' >> (('[' >> derivative_variable % ',' >> ']') | limit_variable) >>
        ((',' > expression) | attr(zero_limit_direction)) >> ')';

    function_call = identifier >> '(' >> -(expression % ',') > ')';

    no_fences_function_call = (identifier >> ':' >> *(expression >> omit[',']) >> function_param);

    function_param = number | identifier | '(' > expression > ')';

    compare = '(' >> expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression >> ')';

    loop = "loop(" > variable > ',' > compare > ',' > variable > ',' > variable > ',' > variable > ')';

    array = '[' >> -(expression % ',') > ']';

    variable = identifier >> ('=' > expression);

    //for(counter=init, condition, counter=increment, (statement, ...))
    for_loop = "for(" > variable > ',' > for_condition > ',' > variable > ',' > '(' > (block_statement % ',') > ')' > ')';

    for_condition = hold[compare] | (expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression);

    block_statement = variable | loop_function | expression;

    loop_function = identifier >> '(' >> argument_list >> ')' >> ('=' > expression);

    argument_list = -(identifier % ',');

    //if(condition, (statement, ...), (statement, ...))
    if_expression = "if(" > for_condition > ',' > '(' > (block_statement % ',') > ')' > ',' > '(' > (block_statement % ',') > ')' > ')';

    //annotate the items with the expression's position
    on_success(unary,
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(addition, 
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(multiplication, 
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(multiply, 
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(function_call, 
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(definite_integral, 
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(derivative_at_point, 
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(evaluate_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(limit_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(no_fences_function_call, 
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(identifier, 
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(mixed_division, 
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_string_mul, 
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_div_mul, 
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_mul, 
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_fraction_mul, 
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(compare, 
        boost::phoenix::function<Annotation<yutovo_calculator::Complex>>(Annotation<yutovo_calculator::Complex>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    
    on_error<fail>(expression, 
        boost::phoenix::function<ErrorHandler<SyntaxException>>(ErrorHandler<SyntaxException>(id, expr.begin(), expr.end(), SyntaxError))(_3));
    
    // BOOST_SPIRIT_DEBUG_NODE(expression);
    // BOOST_SPIRIT_DEBUG_NODE(addition);
    // BOOST_SPIRIT_DEBUG_NODE(multiplication);
    // BOOST_SPIRIT_DEBUG_NODE(mixed_division);
    // BOOST_SPIRIT_DEBUG_NODE(number);
    // BOOST_SPIRIT_DEBUG_NODE(function_call);
    // BOOST_SPIRIT_DEBUG_NODE(identifier);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_mul);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_div_mul);
}

template<>
Expression<Array<Real>>::Expression(LogicalId id, std::u32string& expr, Solver<Array<Real>>* _solver) :
    Expression::base_type(expression),
    solver(_solver)
{
    using unicode::char_;
    using boost::spirit::qi::raw;
    using boost::spirit::qi::lexeme;
    using unicode::alnum;
    using unicode::alpha;
    using boost::spirit::qi::omit;
    using boost::spirit::qi::no_case;
    using boost::spirit::qi::on_error;
    using boost::spirit::qi::fail;
    using boost::spirit::qi::lit;
    using boost::spirit::qi::hold;
    using boost::spirit::qi::attr;
    using boost::spirit::qi::eps;
    using boost::phoenix::function;
    using boost::phoenix::bind;
    using boost::phoenix::ref;
    using namespace boost::phoenix::arg_names;
    qi::_1_type _1;
    qi::_3_type _3;

    recursion_guard = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)];

    expression = addition.alias();
    
    addition = multiplication >> *((char_('+') > multiplication) | (char_('-') > multiplication));
    
    multiplication = unary >> *(multiply);

    multiply = char_('*') > unary | char_('/') > unary | char_('%') >> unary;
    
    unary = recursion_guard >> (definite_integral | loop | for_loop | if_expression | array | compare | implicit_function_mul | 
        implicit_post_function_mul | postfix_operation | implicit_div_mul | degree_minute_second | implicit_string_mul | 
        implicit_fraction_mul | mixed_division | implicit_mul | number | function_call | no_fences_function_call | 
        identifier | unary_operation | module | '(' > expression > ')');

    on_success(unary, bind(&LeaveRecursionDepth, ref(recursion_depth)));
    
    number = exp_number | digits_number;
    
    number = exp_number | digits_number;
    
    digits_number = (+char_("0-9") >> -(char_('.') >> *char_("0-9"))) | (char_('.') >> +char_("0-9"));

    integer_number_str = +char_("0-9");

    integer_number = integer_number_str;

    mixed_division = integer_number >> '(' >> integer_number >> '/' >> integer_number > ')';

    implicit_fraction_mul = '(' >> number >> '/' >> number >> ')' >> identifier;

    implicit_function_mul = digits_number >> function_call;

    implicit_post_function_mul = function_call >> identifier;

    real_number = digits_number;

    exp_number = digits_number >> raw[lexeme[(no_case[char_("E")] > (char_('+') | char_('-')))]] > +(char_("0-9"));

    identifier = name >> -('{' > subscript > '}');

    subscript = raw[expression];

    implicit_div_mul = '(' >> expression >> ')' >> '/' >> '(' >> expression >> ')' >> identifier;

    implicit_string_mul = (number >> identifier);

    //0x00B0 = U'°', 39 = U'\''
    NumberNode<Array<Real>> zero_degrees;
    zero_degrees.number = U"0";
    degree_minute_second = (number >> omit[char_(0x00B0)] >> number >> omit[char_(39)] >> number >> omit[char_(39)] >> omit[char_(39)]) |
        (number >> omit[char_(0x00B0)] >> number >> omit[char_(39)]) |
        (attr(zero_degrees) >> number >> omit[char_(39)] >> number >> omit[char_(39)] >> omit[char_(39)]);

    implicit_mul = real_number >> '(' >> expression > ')';

    //0x00B0 = U'°', 39 = U'\'', 0x20BD = U'₽', 0x00A2 = U'¢', 0x0024 = U'$', 0x20AC = U'€', 0x00A5 = U'¥', 0x20B9 = U'₹'
    name = (raw[lexeme[(alpha | char_(0x00B0) | char_(U'\'') | char_(U'_') | char_(0x20BD) | char_(U'$') | char_(0x00A2) | char_(0x20AC) | char_(0x00A5) |
        char_(0x20B9)) >> *(alnum | char_(U'\'') | char_(U'_') | char_(U'$'))]]);

    unary_operation = (char_('+') > unary) | (char_('-') > unary);

    module = '|' >> expression > '|';

    postfix_operation = (identifier >> char_('!')) | ((number | '(' > expression > ')') >> char_('!'));
    
    symbolic_body = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)] >> +((char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U'(') - unicode::char_(U')')));

    on_success(symbolic_body, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    symbolic_arg = raw[+( (char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U',') - unicode::char_(U'(') - unicode::char_(U')')))];

    definite_integral = lit("definite_integral") >> '(' > expression > ',' > expression > ',' > symbolic_arg > ',' > name > ')';

    function_call = identifier >> '(' >> -(expression % ',') > ')';
    
    no_fences_function_call = (identifier >> ':' >> *(expression >> omit[',']) >> function_param);
    
    function_param = number | identifier | '(' > expression > ')';

    compare = '(' >> expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] | 
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression >> ')';

    loop = "loop(" > variable > ',' > compare > ',' > variable > ',' > variable > ',' > variable > ')';

    array = '[' >> -(expression % ',') > ']';

    variable = identifier >> ('=' > expression);

    //for(counter=init, condition, counter=increment, (statement, ...))
    for_loop = "for(" > variable > ',' > for_condition > ',' > variable > ',' > '(' > (block_statement % ',') > ')' > ')';

    for_condition = hold[compare] | (expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression);

    block_statement = variable | loop_function | expression;

    loop_function = identifier >> '(' >> argument_list >> ')' >> ('=' > expression);

    argument_list = -(identifier % ',');

    //if(condition, (statement, ...), (statement, ...))
    if_expression = "if(" > for_condition > ',' > '(' > (block_statement % ',') > ')' > ',' > '(' > (block_statement % ',') > ')' > ')';

    //annotate the items with the expression's position
    on_success(unary, 
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(addition, 
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(multiplication, 
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(multiply, 
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(function_call, 
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(definite_integral, 
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(no_fences_function_call, 
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(identifier, 
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(mixed_division, 
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_string_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(degree_minute_second,
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_div_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_mul, 
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_fraction_mul, 
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(compare, 
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    on_success(loop,
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(for_loop,
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(if_expression,
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(variable, 
        boost::phoenix::function<Annotation<yutovo_calculator::Array<Real>>>(Annotation<yutovo_calculator::Array<Real>>(expr.begin(), expr.end(), id, 
        &solver->parser_context))(qi::_val, _1));
    
    on_error<fail>(expression, 
        boost::phoenix::function<ErrorHandler<SyntaxException>>(ErrorHandler<SyntaxException>(id, expr.begin(), expr.end(), SyntaxError))(_3));
    
    // BOOST_SPIRIT_DEBUG_NODE(expression);
    // BOOST_SPIRIT_DEBUG_NODE(addition);
    // BOOST_SPIRIT_DEBUG_NODE(unary_operation);
    // BOOST_SPIRIT_DEBUG_NODE(postfix_operation);
    // BOOST_SPIRIT_DEBUG_NODE(multiplication);
    // BOOST_SPIRIT_DEBUG_NODE(mixed_division);
    // BOOST_SPIRIT_DEBUG_NODE(number);
    // BOOST_SPIRIT_DEBUG_NODE(function_call);
    // BOOST_SPIRIT_DEBUG_NODE(function_param);
    // BOOST_SPIRIT_DEBUG_NODE(identifier);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_mul);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_div_mul);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_function_mul);
    // BOOST_SPIRIT_DEBUG_NODE(compare);
    // BOOST_SPIRIT_DEBUG_NODE(loop);
    // BOOST_SPIRIT_DEBUG_NODE(variable);
}

template<>
Expression<Matrix<Real>>::Expression(LogicalId id, std::u32string& expr, Solver<Matrix<Real>>* _solver) :
    Expression::base_type(expression),
    solver(_solver)
{
    using unicode::char_;
    using boost::spirit::qi::raw;
    using boost::spirit::qi::lexeme;
    using boost::spirit::qi::hold;
    using unicode::alnum;
    using unicode::alpha;
    using boost::spirit::qi::omit;
    using boost::spirit::qi::no_case;
    using boost::spirit::qi::on_error;
    using boost::spirit::qi::fail;
    using boost::spirit::qi::eps;
    using boost::phoenix::function;
    using boost::phoenix::bind;
    using boost::phoenix::ref;
    using namespace boost::phoenix::arg_names;
    qi::_1_type _1;
    qi::_3_type _3;

    recursion_guard = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)];

    expression = addition.alias();

    addition = multiplication >> *((char_('+') > multiplication) | (char_('-') > multiplication));

    multiplication = unary >> *(multiply);

    multiply = char_('*') > unary | char_('/') > unary;

    unary = recursion_guard >> (loop | for_loop | if_expression | compare | implicit_function_mul | implicit_post_function_mul |
        implicit_div_mul | implicit_string_mul | implicit_fraction_mul | mixed_division | implicit_mul | number |
        function_call | no_fences_function_call | identifier | unary_operation | module | array | '(' > expression > ')');

    on_success(unary, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    number = exp_number | digits_number;

    digits_number = (+char_("0-9") >> -(char_('.') >> *char_("0-9"))) | (char_('.') >> +char_("0-9"));

    integer_number_str = +char_("0-9");

    integer_number = integer_number_str;

    mixed_division = integer_number >> '(' >> integer_number >> '/' >> integer_number > ')';

    implicit_fraction_mul = '(' >> number >> '/' >> number >> ')' >> identifier;

    implicit_function_mul = digits_number >> function_call;

    implicit_post_function_mul = function_call >> identifier;

    real_number = digits_number;

    exp_number = digits_number >> raw[lexeme[(no_case[char_("E")] > (char_('+') | char_('-')))]] > +(char_("0-9"));

    identifier = name >> -('{' > subscript > '}');

    subscript = raw[expression > ',' > expression];

    implicit_div_mul = '(' >> expression >> ')' >> '/' >> '(' >> expression >> ')' >> identifier;

    implicit_string_mul = (number >> identifier);

    implicit_mul = real_number >> '(' >> expression > ')';

    //0x00B0 = U'°', 39 = U'\'', 0x20BD = U'₽', 0x00A2 = U'¢', 0x0024 = U'$', 0x20AC = U'€', 0x00A5 = U'¥', 0x20B9 = U'₹'
    name = (raw[lexeme[(alpha | char_(0x00B0) | char_(U'\'') | char_(U'_') | char_(0x20BD) | char_(U'$') | char_(0x00A2) | char_(0x20AC) | char_(0x00A5) |
        char_(0x20B9)) >> *(alnum | char_(U'\'') | char_(U'_') | char_(U'$'))]]);

    unary_operation = (char_('+') > unary) | (char_('-') > unary);

    module = '|' >> expression > '|';

    symbolic_body = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)] >> +((char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U'(') - unicode::char_(U')')));

    on_success(symbolic_body, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    function_call = identifier >> '(' >> -(expression % ',') > ')';

    no_fences_function_call = (identifier >> ':' >> *(expression >> omit[',']) >> function_param);

    function_param = number | identifier | '(' > expression > ')';

    compare = '(' >> expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression >> ')';

    loop = "loop(" > variable > ',' > compare > ',' > variable > ',' > variable > ',' > variable > ')';

    array = hold['(' >> -(expression % ',') >> ')'];

    variable = identifier >> ('=' > expression);

    //for(counter=init, condition, counter=increment, (statement, ...))
    for_loop = "for(" > variable > ',' > for_condition > ',' > variable > ',' > '(' > (block_statement % ',') > ')' > ')';

    for_condition = hold[compare] | (expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression);

    block_statement = variable | loop_function | expression;

    loop_function = identifier >> '(' >> argument_list >> ')' >> ('=' > expression);

    argument_list = -(identifier % ',');

    //if(condition, (statement, ...), (statement, ...))
    if_expression = "if(" > for_condition > ',' > '(' > (block_statement % ',') > ')' > ',' > '(' > (block_statement % ',') > ')' > ')';

    //annotate the items with the expression's position
    on_success(unary,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(addition,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiplication,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiply,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(function_call,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(no_fences_function_call,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(identifier,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(mixed_division,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_string_mul,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_div_mul,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_mul,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_fraction_mul,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(compare,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(loop,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(for_loop,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(if_expression,
        boost::phoenix::function<Annotation<Matrix<Real>>>(Annotation<Matrix<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));

    //work out the exceptions
    on_error<fail>(expression,
        boost::phoenix::function<ErrorHandler<SyntaxException>>(ErrorHandler<SyntaxException>(id, expr.begin(), expr.end(), SyntaxError))(_3));
}

template<>
Expression<Matrix<Rational>>::Expression(LogicalId id, std::u32string& expr, Solver<Matrix<Rational>>* _solver) :
    Expression::base_type(expression),
    solver(_solver)
{
    using unicode::char_;
    using boost::spirit::qi::raw;
    using boost::spirit::qi::lexeme;
    using boost::spirit::qi::hold;
    using unicode::alnum;
    using unicode::alpha;
    using boost::spirit::qi::omit;
    using boost::spirit::qi::on_error;
    using boost::spirit::qi::fail;
    using boost::spirit::qi::eps;
    using boost::phoenix::function;
    using boost::phoenix::bind;
    using boost::phoenix::ref;
    using namespace boost::phoenix::arg_names;
    qi::_1_type _1;
    qi::_3_type _3;

    recursion_guard = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)];

    expression = addition.alias();

    addition = multiplication >> *((char_('+') > multiplication) | (char_('-') > multiplication));

    multiplication = unary >> *(multiply);

    multiply = char_('*') > unary | char_('/') > unary;

    unary = recursion_guard >> (loop | for_loop | if_expression | compare | implicit_function_mul | implicit_post_function_mul |
        implicit_div_mul | implicit_string_mul | implicit_fraction_mul | mixed_division | implicit_mul | number |
        function_call | no_fences_function_call | identifier | unary_operation | module | array | '(' > expression > ')');

    on_success(unary, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    number = digits_number;

    mixed_division = (number >> '(' >> number >> '/' >> number >> ')');

    implicit_div_mul = ('(' >> expression >> ')' >> '/' >> '(' >> expression >> ')' >> identifier);

    implicit_fraction_mul = '(' >> number >> '/' >> number >> ')' >> identifier;

    implicit_string_mul = (number >> identifier);

    implicit_mul = number >> '(' >> expression > ')';

    implicit_function_mul = digits_number >> function_call;

    implicit_post_function_mul = function_call >> identifier;

    digits_number = (+char_("0-9") >> -(char_('.') >> *char_("0-9"))) | (char_('.') >> +char_("0-9"));

    identifier = name >> -('{' > subscript > '}');

    subscript = raw[expression > ',' > expression];

    //0x00B0 = U'°', 39 = U'\'', 0x20BD = U'₽', 0x00A2 = U'¢', 0x0024 = U'$', 0x00A2 = U'€', 0x00A5 = U'¥', 0x20B9 = U'₹'
    name = (raw[lexeme[(alpha | char_(U'∞') | char_(0x00B0) | char_(39) | char_(U'_') | char_(0x20BD) | char_(0x0024) | char_(0x00A2) |
        char_(0x20AC) | char_(0x00A5) | char_(0x20B9)) >> *(alnum | char_(39) | char_(U'_') | char_(0x0024))]]);

    unary_operation = (char_('+') > unary) | (char_('-') > unary);

    module = '|' >> expression > '|';

    function_call = (identifier >> '(' >> -(expression % ',') > ')');

    no_fences_function_call = (identifier >> ':' >> *(expression >> omit[',']) >> function_param);

    function_param = number | identifier | '(' > expression > ')';

    compare = '(' >> expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression >> ')';

    loop = "loop(" > variable > ',' > compare > ',' > variable > ',' > variable > ',' > variable > ')';

    array = hold['(' >> -(expression % ',') >> ')'];

    variable = identifier >> ('=' > expression);

    //for(counter=init, condition, counter=increment, (statement, ...))
    for_loop = "for(" > variable > ',' > for_condition > ',' > variable > ',' > '(' > (block_statement % ',') > ')' > ')';

    for_condition = hold[compare] | (expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression);

    block_statement = variable | loop_function | expression;

    loop_function = identifier >> '(' >> argument_list >> ')' >> ('=' > expression);

    argument_list = -(identifier % ',');

    //if(condition, (statement, ...), (statement, ...))
    if_expression = "if(" > for_condition > ',' > '(' > (block_statement % ',') > ')' > ',' > '(' > (block_statement % ',') > ')' > ')';

    //annotate the items with the expression's position
    on_success(unary,
        boost::phoenix::function<Annotation<Matrix<Rational>>>(Annotation<Matrix<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(addition,
        boost::phoenix::function<Annotation<Matrix<Rational>>>(Annotation<Matrix<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiplication,
        boost::phoenix::function<Annotation<Matrix<Rational>>>(Annotation<Matrix<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiply,
        boost::phoenix::function<Annotation<Matrix<Rational>>>(Annotation<Matrix<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(identifier,
        boost::phoenix::function<Annotation<Matrix<Rational>>>(Annotation<Matrix<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(mixed_division,
        boost::phoenix::function<Annotation<Matrix<Rational>>>(Annotation<Matrix<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_string_mul,
        boost::phoenix::function<Annotation<Matrix<Rational>>>(Annotation<Matrix<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_div_mul,
        boost::phoenix::function<Annotation<Matrix<Rational>>>(Annotation<Matrix<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_mul,
        boost::phoenix::function<Annotation<Matrix<Rational>>>(Annotation<Matrix<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_fraction_mul,
        boost::phoenix::function<Annotation<Matrix<Rational>>>(Annotation<Matrix<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(compare,
        boost::phoenix::function<Annotation<Matrix<Rational>>>(Annotation<Matrix<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(loop,
        boost::phoenix::function<Annotation<Matrix<Rational>>>(Annotation<Matrix<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(for_loop,
        boost::phoenix::function<Annotation<Matrix<Rational>>>(Annotation<Matrix<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(if_expression,
        boost::phoenix::function<Annotation<Matrix<Rational>>>(Annotation<Matrix<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));

    //work out the exceptions
    on_error<fail>(expression,
        boost::phoenix::function<ErrorHandler<SyntaxException>>(ErrorHandler<SyntaxException>(id, expr.begin(), expr.end(), SyntaxError))(_3));
}

template<>
Expression<Matrix<Complex>>::Expression(LogicalId id, std::u32string& expr, Solver<Matrix<Complex>>* _solver) :
    Expression::base_type(expression),
    solver(_solver)
{
    using unicode::char_;
    using boost::spirit::qi::raw;
    using boost::spirit::qi::lexeme;
    using boost::spirit::qi::hold;
    using unicode::alnum;
    using unicode::alpha;
    using boost::spirit::qi::omit;
    using boost::spirit::qi::no_case;
    using boost::spirit::qi::on_error;
    using boost::spirit::qi::fail;
    using boost::spirit::qi::eps;
    using boost::phoenix::function;
    using boost::phoenix::bind;
    using boost::phoenix::ref;
    using namespace boost::phoenix::arg_names;
    qi::_1_type _1;
    qi::_3_type _3;

    recursion_guard = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)];

    expression = addition.alias();

    addition = multiplication >> *((char_('+') > multiplication) | (char_('-') > multiplication));

    multiplication = unary >> *(multiply);

    multiply = char_('*') > unary | char_('/') > unary;

    unary = recursion_guard >> (loop | for_loop | if_expression | compare | implicit_function_mul | implicit_post_function_mul |
        implicit_div_mul | implicit_string_mul | implicit_fraction_mul | mixed_division | implicit_mul | number |
        function_call | no_fences_function_call | identifier | unary_operation | module | array | '(' > expression > ')');

    on_success(unary, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    number = exp_number | digits_number;

    digits_number = (+char_("0-9") >> -(char_('.') >> *char_("0-9"))) | (char_('.') >> +char_("0-9"));

    integer_number_str = +char_("0-9");

    integer_number = integer_number_str;

    mixed_division = integer_number >> '(' >> integer_number >> '/' >> integer_number > ')';

    implicit_fraction_mul = '(' >> number >> '/' >> number >> ')' >> identifier;

    implicit_function_mul = digits_number >> function_call;

    implicit_post_function_mul = function_call >> identifier;

    real_number = digits_number;

    exp_number = digits_number >> raw[lexeme[(no_case[char_("E")] > (char_('+') | char_('-')))]] > +(char_("0-9"));

    identifier = name >> -('{' > subscript > '}');

    subscript = raw[expression > ',' > expression];

    implicit_div_mul = '(' >> expression >> ')' >> '/' >> '(' >> expression >> ')' >> identifier;

    implicit_string_mul = (number >> identifier);

    implicit_mul = real_number >> '(' >> expression > ')';

    name = raw[lexeme[(alpha | '_') >> *(alnum | '_')]];

    unary_operation = (char_('+') > unary) | (char_('-') > unary);

    module = '|' >> expression > '|';

    function_call = identifier >> '(' >> -(expression % ',') > ')';

    no_fences_function_call = (identifier >> ':' >> *(expression >> omit[',']) >> function_param);

    function_param = number | identifier | '(' > expression > ')';

    compare = '(' >> expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression >> ')';

    loop = "loop(" > variable > ',' > compare > ',' > variable > ',' > variable > ',' > variable > ')';

    array = hold['(' >> -(expression % ',') >> ')'];

    variable = identifier >> ('=' > expression);

    //for(counter=init, condition, counter=increment, (statement, ...))
    for_loop = "for(" > variable > ',' > for_condition > ',' > variable > ',' > '(' > (block_statement % ',') > ')' > ')';

    for_condition = hold[compare] | (expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression);

    block_statement = variable | loop_function | expression;

    loop_function = identifier >> '(' >> argument_list >> ')' >> ('=' > expression);

    argument_list = -(identifier % ',');

    //if(condition, (statement, ...), (statement, ...))
    if_expression = "if(" > for_condition > ',' > '(' > (block_statement % ',') > ')' > ',' > '(' > (block_statement % ',') > ')' > ')';

    //annotate the items with the expression's position
    on_success(unary,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(addition,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiplication,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiply,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(function_call,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(no_fences_function_call,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(identifier,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(mixed_division,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_string_mul,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_div_mul,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_mul,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_fraction_mul,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(compare,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(loop,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(for_loop,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(if_expression,
        boost::phoenix::function<Annotation<Matrix<Complex>>>(Annotation<Matrix<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));

    //work out the exceptions
    on_error<fail>(expression,
        boost::phoenix::function<ErrorHandler<SyntaxException>>(ErrorHandler<SyntaxException>(id, expr.begin(), expr.end(), SyntaxError))(_3));
}

template<>
Expression<Vector<Real>>::Expression(LogicalId id, std::u32string& expr, Solver<Vector<Real>>* _solver) :
    Expression::base_type(expression),
    solver(_solver)
{
    using unicode::char_;
    using boost::spirit::qi::raw;
    using boost::spirit::qi::lexeme;
    using boost::spirit::qi::hold;
    using unicode::alnum;
    using unicode::alpha;
    using boost::spirit::qi::omit;
    using boost::spirit::qi::no_case;
    using boost::spirit::qi::on_error;
    using boost::spirit::qi::fail;
    using boost::spirit::qi::eps;
    using boost::phoenix::function;
    using boost::phoenix::bind;
    using boost::phoenix::ref;
    using namespace boost::phoenix::arg_names;
    qi::_1_type _1;
    qi::_3_type _3;

    recursion_guard = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)];

    expression = addition.alias();

    addition = multiplication >> *((char_('+') > multiplication) | (char_('-') > multiplication));

    multiplication = unary >> *(multiply);

    multiply = char_('*') > unary | char_('/') > unary;

    unary = recursion_guard >> (loop | for_loop | if_expression | compare | implicit_function_mul | implicit_post_function_mul |
        implicit_div_mul | implicit_string_mul | implicit_fraction_mul | mixed_division | implicit_mul | number | function_call | 
        no_fences_function_call | identifier | unary_operation | module | array | '(' > expression > ')');

    on_success(unary, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    number = exp_number | digits_number;

    digits_number = (+char_("0-9") >> -(char_('.') >> *char_("0-9"))) | (char_('.') >> +char_("0-9"));

    integer_number_str = +char_("0-9");

    integer_number = integer_number_str;

    mixed_division = integer_number >> '(' >> integer_number >> '/' >> integer_number > ')';

    implicit_fraction_mul = '(' >> number >> '/' >> number >> ')' >> identifier;

    implicit_function_mul = digits_number >> function_call;

    implicit_post_function_mul = function_call >> identifier;

    real_number = digits_number;

    exp_number = digits_number >> raw[lexeme[(no_case[char_("E")] > (char_('+') | char_('-')))]] > +(char_("0-9"));

    identifier = name >> -('{' > subscript > '}');

    subscript = raw[expression];

    implicit_div_mul = '(' >> expression >> ')' >> '/' >> '(' >> expression >> ')' >> identifier;

    implicit_string_mul = (number >> identifier);

    implicit_mul = real_number >> '(' >> expression > ')';

    //0x00B0 = U'°', 39 = U'\'', 0x20BD = U'₽', 0x00A2 = U'¢', 0x0024 = U'$', 0x20AC = U'€', 0x00A5 = U'¥', 0x20B9 = U'₹'
    name = (raw[lexeme[(alpha | char_(0x00B0) | char_(U'\'') | char_(U'_') | char_(0x20BD) | char_(U'$') | char_(0x00A2) | char_(0x20AC) | char_(0x00A5) |
        char_(0x20B9)) >> *(alnum | char_(U'\'') | char_(U'_') | char_(U'$'))]]);

    unary_operation = (char_('+') > unary) | (char_('-') > unary);

    module = '|' >> expression > '|';

    symbolic_body = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)] >> +((char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U'(') - unicode::char_(U')')));

    on_success(symbolic_body, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    function_call = identifier >> '(' >> -(expression % ',') > ')';

    no_fences_function_call = (identifier >> ':' >> *(expression >> omit[',']) >> function_param);

    function_param = number | identifier | '(' > expression > ')';

    compare = '(' >> expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression >> ')';

    loop = "loop(" > variable > ',' > compare > ',' > variable > ',' > variable > ',' > variable > ')';

    array = hold['(' >> -(expression % ',') >> ')'];

    variable = identifier >> ('=' > expression);

    //for(counter=init, condition, counter=increment, (statement, ...))
    for_loop = "for(" > variable > ',' > for_condition > ',' > variable > ',' > '(' > (block_statement % ',') > ')' > ')';

    for_condition = hold[compare] | (expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression);

    block_statement = variable | loop_function | expression;

    loop_function = identifier >> '(' >> argument_list >> ')' >> ('=' > expression);

    argument_list = -(identifier % ',');

    //if(condition, (statement, ...), (statement, ...))
    if_expression = "if(" > for_condition > ',' > '(' > (block_statement % ',') > ')' > ',' > '(' > (block_statement % ',') > ')' > ')';

    //annotate the items with the expression's position
    on_success(unary,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(addition,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiplication,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiply,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(function_call,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(no_fences_function_call,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(identifier,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(mixed_division,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_string_mul,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_div_mul,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_mul,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_fraction_mul,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(compare,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(loop,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(for_loop,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(if_expression,
        boost::phoenix::function<Annotation<Vector<Real>>>(Annotation<Vector<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));

    //work out the exceptions
    on_error<fail>(expression,
        boost::phoenix::function<ErrorHandler<SyntaxException>>(ErrorHandler<SyntaxException>(id, expr.begin(), expr.end(), SyntaxError))(_3));
}

template<>
Expression<Vector<Rational>>::Expression(LogicalId id, std::u32string& expr, Solver<Vector<Rational>>* _solver) :
    Expression::base_type(expression),
    solver(_solver)
{
    using unicode::char_;
    using boost::spirit::qi::raw;
    using boost::spirit::qi::lexeme;
    using boost::spirit::qi::hold;
    using unicode::alnum;
    using unicode::alpha;
    using boost::spirit::qi::omit;
    using boost::spirit::qi::on_error;
    using boost::spirit::qi::fail;
    using boost::spirit::qi::eps;
    using boost::phoenix::function;
    using boost::phoenix::bind;
    using boost::phoenix::ref;
    using namespace boost::phoenix::arg_names;
    qi::_1_type _1;
    qi::_3_type _3;

    recursion_guard = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)];

    expression = addition.alias();

    addition = multiplication >> *((char_('+') > multiplication) | (char_('-') > multiplication));

    multiplication = unary >> *(multiply);

    multiply = char_('*') > unary | char_('/') > unary;

    unary = recursion_guard >> (loop | for_loop | if_expression | compare | implicit_function_mul | implicit_post_function_mul |
        implicit_div_mul | implicit_string_mul | implicit_fraction_mul | mixed_division | implicit_mul | number |
        function_call | no_fences_function_call | identifier | unary_operation | module | array | '(' > expression > ')');

    on_success(unary, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    number = digits_number;

    mixed_division = (number >> '(' >> number >> '/' >> number >> ')');

    implicit_div_mul = ('(' >> expression >> ')' >> '/' >> '(' >> expression >> ')' >> identifier);

    implicit_fraction_mul = '(' >> number >> '/' >> number >> ')' >> identifier;

    implicit_string_mul = (number >> identifier);

    implicit_mul = number >> '(' >> expression > ')';

    implicit_function_mul = digits_number >> function_call;

    implicit_post_function_mul = function_call >> identifier;

    digits_number = (+char_("0-9") >> -(char_('.') >> *char_("0-9"))) | (char_('.') >> +char_("0-9"));

    identifier = name >> -('{' > subscript > '}');

    subscript = raw[expression];

    //0x00B0 = U'°', 39 = U'\'', 0x20BD = U'₽', 0x00A2 = U'¢', 0x0024 = U'$', 0x00A2 = U'€', 0x00A5 = U'¥', 0x20B9 = U'₹'
    name = (raw[lexeme[(alpha | char_(U'∞') | char_(0x00B0) | char_(39) | char_(U'_') | char_(0x20BD) | char_(0x0024) | char_(0x00A2) |
        char_(0x20AC) | char_(0x00A5) | char_(0x20B9)) >> *(alnum | char_(39) | char_(U'_') | char_(0x0024))]]);

    unary_operation = (char_('+') > unary) | (char_('-') > unary);

    module = '|' >> expression > '|';

    function_call = (identifier >> '(' >> -(expression % ',') > ')');

    no_fences_function_call = (identifier >> ':' >> *(expression >> omit[',']) >> function_param);

    function_param = number | identifier | '(' > expression > ')';

    compare = '(' >> expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression >> ')';

    loop = "loop(" > variable > ',' > compare > ',' > variable > ',' > variable > ',' > variable > ')';

    array = hold['(' >> -(expression % ',') >> ')'];

    variable = identifier >> ('=' > expression);

    //for(counter=init, condition, counter=increment, (statement, ...))
    for_loop = "for(" > variable > ',' > for_condition > ',' > variable > ',' > '(' > (block_statement % ',') > ')' > ')';

    for_condition = hold[compare] | (expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression);

    block_statement = variable | loop_function | expression;

    loop_function = identifier >> '(' >> argument_list >> ')' >> ('=' > expression);

    argument_list = -(identifier % ',');

    //if(condition, (statement, ...), (statement, ...))
    if_expression = "if(" > for_condition > ',' > '(' > (block_statement % ',') > ')' > ',' > '(' > (block_statement % ',') > ')' > ')';

    //annotate the items with the expression's position
    on_success(unary,
        boost::phoenix::function<Annotation<Vector<Rational>>>(Annotation<Vector<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(addition,
        boost::phoenix::function<Annotation<Vector<Rational>>>(Annotation<Vector<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiplication,
        boost::phoenix::function<Annotation<Vector<Rational>>>(Annotation<Vector<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiply,
        boost::phoenix::function<Annotation<Vector<Rational>>>(Annotation<Vector<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(identifier,
        boost::phoenix::function<Annotation<Vector<Rational>>>(Annotation<Vector<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(mixed_division,
        boost::phoenix::function<Annotation<Vector<Rational>>>(Annotation<Vector<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_string_mul,
        boost::phoenix::function<Annotation<Vector<Rational>>>(Annotation<Vector<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_div_mul,
        boost::phoenix::function<Annotation<Vector<Rational>>>(Annotation<Vector<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_mul,
        boost::phoenix::function<Annotation<Vector<Rational>>>(Annotation<Vector<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_fraction_mul,
        boost::phoenix::function<Annotation<Vector<Rational>>>(Annotation<Vector<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(compare,
        boost::phoenix::function<Annotation<Vector<Rational>>>(Annotation<Vector<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(loop,
        boost::phoenix::function<Annotation<Vector<Rational>>>(Annotation<Vector<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(for_loop,
        boost::phoenix::function<Annotation<Vector<Rational>>>(Annotation<Vector<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(if_expression,
        boost::phoenix::function<Annotation<Vector<Rational>>>(Annotation<Vector<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));

    //work out the exceptions
    on_error<fail>(expression,
        boost::phoenix::function<ErrorHandler<SyntaxException>>(ErrorHandler<SyntaxException>(id, expr.begin(), expr.end(), SyntaxError))(_3));
}

template<>
Expression<Vector<Complex>>::Expression(LogicalId id, std::u32string& expr, Solver<Vector<Complex>>* _solver) :
    Expression::base_type(expression),
    solver(_solver)
{
    using unicode::char_;
    using boost::spirit::qi::raw;
    using boost::spirit::qi::lexeme;
    using boost::spirit::qi::hold;
    using unicode::alnum;
    using unicode::alpha;
    using boost::spirit::qi::omit;
    using boost::spirit::qi::no_case;
    using boost::spirit::qi::on_error;
    using boost::spirit::qi::fail;
    using boost::spirit::qi::eps;
    using boost::phoenix::function;
    using boost::phoenix::bind;
    using boost::phoenix::ref;
    using namespace boost::phoenix::arg_names;
    qi::_1_type _1;
    qi::_3_type _3;

    recursion_guard = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)];

    expression = addition.alias();

    addition = multiplication >> *((char_('+') > multiplication) | (char_('-') > multiplication));

    multiplication = unary >> *(multiply);

    multiply = char_('*') > unary | char_('/') > unary;

    unary = recursion_guard >> (loop | for_loop | if_expression | compare | implicit_function_mul | implicit_post_function_mul |
        implicit_div_mul | implicit_string_mul | implicit_fraction_mul | mixed_division | implicit_mul | number |
        function_call | no_fences_function_call | identifier | unary_operation | module | array | '(' > expression > ')');

    on_success(unary, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    number = exp_number | digits_number;

    digits_number = (+char_("0-9") >> -(char_('.') >> *char_("0-9"))) | (char_('.') >> +char_("0-9"));

    integer_number_str = +char_("0-9");

    integer_number = integer_number_str;

    mixed_division = integer_number >> '(' >> integer_number >> '/' >> integer_number > ')';

    implicit_fraction_mul = '(' >> number >> '/' >> number >> ')' >> identifier;

    implicit_function_mul = digits_number >> function_call;

    implicit_post_function_mul = function_call >> identifier;

    real_number = digits_number;

    exp_number = digits_number >> raw[lexeme[(no_case[char_("E")] > (char_('+') | char_('-')))]] > +(char_("0-9"));

    identifier = name >> -('{' > subscript > '}');

    subscript = raw[expression];

    implicit_div_mul = '(' >> expression >> ')' >> '/' >> '(' >> expression >> ')' >> identifier;

    implicit_string_mul = (number >> identifier);

    implicit_mul = real_number >> '(' >> expression > ')';

    name = raw[lexeme[(alpha | '_') >> *(alnum | '_')]];

    unary_operation = (char_('+') > unary) | (char_('-') > unary);

    module = '|' >> expression > '|';

    function_call = identifier >> '(' >> -(expression % ',') > ')';

    no_fences_function_call = (identifier >> ':' >> *(expression >> omit[',']) >> function_param);

    function_param = number | identifier | '(' > expression > ')';

    compare = '(' >> expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression >> ')';

    loop = "loop(" > variable > ',' > compare > ',' > variable > ',' > variable > ',' > variable > ')';

    array = hold['(' >> -(expression % ',') >> ')'];

    variable = identifier >> ('=' > expression);

    //for(counter=init, condition, counter=increment, (statement, ...))
    for_loop = "for(" > variable > ',' > for_condition > ',' > variable > ',' > '(' > (block_statement % ',') > ')' > ')';

    for_condition = hold[compare] | (expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression);

    block_statement = variable | loop_function | expression;

    loop_function = identifier >> '(' >> argument_list >> ')' >> ('=' > expression);

    argument_list = -(identifier % ',');

    //if(condition, (statement, ...), (statement, ...))
    if_expression = "if(" > for_condition > ',' > '(' > (block_statement % ',') > ')' > ',' > '(' > (block_statement % ',') > ')' > ')';

    //annotate the items with the expression's position
    on_success(unary,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(addition,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiplication,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiply,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(function_call,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(no_fences_function_call,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(identifier,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(mixed_division,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_string_mul,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_div_mul,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_mul,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_fraction_mul,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(compare,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(loop,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(for_loop,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(if_expression,
        boost::phoenix::function<Annotation<Vector<Complex>>>(Annotation<Vector<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));

    //work out the exceptions
    on_error<fail>(expression,
        boost::phoenix::function<ErrorHandler<SyntaxException>>(ErrorHandler<SyntaxException>(id, expr.begin(), expr.end(), SyntaxError))(_3));
}

template<>
Expression<Symbolic<Real>>::Expression(LogicalId id, std::u32string& expr, Solver<Symbolic<Real>>* _solver) :
    Expression::base_type(expression),
    solver(_solver)
{
    using unicode::char_;
    using boost::spirit::qi::raw;
    using boost::spirit::qi::lexeme;
    using unicode::alnum;
    using unicode::alpha;
    using boost::spirit::qi::omit;
    using boost::spirit::qi::no_case;
    using boost::spirit::qi::lit;
    using boost::spirit::qi::hold;
    using boost::spirit::qi::attr;
    using boost::spirit::qi::eps;
    using boost::spirit::qi::on_error;
    using boost::spirit::qi::fail;
    using boost::phoenix::function;
    using boost::phoenix::bind;
    using boost::phoenix::ref;
    using namespace boost::phoenix::arg_names;
    qi::_1_type _1;
    qi::_3_type _3;

    recursion_guard = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)];

    expression = addition.alias();

    addition = multiplication >> *((char_(U'+') > multiplication) | (char_(U'-') > multiplication));

    multiplication = unary >> *(multiply);

    multiply = char_('*') > unary | char_('/') > unary | char_('%') >> unary;
    
    unary = recursion_guard >> (hold[derivative_at_point] | hold[evaluate_at_point] | hold[limit_at_point] | loop | 
        for_loop | if_expression | compare | implicit_function_mul | implicit_post_function_mul | postfix_operation | implicit_div_mul | 
        implicit_string_mul | implicit_fraction_mul | mixed_division | implicit_mul | number | function_call | 
        no_fences_function_call | identifier | unary_operation | module | array | '(' > expression > ')');

    on_success(unary, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    number = exp_number | digits_number;

    digits_number = (+char_(U'0', U'9') >> -(char_(U'.') >> *char_(U'0', U'9'))) | (char_(U'.') >> +char_(U'0', U'9'));

    integer_number_str = +char_(U'0', U'9');

    integer_number = integer_number_str;

    mixed_division = integer_number >> '(' >> integer_number >> '/' >> integer_number > ')';

    implicit_fraction_mul = '(' >> number >> '/' >> number >> ')' >> identifier;

    real_number = digits_number;

    exp_number = digits_number >> raw[lexeme[no_case[char_(U'E')] >> (char_(U'+') | char_(U'-'))]] > +(char_(U'0', U'9'));

    identifier = (name | raw[lexeme[char_(U'∞')]]) >> -('{' > (integer_number_str | name) > '}');

    implicit_div_mul = '(' >> expression >> ')' >> '/' >> '(' >> expression >> ')' >> identifier;

    implicit_string_mul = (number >> identifier);

    implicit_mul = real_number >> '(' >> expression > ')';

    implicit_function_mul = digits_number >> function_call;

    implicit_post_function_mul = function_call >> identifier;

    name = raw[lexeme[(alpha | char_(U'_')) >> *(alnum | char_(U'_'))]];

    unary_operation = (char_(U'+') > unary) | (char_(U'-') > unary);

    module = '|' >> expression > '|';

    //the parenthesized base backtracks softly: a round matrix literal must reach the array rule standing later in unary
    postfix_operation = (identifier >> char_(U'!')) | ((number | '(' >> expression >> ')') >> char_(U'!'));

    function_call = identifier >> '(' >> -(expression % ',') > ')';

    symbolic_body = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)] >> +((char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U'(') - unicode::char_(U')')));

    on_success(symbolic_body, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    symbolic_arg = raw[+( (char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U',') - unicode::char_(U'(') - unicode::char_(U')')) )];

    derivative_variable = name >> '=' > expression;

    derivative_at_point = lit("derivative") >> '(' >> symbolic_arg >> ',' >> '[' >> derivative_variable % ',' >> ']' >> ')';

    evaluate_at_point = lit("evaluate") >> '(' >> symbolic_arg >> ',' >> '[' >> derivative_variable % ',' >> ']' >> ')';

    ExpressionNode<yutovo_calculator::Symbolic<Real>> zero_limit_direction;
    NumberNode<yutovo_calculator::Symbolic<Real>> zero_direction_node;
    zero_direction_node.number = U"0";
    zero_limit_direction.first = zero_direction_node;
    //a single limit variable without brackets: the positional form limit(f, x, 0) and the equation form limit(f, x=0)
    limit_variable = name >> omit[char_(U'=') | char_(U',')] > expression;

    limit_at_point = lit("limit") >> '(' >> symbolic_arg >> ',' >> (('[' >> derivative_variable % ',' >> ']') | limit_variable) >>
        ((',' > expression) | attr(zero_limit_direction)) >> ')';

    no_fences_function_call = (identifier >> ':' >> *(expression >> omit[',']) >> function_param);

    function_param = number | identifier | '(' > expression > ')';

    compare = '(' >> expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression >> ')';

    loop = "loop(" > variable > ',' > compare > ',' > variable > ',' > variable > ',' > variable > ')';

    array = hold['(' >> -(expression % ',') >> ')'];

    variable = identifier >> ('=' > expression);

    //for(counter=init, condition, counter=increment, (statement, ...))
    for_loop = "for(" > variable > ',' > for_condition > ',' > variable > ',' > '(' > (block_statement % ',') > ')' > ')';

    for_condition = hold[compare] | (expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression);

    block_statement = variable | loop_function | expression;

    loop_function = identifier >> '(' >> argument_list >> ')' >> ('=' > expression);

    argument_list = -(identifier % ',');

    //if(condition, (statement, ...), (statement, ...))
    if_expression = "if(" > for_condition > ',' > '(' > (block_statement % ',') > ')' > ',' > '(' > (block_statement % ',') > ')' > ')';

    //annotate the items with the expression's position
    on_success(unary,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(addition,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiplication,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiply,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(function_call,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(derivative_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(evaluate_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(limit_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(no_fences_function_call,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(identifier,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(mixed_division,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_string_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_div_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_fraction_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(compare,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(loop,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(for_loop,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(if_expression,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(variable,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(addition,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiplication,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiply,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(function_call,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(no_fences_function_call,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(identifier,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(mixed_division,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_string_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_div_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_fraction_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(compare,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(loop,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(for_loop,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(if_expression,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(variable,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Real>>>(Annotation<yutovo_calculator::Symbolic<Real>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));

    on_error<fail>(expression,
        boost::phoenix::function<ErrorHandler<SyntaxException>>(ErrorHandler<SyntaxException>(id, expr.begin(), expr.end(), SyntaxError))(_3));

    // BOOST_SPIRIT_DEBUG_NODE(expression);
    // BOOST_SPIRIT_DEBUG_NODE(addition);
    // BOOST_SPIRIT_DEBUG_NODE(multiplication);
    // BOOST_SPIRIT_DEBUG_NODE(mixed_division);
    // BOOST_SPIRIT_DEBUG_NODE(number);
    // BOOST_SPIRIT_DEBUG_NODE(function_call);
    // BOOST_SPIRIT_DEBUG_NODE(identifier);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_mul);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_div_mul);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_function_mul);
    // BOOST_SPIRIT_DEBUG_NODE(compare);
    // BOOST_SPIRIT_DEBUG_NODE(loop);
    // BOOST_SPIRIT_DEBUG_NODE(variable);
}

template<>
Expression<Symbolic<Rational>>::Expression(LogicalId id, std::u32string& expr, Solver<Symbolic<Rational>>* _solver) :
    Expression::base_type(expression),
    solver(_solver)
{
    using unicode::char_;
    using boost::spirit::qi::raw;
    using boost::spirit::qi::lexeme;
    using unicode::alnum;
    using unicode::alpha;
    using boost::spirit::qi::omit;
    using boost::spirit::qi::no_case;
    using boost::spirit::qi::lit;
    using boost::spirit::qi::hold;
    using boost::spirit::qi::attr;
    using boost::spirit::qi::eps;
    using boost::spirit::qi::on_error;
    using boost::spirit::qi::fail;
    using boost::phoenix::function;
    using boost::phoenix::bind;
    using boost::phoenix::ref;
    using namespace boost::phoenix::arg_names;
    qi::_1_type _1;
    qi::_3_type _3;

    recursion_guard = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)];

    expression = addition.alias();

    addition = multiplication >> *((char_(U'+') > multiplication) | (char_(U'-') > multiplication));

    multiplication = unary >> *(multiply);

    multiply = char_('*') > unary | char_('/') > unary | char_('%') >> unary;

    unary = recursion_guard >> (hold[derivative_at_point] | hold[evaluate_at_point] | hold[limit_at_point] | loop | 
        for_loop | if_expression | compare | implicit_function_mul | implicit_post_function_mul | postfix_operation | implicit_div_mul | 
        implicit_string_mul | implicit_fraction_mul | mixed_division | implicit_mul | number | function_call | 
        no_fences_function_call | identifier | unary_operation | module | array | '(' > expression > ')');

    on_success(unary, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    number = exp_number | digits_number;

    digits_number = (+char_(U'0', U'9') >> -(char_(U'.') >> *char_(U'0', U'9'))) | (char_(U'.') >> +char_(U'0', U'9'));

    integer_number_str = +char_(U'0', U'9');

    integer_number = integer_number_str;

    mixed_division = integer_number >> '(' >> integer_number >> '/' >> integer_number > ')';

    implicit_fraction_mul = '(' >> number >> '/' >> number >> ')' >> identifier;

    real_number = digits_number;

    exp_number = digits_number >> raw[lexeme[no_case[char_(U'E')] >> (char_(U'+') | char_(U'-'))]] > +(char_(U'0', U'9'));

    identifier = (name | raw[lexeme[char_(U'∞')]]) >> -('{' > (integer_number_str | name) > '}');

    implicit_div_mul = '(' >> expression >> ')' >> '/' >> '(' >> expression >> ')' >> identifier;

    implicit_string_mul = (number >> identifier);

    implicit_mul = real_number >> '(' >> expression > ')';

    implicit_function_mul = digits_number >> function_call;

    implicit_post_function_mul = function_call >> identifier;

    name = raw[lexeme[(alpha | char_(U'_')) >> *(alnum | char_(U'_'))]];

    unary_operation = (char_(U'+') > unary) | (char_(U'-') > unary);

    module = '|' >> expression > '|';

    //the parenthesized base backtracks softly: a round matrix literal must reach the array rule standing later in unary
    postfix_operation = (identifier >> char_(U'!')) | ((number | '(' >> expression >> ')') >> char_(U'!'));

    function_call = identifier >> '(' >> -(expression % ',') > ')';

    symbolic_body = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)] >> +( (char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U'(') - unicode::char_(U')')) );

    on_success(symbolic_body, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    symbolic_arg = raw[ +( (char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U',') - unicode::char_(U'(') - unicode::char_(U')')) ) ];

    derivative_variable = name >> '=' > expression;

    derivative_at_point = lit("derivative") >> '(' >> symbolic_arg >> ',' >> '[' >> derivative_variable % ',' >> ']' >> ')';

    evaluate_at_point = lit("evaluate") >> '(' >> symbolic_arg >> ',' >> '[' >> derivative_variable % ',' >> ']' >> ')';

    ExpressionNode<yutovo_calculator::Symbolic<Rational>> zero_limit_direction;
    NumberNode<yutovo_calculator::Symbolic<Rational>> zero_direction_node;
    zero_direction_node.number = U"0";
    zero_limit_direction.first = zero_direction_node;
    //a single limit variable without brackets: the positional form limit(f, x, 0) and the equation form limit(f, x=0)
    limit_variable = name >> omit[char_(U'=') | char_(U',')] > expression;

    limit_at_point = lit("limit") >> '(' >> symbolic_arg >> ',' >> (('[' >> derivative_variable % ',' >> ']') | limit_variable) >>
        ((',' > expression) | attr(zero_limit_direction)) >> ')';

    no_fences_function_call = (identifier >> ':' >> *(expression >> omit[',']) >> function_param);

    function_param = number | identifier | '(' > expression > ')';

    compare = '(' >> expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression >> ')';

    loop = "loop(" > variable > ',' > compare > ',' > variable > ',' > variable > ',' > variable > ')';

    array = hold['(' >> -(expression % ',') >> ')'];

    variable = identifier >> ('=' > expression);

    //for(counter=init, condition, counter=increment, (statement, ...))
    for_loop = "for(" > variable > ',' > for_condition > ',' > variable > ',' > '(' > (block_statement % ',') > ')' > ')';

    for_condition = hold[compare] | (expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression);

    block_statement = variable | loop_function | expression;

    loop_function = identifier >> '(' >> argument_list >> ')' >> ('=' > expression);

    argument_list = -(identifier % ',');

    //if(condition, (statement, ...), (statement, ...))
    if_expression = "if(" > for_condition > ',' > '(' > (block_statement % ',') > ')' > ',' > '(' > (block_statement % ',') > ')' > ')';

    //annotate the items with the expression's position
    on_success(unary,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(addition,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiplication,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiply,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(function_call,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(derivative_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(evaluate_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(limit_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(no_fences_function_call,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(identifier,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(mixed_division,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_string_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_div_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_fraction_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(compare,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(loop,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(for_loop,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(if_expression,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(variable,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Rational>>>(Annotation<yutovo_calculator::Symbolic<Rational>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));

    on_error<fail>(expression,
        boost::phoenix::function<ErrorHandler<SyntaxException>>(ErrorHandler<SyntaxException>(id, expr.begin(), expr.end(), SyntaxError))(_3));

    // BOOST_SPIRIT_DEBUG_NODE(expression);
    // BOOST_SPIRIT_DEBUG_NODE(addition);
    // BOOST_SPIRIT_DEBUG_NODE(multiplication);
    // BOOST_SPIRIT_DEBUG_NODE(mixed_division);
    // BOOST_SPIRIT_DEBUG_NODE(number);
    // BOOST_SPIRIT_DEBUG_NODE(function_call);
    // BOOST_SPIRIT_DEBUG_NODE(identifier);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_mul);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_div_mul);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_function_mul);
    // BOOST_SPIRIT_DEBUG_NODE(compare);
    // BOOST_SPIRIT_DEBUG_NODE(loop);
    // BOOST_SPIRIT_DEBUG_NODE(variable);
}

template<>
Expression<Symbolic<Complex>>::Expression(LogicalId id, std::u32string& expr, Solver<Symbolic<Complex>>* _solver) :
    Expression::base_type(expression),
    solver(_solver)
{
    using unicode::char_;
    using boost::spirit::qi::raw;
    using boost::spirit::qi::lexeme;
    using unicode::alnum;
    using unicode::alpha;
    using boost::spirit::qi::omit;
    using boost::spirit::qi::no_case;
    using boost::spirit::qi::lit;
    using boost::spirit::qi::hold;
    using boost::spirit::qi::attr;
    using boost::spirit::qi::eps;
    using boost::spirit::qi::on_error;
    using boost::spirit::qi::fail;
    using boost::phoenix::function;
    using boost::phoenix::bind;
    using boost::phoenix::ref;
    using namespace boost::phoenix::arg_names;
    qi::_1_type _1;
    qi::_3_type _3;

    recursion_guard = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)];

    expression = addition.alias();

    addition = multiplication >> *((char_(U'+') > multiplication) | (char_(U'-') > multiplication));

    multiplication = unary >> *(multiply);

    multiply = char_('*') > unary | char_('/') > unary | char_('%') >> unary;

    unary = recursion_guard >> (hold[derivative_at_point] | hold[evaluate_at_point] | hold[limit_at_point] | loop | 
        for_loop | if_expression | compare | implicit_function_mul | implicit_post_function_mul | postfix_operation | implicit_div_mul | 
        implicit_string_mul | implicit_fraction_mul | mixed_division | implicit_mul | number | function_call | 
        no_fences_function_call | identifier | unary_operation | module | array | '(' > expression > ')');

    on_success(unary, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    number = exp_number | digits_number;

    digits_number = (+char_(U'0', U'9') >> -(char_(U'.') >> *char_(U'0', U'9'))) | (char_(U'.') >> +char_(U'0', U'9'));

    integer_number_str = +char_(U'0', U'9');

    integer_number = integer_number_str;

    mixed_division = integer_number >> '(' >> integer_number >> '/' >> integer_number > ')';

    implicit_fraction_mul = '(' >> number >> '/' >> number >> ')' >> identifier;

    real_number = digits_number;

    exp_number = digits_number >> raw[lexeme[no_case[char_(U'E')] >> (char_(U'+') | char_(U'-'))]] > +(char_(U'0', U'9'));

    identifier = (name | raw[lexeme[char_(U'∞')]]) >> -('{' > (integer_number_str | name) > '}');

    implicit_div_mul = '(' >> expression >> ')' >> '/' >> '(' >> expression >> ')' >> identifier;

    implicit_string_mul = (number >> identifier);

    implicit_mul = real_number >> '(' >> expression > ')';

    implicit_function_mul = digits_number >> function_call;

    implicit_post_function_mul = function_call >> identifier;

    name = raw[lexeme[(alpha | char_(U'_')) >> *(alnum | char_(U'_'))]];

    unary_operation = (char_(U'+') > unary) | (char_(U'-') > unary);

    module = '|' >> expression > '|';

    //the parenthesized base backtracks softly: a round matrix literal must reach the array rule standing later in unary
    postfix_operation = (identifier >> char_(U'!')) | ((number | '(' >> expression >> ')') >> char_(U'!'));

    function_call = identifier >> '(' >> -(expression % ',') > ')';

    symbolic_body = eps[bind(&EnterRecursionDepth, ref(recursion_depth), qi::_pass)] >> +( (char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U'(') - unicode::char_(U')')) );

    on_success(symbolic_body, bind(&LeaveRecursionDepth, ref(recursion_depth)));

    symbolic_arg = raw[ +( (char_(U'(') >> *symbolic_body >> char_(U')')) |
        (unicode::char_ - unicode::char_(U',') - unicode::char_(U'(') - unicode::char_(U')')) ) ];

    derivative_variable = name >> '=' > expression;

    derivative_at_point = lit("derivative") >> '(' >> symbolic_arg >> ',' >> '[' >> derivative_variable % ',' >> ']' >> ')';

    evaluate_at_point = lit("evaluate") >> '(' >> symbolic_arg >> ',' >> '[' >> derivative_variable % ',' >> ']' >> ')';

    ExpressionNode<yutovo_calculator::Symbolic<Complex>> zero_limit_direction;
    NumberNode<yutovo_calculator::Symbolic<Complex>> zero_direction_node;
    zero_direction_node.number = U"0";
    zero_limit_direction.first = zero_direction_node;
    //a single limit variable without brackets: the positional form limit(f, x, 0) and the equation form limit(f, x=0)
    limit_variable = name >> omit[char_(U'=') | char_(U',')] > expression;

    limit_at_point = lit("limit") >> '(' >> symbolic_arg >> ',' >> (('[' >> derivative_variable % ',' >> ']') | limit_variable) >>
        ((',' > expression) | attr(zero_limit_direction)) >> ')';

    no_fences_function_call = (identifier >> ':' >> *(expression >> omit[',']) >> function_param);

    function_param = number | identifier | '(' > expression > ')';

    compare = '(' >> expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression >> ')';

    loop = "loop(" > variable > ',' > compare > ',' > variable > ',' > variable > ',' > variable > ')';

    array = hold['(' >> -(expression % ',') >> ')'];

    variable = identifier >> ('=' > expression);

    //for(counter=init, condition, counter=increment, (statement, ...))
    for_loop = "for(" > variable > ',' > for_condition > ',' > variable > ',' > '(' > (block_statement % ',') > ')' > ')';

    for_condition = hold[compare] | (expression >> (raw[lexeme["<>"]] | raw[lexeme["=="]] | raw[lexeme["<="]] | raw[lexeme[">="]] |
        raw[lexeme["<"]] | raw[lexeme[">"]]) >> expression);

    block_statement = variable | loop_function | expression;

    loop_function = identifier >> '(' >> argument_list >> ')' >> ('=' > expression);

    argument_list = -(identifier % ',');

    //if(condition, (statement, ...), (statement, ...))
    if_expression = "if(" > for_condition > ',' > '(' > (block_statement % ',') > ')' > ',' > '(' > (block_statement % ',') > ')' > ')';

    //annotate the items with the expression's position
    on_success(unary,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(addition,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiplication,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(multiply,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(function_call,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(derivative_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(evaluate_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(limit_at_point,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(no_fences_function_call,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(identifier,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(mixed_division,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_string_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_div_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(implicit_fraction_mul,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(compare,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(loop,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(for_loop,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(if_expression,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));
    on_success(variable,
        boost::phoenix::function<Annotation<yutovo_calculator::Symbolic<Complex>>>(Annotation<yutovo_calculator::Symbolic<Complex>>(expr.begin(), expr.end(), id,
        &solver->parser_context))(qi::_val, _1));

    on_error<fail>(expression,
        boost::phoenix::function<ErrorHandler<SyntaxException>>(ErrorHandler<SyntaxException>(id, expr.begin(), expr.end(), SyntaxError))(_3));

    // BOOST_SPIRIT_DEBUG_NODE(expression);
    // BOOST_SPIRIT_DEBUG_NODE(addition);
    // BOOST_SPIRIT_DEBUG_NODE(multiplication);
    // BOOST_SPIRIT_DEBUG_NODE(mixed_division);
    // BOOST_SPIRIT_DEBUG_NODE(number);
    // BOOST_SPIRIT_DEBUG_NODE(function_call);
    // BOOST_SPIRIT_DEBUG_NODE(identifier);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_mul);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_div_mul);
    // BOOST_SPIRIT_DEBUG_NODE(implicit_function_mul);
    // BOOST_SPIRIT_DEBUG_NODE(compare);
    // BOOST_SPIRIT_DEBUG_NODE(loop);
    // BOOST_SPIRIT_DEBUG_NODE(variable);
}

template<typename Number>
void Expression<Number>::EnterRecursionDepth(int& depth, bool& pass)
{
    pass = ++depth <= max_recursion_depth;
}

template<typename Number>
void Expression<Number>::LeaveRecursionDepth(int& depth)
{
    --depth;
}

};
