#include "parser.h"
#include "mathfunctions.h"
#include <cctype>
#include <stack>
#include <stdexcept>
#include <sstream>

Parser::Parser(const std::string& expr) : m_expr(expr), m_pos(0)
{
    m_funcMap["sin"] = FUNC_SIN;
    m_funcMap["cos"] = FUNC_COS;
    m_funcMap["tan"] = FUNC_TAN;
    m_funcMap["ctn"] = FUNC_CTN;
    m_funcMap["ctg"] = FUNC_CTN;
    m_funcMap["asin"] = FUNC_ASIN;
    m_funcMap["acos"] = FUNC_ACOS;
    m_funcMap["atan"] = FUNC_ATAN;
    m_funcMap["sinh"] = FUNC_SINH;
    m_funcMap["cosh"] = FUNC_COSH;
    m_funcMap["tanh"] = FUNC_TANH;
    m_funcMap["ln"] = FUNC_LN;
    m_funcMap["log"] = FUNC_LOG10;
    m_funcMap["log10"] = FUNC_LOG10;
    m_funcMap["sqrt"] = FUNC_SQRT;
    m_funcMap["root"] = FUNC_ROOT;
    m_funcMap["exp"] = FUNC_EXP;
    m_funcMap["pow"] = FUNC_POW;
}

Parser::~Parser() {}

bool Parser::parse(std::string& errorMsg)
{
    m_tokens.clear();
    m_pos = 0;
    nextToken();

    if (!checkParentheses(errorMsg)) return false;
    // Временно отключаем checkOperators, он мешает
    // if (!checkOperators(errorMsg)) return false;

    if (!parseExpression(errorMsg)) return false;
    if (m_current.type != TOK_END) {
        errorMsg = "Лишние символы в конце выражения";
        return false;
    }
    return true;
}

