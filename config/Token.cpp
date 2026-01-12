#include "Token.hpp"

Token::Token(TokenType type_, std::string value_) : type(type_), value(value_) {}
Token::~Token() {}

std::string Token::getToken_val() const { return this->value; }
TokenType Token::getType_val() const { return this->type; }

void Token::setToken(TokenType type, std::string value)
{
    this->type = type;
    this->value = value;
}