#ifndef TOKEN_HPP
#define TOKEN_HPP

#include "../webserv.hpp"

enum TokenType { TOKEN_WORD, TOKEN_LBRACE, TOKEN_RBRACE, TOKEN_SEMICOLON };

class Token
{
private:
    TokenType type;
    std::string value;

public:
    Token(TokenType t, const std::string &v) : type(t), value(v) {}
    TokenType getType_val() const { return type; }
    std::string getToken_val() const { return value; }
};

#endif
