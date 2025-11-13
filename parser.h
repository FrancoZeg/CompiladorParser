#ifndef PARSER_H
#define PARSER_H

#include <vector>
#include <set>
#include <map>
#include <string>
#include "lr_table.h"
#include"token.h"

namespace Parser {

    using namespace Grammar;

    // ACTION and GOTO structures use the same representation as en tu código original:
    // ACTION[state][terminal] = "shift n" | "reduce pindex" | "accept"
    // GOTO[state][nonterminal] = "<stateindex as string>"
    using ActionTable = std::map<int, std::map<std::string, std::string>>;
    using GotoTable = std::map<int, std::map<std::string, std::string>>;

    // Construye la tabla LR(1) (llena ACTION y GOTO)
    void buildLR1Table(const std::vector<Production>& G, const std::set<std::string>& terminalNames,
        ActionTable& ACTION, GotoTable& GOTO);

    // Ejecuta el parser: recibe la lista de tipos de token (ej. {"id","asign","num",...,"$"})
    // y las tablas ACTION/GOTO devueltas por buildLR1Table. Imprime "SI" o "NO" (igual que antes).
    void parseInput(const vector<Token>& tokens,
        const vector<string>& inputTokenTypes,
        const vector<Production>& G,
        const ActionTable& ACTION,
        const GotoTable& GOTO);

} // namespace Parser

#endif // PARSER_H
