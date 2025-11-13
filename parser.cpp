#include "parser.h"
#include <set>
#include <iostream>
#include <algorithm>
#include"token.h"
using namespace std;
using namespace Grammar;
using namespace Parser;

// -------------------- Item & helpers (igual que en tu main original) --------------------
struct Item {
    string left;
    vector<Symbol> before;  // symbols before dot
    vector<Symbol> after;   // symbols after dot
    set<string> lookahead;  // terminal names

    bool operator<(const Item& o) const {
        if (left != o.left) return left < o.left;
        if (before != o.before) return before < o.before;
        if (after != o.after) return after < o.after;
        return lookahead < o.lookahead;
    }
    bool operator==(const Item& o) const {
        return left == o.left && before == o.before && after == o.after && lookahead == o.lookahead;
    }
};

string symToString(const Symbol& s) {
    if (s.isTerminal) return string("T:") + s.name;
    return string("N:") + s.name;
}

// compute FIRST for a sequence of symbols (returns set of terminal names; uses "$" to mean epsilon)
set<string> FIRST_seq(const vector<Symbol>& seq, const vector<Production>& G) {
    set<string> result;
    if (seq.empty()) { result.insert("$"); return result; }

    Symbol s = seq[0];
    if (s.isTerminal) {
        result.insert(s.name);
        return result;
    }
    // nonterminal: union FIRST of all productions of that nonterminal
    for (size_t i = 0;i < G.size();++i) {
        if (G[i].left == s.name) {
            // FIRST of body
            set<string> sub = FIRST_seq(G[i].body, G);
            result.insert(sub.begin(), sub.end());
        }
    }
    return result;
}

// compute lookahead for item: if after.size() > 1 compute FIRST(beta) where beta = after[1...]
// if FIRST(beta) contains epsilon ("$"), union with original lookahead
set<string> compute_lookahead(const Item& it, const vector<Production>& G) {
    set<string> res;
    if (it.after.size() > 1) {
        vector<Symbol> beta(it.after.begin() + 1, it.after.end());
        set<string> fb = FIRST_seq(beta, G);
        res.insert(fb.begin(), fb.end());
        if (fb.count("$")) {
            // remove "$" and add original lookahead
            res.erase("$");
            for (set<string>::const_iterator it2 = it.lookahead.begin(); it2 != it.lookahead.end(); ++it2) res.insert(*it2);
        }
        else {
            // remove any "$" if present
            res.erase("$");
        }
    }
    else {
        for (set<string>::const_iterator it2 = it.lookahead.begin(); it2 != it.lookahead.end(); ++it2) res.insert(*it2);
    }
    return res;
}

// closure
set<Item> closure(const set<Item>& I, const vector<Production>& G) {
    set<Item> J = I;
    bool changed = true;
    while (changed) {
        changed = false;
        vector<Item> toAdd;
        for (set<Item>::const_iterator it = J.begin(); it != J.end(); ++it) {
            if (!it->after.empty()) {
                Symbol next = it->after[0];
                if (!next.isTerminal) {
                    string B = next.name;
                    // lookahead for new items
                    set<string> look = compute_lookahead(*it, G);
                    // for each production B -> gamma
                    for (size_t p = 0;p < G.size();++p) {
                        if (G[p].left == B) {
                            Item newItem;
                            newItem.left = B;
                            newItem.before.clear();
                            newItem.after = G[p].body;
                            newItem.lookahead = look;
                            if (J.find(newItem) == J.end()) {
                                toAdd.push_back(newItem);
                            }
                        }
                    }
                }
            }
        }
        for (size_t k = 0;k < toAdd.size();++k) {
            if (J.insert(toAdd[k]).second) changed = true;
        }
    }
    return J;
}

set<Item> goTo(const set<Item>& I, const Symbol& X, const vector<Production>& G) {
    set<Item> moved;
    for (set<Item>::const_iterator it = I.begin(); it != I.end(); ++it) {
        if (!it->after.empty() && it->after[0] == X) {
            Item ni = *it;
            // move symbol X from after to before
            ni.before.push_back(ni.after[0]);
            ni.after.erase(ni.after.begin());
            moved.insert(ni);
        }
    }
    return closure(moved, G);
}