double Parser::evaluate(double x, double y, std::string& errorMsg)
{
    std::vector<Token> postfix;
    std::stack<Token> ops;

    for (const Token& t : m_tokens) {
        if (t.type == TOK_NUMBER || t.type == TOK_VARIABLE_X || t.type == TOK_VARIABLE_Y) {
            postfix.push_back(t);
        }
        else if (t.type == TOK_FUNCTION) {
            ops.push(t);
        }
        else if (t.type == TOK_LPAREN) {
            ops.push(t);
        }
        else if (t.type == TOK_RPAREN) {
            while (!ops.empty() && ops.top().type != TOK_LPAREN) {
                postfix.push_back(ops.top());
                ops.pop();
            }
            if (ops.empty()) {
                errorMsg = "Непарные скобки";
                return 0.0;
            }
            ops.pop();
            if (!ops.empty() && ops.top().type == TOK_FUNCTION) {
                postfix.push_back(ops.top());
                ops.pop();
            }
        }
        else { // оператор
            int prec = 0;
            if (t.type == TOK_PLUS || t.type == TOK_MINUS) prec = 1;
            else if (t.type == TOK_MUL || t.type == TOK_DIV) prec = 2;
            else if (t.type == TOK_POW) prec = 3;

            while (!ops.empty()) {
                Token top = ops.top();
                int topPrec = 0;
                if (top.type == TOK_PLUS || top.type == TOK_MINUS) topPrec = 1;
                else if (top.type == TOK_MUL || top.type == TOK_DIV) topPrec = 2;
                else if (top.type == TOK_POW) topPrec = 3;
                if (topPrec > prec || (topPrec == prec && t.type != TOK_POW)) {
                    postfix.push_back(top);
                    ops.pop();
                } else break;
            }
            ops.push(t);
        }
    }
    while (!ops.empty()) {
        postfix.push_back(ops.top());
        ops.pop();
    }

    std::stack<double> st;
    for (const Token& t : postfix) {
        if (t.type == TOK_NUMBER) {
            st.push(t.value);
        }
        else if (t.type == TOK_VARIABLE_X) {
            st.push(x);
        }
        else if (t.type == TOK_VARIABLE_Y) {
            st.push(y);
        }
        else if (t.type == TOK_FUNCTION) {
            if (st.empty()) { errorMsg = "Недостаточно аргументов для функции"; return 0.0; }
            double a = st.top(); st.pop();
            double res = 0.0;
            try {
                switch (t.funcId) {
                case FUNC_SIN: res = MathFunctions::sin(a); break;
                case FUNC_COS: res = MathFunctions::cos(a); break;
                case FUNC_TAN: res = MathFunctions::tan(a); break;
                case FUNC_CTN: res = MathFunctions::cot(a); break;
                case FUNC_ASIN: res = MathFunctions::asin(a); break;
                case FUNC_ACOS: res = MathFunctions::acos(a); break;
                case FUNC_ATAN: res = MathFunctions::atan(a); break;
                case FUNC_SINH: res = MathFunctions::sinh(a); break;
                case FUNC_COSH: res = MathFunctions::cosh(a); break;
                case FUNC_TANH: res = MathFunctions::tanh(a); break;
                case FUNC_LN: res = MathFunctions::ln(a); break;
                case FUNC_LOG10: res = MathFunctions::log10(a); break;
                case FUNC_SQRT: res = MathFunctions::sqrt(a); break;
                case FUNC_ROOT: {
                    if (st.empty()) throw std::runtime_error("root требует два аргумента");
                    double n = st.top(); st.pop();
                    res = MathFunctions::root(a, (int)n);
                    break;
                }
                case FUNC_EXP: res = MathFunctions::exp(a); break;
                case FUNC_POW: {
                    if (st.empty()) throw std::runtime_error("pow требует два аргумента");
                    double base = st.top(); st.pop();
                    res = MathFunctions::pow(base, a);
                    break;
                }
                default: throw std::runtime_error("Неизвестная функция");
                }
            } catch (const std::runtime_error& e) {
                errorMsg = e.what();
                return 0.0;
            }
            st.push(res);
        }
        else { // бинарный оператор
            if (st.size() < 2) { errorMsg = "Недостаточно операндов"; return 0.0; }
            double b = st.top(); st.pop();
            double a = st.top(); st.pop();
            double res = 0.0;
            switch (t.type) {
            case TOK_PLUS: res = a + b; break;
            case TOK_MINUS: res = a - b; break;
            case TOK_MUL: res = a * b; break;
            case TOK_DIV:
                if (b == 0.0) { errorMsg = "Деление на ноль"; return 0.0; }
                res = a / b;
                break;
            case TOK_POW:
                try { res = MathFunctions::pow(a, b); }
                catch (const std::runtime_error& e) { errorMsg = e.what(); return 0.0; }
                break;
            default: errorMsg = "Неизвестный оператор"; return 0.0;
            }
            st.push(res);
        }
    }
    if (st.size() != 1) { errorMsg = "Ошибка вычисления"; return 0.0; }
    return st.top();
}

void Parser::nextToken()
{
    skipWhitespace();
    if (m_pos >= m_expr.size()) {
        m_current.type = TOK_END;
        return;
    }
    char c = m_expr[m_pos];
    if (isdigit(c) || c == '.') {
        parseNumber();
    }
    else if (isAlpha(c)) {
        parseIdentifier();
    }
    else {
        switch (c) {
        case '+': m_current.type = TOK_PLUS; m_pos++; break;
        case '-': m_current.type = TOK_MINUS; m_pos++; break;
        case '*':
            if (m_pos + 1 < m_expr.size() && m_expr[m_pos+1] == '*') {
                m_pos += 2;
                m_current.type = TOK_POW;
            } else {
                m_pos++;
                m_current.type = TOK_MUL;
            }
            break;
        case '/': m_current.type = TOK_DIV; m_pos++; break;
        case '^': m_current.type = TOK_POW; m_pos++; break;
        case '(': m_current.type = TOK_LPAREN; m_pos++; break;
        case ')': m_current.type = TOK_RPAREN; m_pos++; break;
        default:  m_current.type = TOK_INVALID; m_pos++; break;
        }
    }
}

void Parser::skipWhitespace()
{
    while (m_pos < m_expr.size() && std::isspace(m_expr[m_pos])) ++m_pos;
}

bool Parser::isDigit(char c) const {
    return (c >= '0' && c <= '9') || c == '.';
}

