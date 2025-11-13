#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <algorithm>
#include <cctype>
#include"token.h"
#include "lr_table.h"
#include "parser.h"

using namespace std;
using namespace Grammar;
using namespace Parser;

// -------------------- Token / Lexer --------------------

vector<Token> tokens;
vector<Token> lexErrors;

char peek_char(int pos, const vector<char>& v) {
    if (pos + 1 < (int)v.size()) return v[pos + 1];
    return '\0';
}
void adv(int& pos) { pos++; }

bool is_ident_start(char c) { return isalpha((unsigned char)c) || c == '_'; }
bool is_ident_part(char c) { return isalnum((unsigned char)c) || c == '_'; }

void get_token(const vector<char>& v, int& i, int& line) {
    while (i < (int)v.size()) {
        char c = v[i];
        if (c == ' ' || c == '\t') { adv(i); continue; }
        if (c == '\n') { line++; adv(i); continue; }

        // Two-char tokens first
        if (c == '>' && peek_char(i, v) == '=') { tokens.push_back({ "mayeq", ">=", line }); adv(i); adv(i); return; }
        if (c == '<' && peek_char(i, v) == '=') { tokens.push_back({ "meneq", "<=", line }); adv(i); adv(i); return; }
        if (c == '!' && peek_char(i, v) == '=') { tokens.push_back({ "neq", "!=", line }); adv(i); adv(i); return; }
        if (c == '=' && peek_char(i, v) == '=') { tokens.push_back({ "eq", "==", line }); adv(i); adv(i); return; }

        // Single-char tokens
        if (c == '>') { tokens.push_back({ "mayor", ">", line }); adv(i); return; }
        if (c == '<') { tokens.push_back({ "menor", "<", line }); adv(i); return; }
        if (c == '=') { tokens.push_back({ "asign", "=", line }); adv(i); return; }
        if (c == '+') { tokens.push_back({ "sum", "+", line }); adv(i); return; }
        if (c == '-') { tokens.push_back({ "res", "-", line }); adv(i); return; }
        if (c == '*') { tokens.push_back({ "mul", "*", line }); adv(i); return; }
        if (c == ',') { tokens.push_back({ "coma", ",", line }); adv(i); return; }
        if (c == ';') { tokens.push_back({ "endT", ";", line }); adv(i); return; }
        if (c == '(') { tokens.push_back({ "lpar", "(", line }); adv(i); return; }
        if (c == ')') { tokens.push_back({ "rpar", ")", line }); adv(i); return; }
        if (c == '{') { tokens.push_back({ "lbra", "{", line }); adv(i); return; }
        if (c == '}') { tokens.push_back({ "rbra", "}", line }); adv(i); return; }
        if (c == '[') { tokens.push_back({ "lcor", "[", line }); adv(i); return; }
        if (c == ']') { tokens.push_back({ "rcor", "]", line }); adv(i); return; }
        if (c == '"') {
            int startLine = line;
            string val; adv(i);
            while (i < (int)v.size() && v[i] != '"') {
                if (v[i] == '\n') line++;
                val.push_back(v[i]);
                adv(i);
            }
            if (i >= (int)v.size() || v[i] != '"') {
                lexErrors.push_back({ "error", "unclosed string", startLine });
                return;
            }
            else {
                adv(i); // consume closing "
                tokens.push_back({ "str", val, startLine });
                return;
            }
        }

        // numeric literal (integer)
        if (isdigit((unsigned char)c)) {
            string num; num.push_back(c); adv(i);
            while (i < (int)v.size() && isdigit((unsigned char)v[i])) { num.push_back(v[i]); adv(i); }
            tokens.push_back({ "num", num, line });
            return;
        }

        // identifier, keyword or $ types ($n, $s, $b)
        if (is_ident_start(c) || c == '$') {
            if (c == '$') {
                char p = peek_char(i, v);
                if (p == 'n') { tokens.push_back({ "entero", "$n", line }); adv(i); adv(i); return; }
                if (p == 's') { tokens.push_back({ "strin", "$s", line }); adv(i); adv(i); return; }
                if (p == 'b') { tokens.push_back({ "booleanT", "$b", line }); adv(i); adv(i); return; }
                // unknown $ sequence
                lexErrors.push_back({ "error", string(1,c), line });
                adv(i); return;
            }

            string id; id.push_back(c); adv(i);
            while (i < (int)v.size() && is_ident_part(v[i])) { id.push_back(v[i]); adv(i); }

            // map keyword lexemes to token types expected by grammar
            if (id == "define") tokens.push_back({ "define", id, line });
            else if (id == "when") tokens.push_back({ "when", id, line });
            else if (id == "but") tokens.push_back({ "but", id, line });
            else if (id == "for") tokens.push_back({ "forT", id, line });
            else if (id == "true") tokens.push_back({ "trueT", id, line });
            else if (id == "false") tokens.push_back({ "falseT", id, line });
            else if (id == "entero") tokens.push_back({ "entero", id, line });
            else if (id == "boolean") tokens.push_back({ "booleanT", id, line });
            else if (id == "string") tokens.push_back({ "strin", id, line });
            else tokens.push_back({ "id", id, line });
            return;
        }

        // otherwise lex error for unknown char
        lexErrors.push_back({ "error", string(1,c), line });
        adv(i);
        return;
    }
}

// -------------------- MAIN --------------------
int main() {
    // --- read source file code.txt ---
    ifstream ifs("code.txt");
    if (!ifs) {
        cerr << "No se pudo abrir code.txt\n";
        cout << "NO\n";
        return 0;
    }
    vector<char> buff;
    char ch;
    while (ifs.get(ch)) buff.push_back(ch);

    // --- lexer: produce tokens (usa tu get_token en bucle) ---
    int line = 1;
    for (int i = 0; i < (int)buff.size(); ) {
        int before = i;
        get_token(buff, i, line);
        if (i == before) { // en caso no haya consumido nada (no debería pasar)
            i++;
        }
    }
    if (!lexErrors.empty()) {
        for (auto& e : lexErrors) {
            cout << "Error " << e.line << ": token inválido → '" << e.lexeme << "'\n";
        }
    }
    // push end marker (NO creas un token EOF explícito; el parser espera '$' final en tokens)
    tokens.push_back({ "$", "$", line });

    // --- Construir gramática (usando el header) ---
    vector<Production> G;
    set<string> terminalNames;
    Grammar::initGrammar(G, terminalNames);

    // --- Construir tabla LR(1) ---
    ActionTable ACTION;
    GotoTable GOTO;
    Parser::buildLR1Table(G, terminalNames, ACTION, GOTO);

    // --- Convert tokens a lista de tipos (string) ---
    vector<string> input;
    for (size_t i = 0;i < tokens.size();++i) input.push_back(tokens[i].type);

    // --- Parsing ---
    Parser::parseInput(tokens, input, G, ACTION, GOTO);

    return 0;
}