int find_state_index(const vector< set<Item> >& C, const set<Item>& S) {
    for (size_t i = 0;i < C.size();++i) {
        if (C[i] == S) return (int)i;
    }
    return -1;
}
map<string, set<string>> computeFOLLOW(const vector<Production>& G) {
    map<string, set<string>> FOLLOW;

    // El símbolo inicial
    string START = G[0].left;
    FOLLOW[START].insert("$"); // $ = end of input

    bool changed = true;
    while (changed) {
        changed = false;
        for (const Production& P : G) {
            for (int i = 0; i < (int)P.body.size(); i++) {
                if (!P.body[i].isTerminal) {
                    string A = P.body[i].name;

                    // Caso 1: FOLLOW(B → α A β) incluye FIRST(β) - {$}
                    vector<Symbol> beta(P.body.begin() + i + 1, P.body.end());
                    set<string> firstBeta = FIRST_seq(beta, G);
                    for (auto& t : firstBeta) {
                        if (t != "$" && FOLLOW[A].insert(t).second)
                            changed = true;
                    }

                    // Caso 2: Si FIRST(β) contiene ε, FOLLOW(A) incluye FOLLOW(B)
                    if (firstBeta.count("$") || beta.empty()) {
                        for (auto& t : FOLLOW[P.left]) {
                            if (FOLLOW[A].insert(t).second)
                                changed = true;
                        }
                    }
                }
            }
        }
    }

    return FOLLOW;
}

// -------------------- buildLR1Table implementation --------------------
void Parser::buildLR1Table(const vector<Production>& G, const set<string>& terminalNames,
    ActionTable& ACTION, GotoTable& GOTO)
{
    // Build canonical collection C of LR(1) items
    Item startItem; startItem.left = "S'"; startItem.before.clear(); startItem.after.clear(); startItem.after.push_back(N("Program")); startItem.lookahead.clear(); startItem.lookahead.insert("$");
    set<Item> I0set; I0set.insert(startItem);
    set<Item> C0 = closure(I0set, G);
    vector< set<Item> > Cstates; Cstates.push_back(C0);

    // collect all symbols that appear in grammar bodies to iterate transitions
    vector<Symbol> allSymbols;
    for (size_t p = 0;p < G.size();++p) {
        for (size_t k = 0;k < G[p].body.size();++k) {
            Symbol s = G[p].body[k];
            bool exists = false;
            for (size_t t = 0;t < allSymbols.size();++t) if (allSymbols[t] == s) { exists = true; break; }
            if (!exists) allSymbols.push_back(s);
        }
    }

    map<pair<int, string>, int> trans;
    bool changed = true;
    while (changed) {
        changed = false;
        for (size_t i = 0;i < Cstates.size();++i) {
            for (size_t sidx = 0; sidx < allSymbols.size(); ++sidx) {
                Symbol X = allSymbols[sidx];
                set<Item> J = goTo(Cstates[i], X, G);
                if (J.empty()) continue;
                int found = find_state_index(Cstates, J);
                int j;
                if (found == -1) { j = (int)Cstates.size(); Cstates.push_back(J); changed = true; }
                else j = found;
                trans[make_pair((int)i, symToString(X))] = j;
            }
        }
    }

    // ACTION and GOTO maps (state -> (symbol -> action))
    ACTION.clear();
    GOTO.clear();

    // precompute for each completed item which production index it corresponds to
    for (size_t i = 0;i < Cstates.size();++i) {
        // reductions/accept
        for (set<Item>::const_iterator it = Cstates[i].begin(); it != Cstates[i].end(); ++it) {
            if (it->after.empty()) {
                // find production index p such that G[p].left == it->left and G[p].body == it->before
                int pidx = -1;
                for (size_t p = 0;p < G.size();++p) {
                    if (G[p].left == it->left) {
                        if (G[p].body.size() == it->before.size()) {
                            bool equal = true;
                            for (size_t z = 0; z < G[p].body.size(); ++z) {
                                if (!(G[p].body[z] == it->before[z])) { equal = false; break; }
                            }
                            if (equal) { pidx = (int)p; break; }
                        }
                    }
                }
                if (pidx == 0) {
                    // augmented start -> accept on $
                    ACTION[(int)i]["$"] = "accept";
                }
                else if (pidx != -1) {
                    for (set<string>::const_iterator la = it->lookahead.begin(); la != it->lookahead.end(); ++la) {
                        ACTION[(int)i][*la] = string("reduce ") + to_string(pidx);
                    }
                }
            }
        }
        // shifts/gotos from transitions
        for (map<pair<int, string>, int>::const_iterator it = trans.begin(); it != trans.end(); ++it) {
            int from = it->first.first;
            string symstr = it->first.second; // e.g. "T:name" or "N:name"
            int to = it->second;
            if (from != (int)i) continue;
            if (symstr.size() > 2 && symstr[0] == 'T' && symstr[1] == ':') {
                string tname = symstr.substr(2);
                ACTION[(int)i][tname] = string("shift ") + to_string(to);
            }
            else if (symstr.size() > 2 && symstr[0] == 'N' && symstr[1] == ':') {
                string ntname = symstr.substr(2);
                GOTO[(int)i][ntname] = to_string(to);
            }
        }
    }
}

