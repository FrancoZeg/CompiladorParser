#ifndef TOKEN_H
#define TOKEN_H

#include <string>
using namespace std;

struct Token {
    string type;   // token name (id, num, asign, etc.)
    string lexeme; // original text
    int line;      // line number
};

#endif
