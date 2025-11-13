#ifndef GRAMMAR_TABLE_H
#define GRAMMAR_TABLE_H

#include <string>
#include <vector>
#include <set>

namespace Grammar {

    // -------------------- Tipos básicos --------------------
    struct Symbol {
        bool isTerminal; // true => terminal, false => nonterminal
        std::string name;
        Symbol() : isTerminal(true), name("") {}
        Symbol(bool t, const std::string& n) : isTerminal(t), name(n) {}
        bool operator==(const Symbol& o) const { return isTerminal == o.isTerminal && name == o.name; }
        bool operator<(const Symbol& o) const {
            if (isTerminal != o.isTerminal) return isTerminal < o.isTerminal;
            return name < o.name;
        }
    };

    struct Production {
        std::string left;            // nonterminal name
        std::vector<Symbol> body;    // possibly empty => epsilon
    };

    // helpers for constructing symbols
    inline Symbol T(const std::string& name) { return Symbol(true, name); }
    inline Symbol N(const std::string& name) { return Symbol(false, name); }

    // -------------------- Función que inicializa la gramática ---------
    // Llena 'G' con la gramática aumentada (G[0] será S' -> Program)
    // También llena 'terminalNames' con los nombres de terminales usados por el lexer.
    inline void initGrammar(std::vector<Production>& G, std::set<std::string>& terminalNames) {
        G.clear();
        terminalNames.clear();

        // terminals (los que genera tu lexer)
        terminalNames.insert("mayeq"); terminalNames.insert("mayor"); terminalNames.insert("meneq"); terminalNames.insert("menor");
        terminalNames.insert("eq"); terminalNames.insert("neq");
        terminalNames.insert("sum"); terminalNames.insert("res"); terminalNames.insert("mul");
        terminalNames.insert("num"); terminalNames.insert("str"); terminalNames.insert("trueT"); terminalNames.insert("falseT");
        terminalNames.insert("id"); terminalNames.insert("entero"); terminalNames.insert("booleanT"); terminalNames.insert("strin");
        terminalNames.insert("forT"); terminalNames.insert("define"); terminalNames.insert("when"); terminalNames.insert("but");
        terminalNames.insert("lpar"); terminalNames.insert("rpar"); terminalNames.insert("lbra"); terminalNames.insert("rbra");
        terminalNames.insert("coma"); terminalNames.insert("endT"); terminalNames.insert("lcor"); terminalNames.insert("rcor");
        terminalNames.insert("$"); // end marker

        // construimos la gramática (sin el augmented al final)
        std::vector<Production> grammar;

        auto push = [&](const std::string& L, const std::vector<Symbol>& body) {
            Production p; p.left = L; p.body = body; grammar.push_back(p);
            };

        // Producciones EXACTAS de la gramática del usuario
        push("Program", std::vector<Symbol>{ N("decList") });

        push("decList", std::vector<Symbol>{ N("decl"), N("decList") });
        push("decList", std::vector<Symbol>{}); // epsilon

        push("decl", std::vector<Symbol>{ N("def") });
        push("decl", std::vector<Symbol>{ N("stmt") });

        // def: define ( num , num ) ;
        push("def", std::vector<Symbol>{ T("define"), T("lpar"), T("num"), T("coma"), T("num"), T("rpar"), T("endT") });

        // varDecNoEnd -> Type id iniOp
        push("varDecNoEnd", std::vector<Symbol>{ N("Type"), T("id"), N("iniOp") });

        // stmt productions
        push("stmt", std::vector<Symbol>{ N("varDec") });
        push("stmt", std::vector<Symbol>{ N("assNT"), T("endT") });
        push("stmt", std::vector<Symbol>{ N("Expr"), T("endT") });
        push("stmt", std::vector<Symbol>{ N("ifst") });
        push("stmt", std::vector<Symbol>{ N("forSt") });
        push("stmt", std::vector<Symbol>{ T("endT") });

        // varDec -> Type id iniOp endT
        push("varDec", std::vector<Symbol>{ N("Type"), T("id"), N("iniOp"), T("endT") });

        // iniOp -> asign Expr | epsilon
        push("iniOp", std::vector<Symbol>{ T("asign"), N("Expr") });
        push("iniOp", std::vector<Symbol>{}); // epsilon

        // pos -> [ num , num ]  | [ id , id ]
        push("pos", std::vector<Symbol>{ T("lcor"), T("num"), T("coma"), T("num"), T("rcor") });
        push("pos", std::vector<Symbol>{ T("lcor"), T("id"), T("coma"), T("id"), T("rcor") });

        // assNT -> id asign Expr
        push("assNT", std::vector<Symbol>{ T("id"), T("asign"), N("Expr") });

        // ifst -> when ( Expr ) Block elOp
        push("ifst", std::vector<Symbol>{ T("when"), T("lpar"), N("Expr"), T("rpar"), N("Block"), N("elOp") });

        // elOp -> but Block | epsilon
        push("elOp", std::vector<Symbol>{ T("but"), N("Block") });
        push("elOp", std::vector<Symbol>{}); // epsilon

        // forSt -> forT ( forIn ; forCo ; forUp ) Block
        push("forSt", std::vector<Symbol>{ T("forT"), T("lpar"), N("forIn"), T("endT"), N("forCo"), T("endT"), N("forUp"), T("rpar"), N("Block") });

        // forIn -> assNT | varDecNoEnd | epsilon
        push("forIn", std::vector<Symbol>{ N("assNT") });
        push("forIn", std::vector<Symbol>{ N("varDecNoEnd") });
        push("forIn", std::vector<Symbol>{}); // epsilon

        // forCo -> Expr | epsilon
        push("forCo", std::vector<Symbol>{ N("Expr") });
        push("forCo", std::vector<Symbol>{}); // epsilon

        // forUp -> assNT | Expr | epsilon
        push("forUp", std::vector<Symbol>{ N("assNT") });
        push("forUp", std::vector<Symbol>{ N("Expr") });
        push("forUp", std::vector<Symbol>{}); // epsilon

        // Block -> lbra StmtL rbra
        push("Block", std::vector<Symbol>{ T("lbra"), N("StmtL"), T("rbra") });

        // StmtL -> stmt StmtL | epsilon
        push("StmtL", std::vector<Symbol>{ N("stmt"), N("StmtL") });
        push("StmtL", std::vector<Symbol>{}); // epsilon

        // Type -> entero | booleanT | strin
        push("Type", std::vector<Symbol>{ T("entero") });
        push("Type", std::vector<Symbol>{ T("booleanT") });
        push("Type", std::vector<Symbol>{ T("strin") });

        // Expr -> Term ExprPrime
        push("Expr", std::vector<Symbol>{ N("Term"), N("ExprPrime") });

        // ExprPrime -> relOp Term ExprPrime | addOp Term ExprPrime | epsilon
        push("ExprPrime", std::vector<Symbol>{ N("relOp"), N("Term"), N("ExprPrime") });
        push("ExprPrime", std::vector<Symbol>{ N("addOp"), N("Term"), N("ExprPrime") });
        push("ExprPrime", std::vector<Symbol>{}); // epsilon

        // Term -> Factor TermPrime
        push("Term", std::vector<Symbol>{ N("Factor"), N("TermPrime") });

        // TermPrime -> mulOp Factor TermPrime | epsilon
        push("TermPrime", std::vector<Symbol>{ N("mulOp"), N("Factor"), N("TermPrime") });
        push("TermPrime", std::vector<Symbol>{}); // epsilon

        // Factor -> lpar Expr rpar | num | str | trueT | falseT | id | pos
        push("Factor", std::vector<Symbol>{ T("lpar"), N("Expr"), T("rpar") });
        push("Factor", std::vector<Symbol>{ T("num") });
        push("Factor", std::vector<Symbol>{ T("str") });
        push("Factor", std::vector<Symbol>{ T("trueT") });
        push("Factor", std::vector<Symbol>{ T("falseT") });
        push("Factor", std::vector<Symbol>{ T("id") });
        push("Factor", std::vector<Symbol>{ N("pos") });

        // relOp -> mayeq | mayor | meneq | menor | eq | neq
        push("relOp", std::vector<Symbol>{ T("mayeq") });
        push("relOp", std::vector<Symbol>{ T("mayor") });
        push("relOp", std::vector<Symbol>{ T("meneq") });
        push("relOp", std::vector<Symbol>{ T("menor") });
        push("relOp", std::vector<Symbol>{ T("eq") });
        push("relOp", std::vector<Symbol>{ T("neq") });

        // addOp -> sum | res
        push("addOp", std::vector<Symbol>{ T("sum") });
        push("addOp", std::vector<Symbol>{ T("res") });

        // mulOp -> mul | res
        push("mulOp", std::vector<Symbol>{ T("mul") });
        push("mulOp", std::vector<Symbol>{ T("res") });

        // Augmented start S' -> Program  (insert at index 0)
        Production aug; aug.left = "S'"; aug.body.clear(); aug.body.push_back(N("Program"));

        // construir G (G[0] = augmented)
        G.clear();
        G.push_back(aug);
        for (size_t i = 0; i < grammar.size(); ++i) G.push_back(grammar[i]);
    }

} // namespace Grammar

#endif // GRAMMAR_TABLE_H