// Devuelve true si hizo progreso (recuperacion o al menos descartó 1 token).
// Devuelve true si hizo progreso (recuperacion o al menos descartó 1 token).
bool panicMode(vector<int>& stateStack,
    const vector<Token>& tokens,
    const vector<string>& inputTokenTypes,
    const vector<Production>& G,
    const GotoTable& GOTO,
    const map<string, set<string>>& FOLLOW,
    int& pos)
{
    // seguridad
    if (pos >= (int)inputTokenTypes.size()) {
        cerr << "panicMode: fin de entrada alcanzado, no hay tokens para recuperar.\n";
        return false;
    }

    const Token& look = tokens[pos];
    cerr << "ERROR sintactico en linea " << look.line
        << " cerca de '" << look.lexeme << "' (" << look.type << ")\n";

    int oldPos = pos;
    vector<int> oldStack = stateStack;

    // 1) Construir lista de candidatos (estado, A) desde cima hacia abajo
    vector<pair<int, string>> candidates;
    for (int idx = (int)stateStack.size() - 1; idx >= 0; --idx) {
        int s = stateStack[idx];
        auto it = GOTO.find(s);
        if (it != GOTO.end()) {
            for (const auto& p : it->second) {
                // p.first = nombre del no terminal A
                candidates.emplace_back(s, p.first);
            }
        }
    }

    // 2) Priorizar candidato cuyo FOLLOW contenga el token actual
    int chosenState = -1;
    string chosenA;
    for (const auto& c : candidates) {
        const string& A = c.second;
        auto itf = FOLLOW.find(A);
        if (itf != FOLLOW.end() && itf->second.count(inputTokenTypes[pos])) {
            chosenState = c.first;
            chosenA = A;
            break;
        }
    }

    // Si no encontramos candidato adecuado, descartamos un token (hacemos progreso)
    if (chosenState == -1) {

        pos++;
        // devolvemos true porque hicimos progreso (descartamos un token)
        return true;

    }

    // 3) Pop hasta chosenState (si no está exactamente al tope)
    while (!stateStack.empty() && stateStack.back() != chosenState) stateStack.pop_back();
    if (stateStack.empty()) {
        cerr << "panicMode: pila vacia al intentar aplicar goto. No se pudo recuperar.\n";
        return false;
    }

    // 4) Aplicar goto(chosenState, chosenA)
    auto itState = GOTO.find(chosenState);
    if (itState == GOTO.end()) {
        cerr << "panicMode: goto(" << chosenState << ",...) no encontrado (estado ausente).\n";
        return false;
    }
    auto itA = itState->second.find(chosenA);
    if (itA == itState->second.end()) {
        cerr << "panicMode: goto(" << chosenState << "," << chosenA << ") no encontrado. Aborting recovery.\n";
        return false;
    }

    int gotoState = atoi(itA->second.c_str());
    stateStack.push_back(gotoState);

    return (pos != oldPos) || (stateStack != oldStack);
}