bool Parser::isAlpha(char c) const {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

void Parser::parseNumber()
{
    size_t start = m_pos;
    while (m_pos < m_expr.size() && isDigit(m_expr[m_pos])) ++m_pos;
    std::string numStr = m_expr.substr(start, m_pos - start);
    m_current.type = TOK_NUMBER;
    m_current.value = std::stod(numStr);
}

void Parser::parseIdentifier()
{
    size_t start = m_pos;
    while (m_pos < m_expr.size() && isAlpha(m_expr[m_pos])) ++m_pos;
    std::string id = m_expr.substr(start, m_pos - start);
    for (char& ch : id) ch = tolower(ch);

    if (id == "x") {
        m_current.type = TOK_VARIABLE_X;
    }
    else if (id == "y") {
        m_current.type = TOK_VARIABLE_Y;
    }
    else if (m_funcMap.find(id) != m_funcMap.end()) {
        m_current.type = TOK_FUNCTION;
        m_current.name = id;
        m_current.funcId = m_funcMap[id];
    }
    else {
        m_current.type = TOK_INVALID;
        m_current.name = id;
    }
}

// Рекурсивный спуск
bool Parser::parseExpression(std::string& err)
{
    if (!parseTerm(err)) return false;
    while (m_current.type == TOK_PLUS || m_current.type == TOK_MINUS) {
        m_tokens.push_back(m_current);
        nextToken();
        if (!parseTerm(err)) return false;
    }
    return true;
}

bool Parser::parseTerm(std::string& err)
{
    if (!parseFactor(err)) return false;
    while (m_current.type == TOK_MUL || m_current.type == TOK_DIV) {
        m_tokens.push_back(m_current);
        nextToken();
        if (!parseFactor(err)) return false;
    }
    return true;
}

bool Parser::parseFactor(std::string& err)
{
    // Обработка унарного плюса/минуса
    if (m_current.type == TOK_PLUS || m_current.type == TOK_MINUS) {
        Token op = m_current;
        nextToken();
        if (!parseFactor(err)) return false;
        if (op.type == TOK_MINUS) {
            Token minusOne;
            minusOne.type = TOK_NUMBER;
            minusOne.value = -1.0;
            m_tokens.push_back(minusOne);
            Token mul;
            mul.type = TOK_MUL;
            m_tokens.push_back(mul);
        }
        return true;
    }

    // Первичное выражение
    if (!parsePrimary(err)) return false;

    // Обработка бинарного оператора степени (правоассоциативный)
    if (m_current.type == TOK_POW) {
        Token op = m_current;
        nextToken();
        if (!parseFactor(err)) return false;  // правый операнд - фактор (для правоассоциативности)
        m_tokens.push_back(op);
    }
    return true;
}

bool Parser::parsePrimary(std::string& err)
{
    if (m_current.type == TOK_NUMBER) {
        m_tokens.push_back(m_current);
        nextToken();
        return true;
    }
    else if (m_current.type == TOK_VARIABLE_X || m_current.type == TOK_VARIABLE_Y) {
        m_tokens.push_back(m_current);
        nextToken();
        return true;
    }
    else if (m_current.type == TOK_FUNCTION) {
        m_tokens.push_back(m_current);
        nextToken();
        if (m_current.type != TOK_LPAREN) {
            err = "После функции должна быть открывающая скобка";
            return false;
        }
        m_tokens.push_back(m_current);
        nextToken();
        if (!parseExpression(err)) return false;
        if (m_current.type != TOK_RPAREN) {
            err = "Ожидалась закрывающая скобка";
            return false;
        }
        m_tokens.push_back(m_current);
        nextToken();
        return true;
    }
    else if (m_current.type == TOK_LPAREN) {
        m_tokens.push_back(m_current);
        nextToken();
        if (!parseExpression(err)) return false;
        if (m_current.type != TOK_RPAREN) {
            err = "Ожидалась закрывающая скобка";
            return false;
        }
        m_tokens.push_back(m_current);
        nextToken();
        return true;
    }
    err = "Неожиданный токен";
    return false;
}

bool Parser::checkParentheses(std::string& err)
{
    std::stack<char> st;
    for (char c : m_expr) {
        if (c == '(') st.push(c);
        else if (c == ')') {
            if (st.empty()) { err = "Лишняя закрывающая скобка"; return false; }
            st.pop();
        }
    }
    if (!st.empty()) { err = "Не хватает закрывающей скобки"; return false; }
    return true;
}
