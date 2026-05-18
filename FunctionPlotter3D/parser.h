#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <vector>
#include <map>

class Parser
{
public:
    Parser(const std::string& expr);
    ~Parser();

    bool parse(std::string& errorMsg);
    double evaluate(double x, double y, std::string& errorMsg);

private:
    enum TokenType {
        TOK_NUMBER, TOK_VARIABLE_X, TOK_VARIABLE_Y,
        TOK_PLUS, TOK_MINUS, TOK_MUL, TOK_DIV, TOK_POW,
        TOK_LPAREN, TOK_RPAREN,
        TOK_FUNCTION,
        TOK_END, TOK_INVALID
    };

    struct Token {
        TokenType type;
        double value;
        std::string name;
        int funcId;
    };

    enum FunctionId {
        FUNC_SIN, FUNC_COS, FUNC_TAN, FUNC_CTN,
        FUNC_ASIN, FUNC_ACOS, FUNC_ATAN,
        FUNC_SINH, FUNC_COSH, FUNC_TANH,
        FUNC_LN, FUNC_LOG10,
        FUNC_SQRT, FUNC_ROOT,
        FUNC_EXP, FUNC_POW
    };

    std::string m_expr;
    size_t m_pos;
    Token m_current;
    std::vector<Token> m_tokens;
    std::map<std::string, int> m_funcMap;

    void nextToken();
    void skipWhitespace();
    bool isDigit(char c) const;
    bool isAlpha(char c) const;
    void parseNumber();
    void parseIdentifier();

    bool parseExpression(std::string& err);
    bool parseTerm(std::string& err);
    bool parseFactor(std::string& err);
    bool parsePrimary(std::string& err);

    bool checkParentheses(std::string& err);
    bool checkOperators(std::string& err);
};

#endif // PARSER_H