void Parser::parseInput(const vector<Token>& tokens,
    const vector<string>& inputTokenTypes,
    const vector<Production>& G,
    const ActionTable& ACTION,
    const GotoTable& GOTO)
{
    vector<int> stateStack;
    stateStack.push_back(0);
    int pos = 0;
    auto FOLLOW = computeFOLLOW(G);

    while (true) {
        int s = stateStack.back();

        // Si ya no hay tokens: intentar recuperar; si no hay progreso -> terminar (NO)
        if (pos >= (int)inputTokenTypes.size()) {
            bool ok = panicMode(stateStack, tokens, inputTokenTypes, G, GOTO, FOLLOW, pos);
            if (!ok) { cout << "NO\n"; return; } // no pudo recuperar
            continue;
        }

        string a = inputTokenTypes[pos];

        // Si no hay acción → ERROR → PANIC
        if (ACTION.find(s) == ACTION.end() || ACTION.at(s).find(a) == ACTION.at(s).end()) {
            bool ok = panicMode(stateStack, tokens, inputTokenTypes, G, GOTO, FOLLOW, pos);
            if (!ok) {
                // fallback forzado: descartar 1 token para asegurarnos de avanzar
                if (pos < (int)inputTokenTypes.size()) {
                    cerr << "parseInput: fallback descartando token '" << tokens[pos].lexeme << "'\n";
                    pos++;
                }
                else {
                    cout << "NO\n"; return;
                }
            }
            continue; // intentar de nuevo
        }

        string act = ACTION.at(s).at(a);

        // SHIFT
        if (act.rfind("shift", 0) == 0) {
            int to = atoi(act.substr(6).c_str());
            stateStack.push_back(to);
            pos++; // avanzar token
            continue;
        }

        // REDUCE
        else if (act.rfind("reduce", 0) == 0) {
            int pidx = atoi(act.substr(7).c_str());
            const Production& P = G[pidx];

            // pop |body| states
            for (int k = 0; k < (int)P.body.size(); k++) {
                if (stateStack.empty()) {
                    bool ok = panicMode(stateStack, tokens, inputTokenTypes, G, GOTO, FOLLOW, pos);
                    if (!ok) { cout << "NO\n"; return; }
                    goto continue_loop;
                }
                stateStack.pop_back();
            }

            if (stateStack.empty()) {
                bool ok = panicMode(stateStack, tokens, inputTokenTypes, G, GOTO, FOLLOW, pos);
                if (!ok) { cout << "NO\n"; return; }
                goto continue_loop;
            }

            {
                int st = stateStack.back();
                string A = P.left;

                if (GOTO.find(st) == GOTO.end() || GOTO.at(st).find(A) == GOTO.at(st).end()) {
                    bool ok = panicMode(stateStack, tokens, inputTokenTypes, G, GOTO, FOLLOW, pos);
                    if (!ok) { cout << "NO\n"; return; }
                    goto continue_loop;
                }

                int gotoState = atoi(GOTO.at(st).at(A).c_str());
                stateStack.push_back(gotoState);
            }

        continue_loop:
            continue;
        }

        // ACCEPT
        else if (act == "accept") {
            cout << "SI\n";
            return;
        }

        // Cualquier otra cosa → PANIC
        else {
            bool ok = panicMode(stateStack, tokens, inputTokenTypes, G, GOTO, FOLLOW, pos);
            if (!ok) { cout << "NO\n"; return; }
            continue;
        }
    }
}

