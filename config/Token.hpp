#ifndef TOKEN_HPP
#define TOKEN_HPP

#include <iostream>
#include <string>

enum TokenType
{
    TOKEN_WORD,
    TOKEN_LBRACE,
    TOKEN_RBRACE,
    TOKEN_SEMICOLON,
    TOKEN_NONE
};

class Token
{
    private:
        TokenType type;
        std::string value;
    
    public:
        Token(TokenType type, std::string value);
        ~Token();
        std::string getToken_val() const;
        TokenType getType_val() const;

        void setToken(TokenType type, std::string value);
};

#endif
