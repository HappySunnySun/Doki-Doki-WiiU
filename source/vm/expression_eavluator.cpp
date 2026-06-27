#include "expression_evaluator.h"
#include <regex>
#include <cstdlib>

ExpressionEvaluator::ExpressionEvaluator(std::map<std::string, ScriptValue>& variables)
    : m_variables(variables) {}

std::string ExpressionEvaluator::Trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t");
    return s.substr(start, end - start + 1);
}

bool ExpressionEvaluator::LooksLikeNumber(const std::string& s) const {
    if (s.empty()) return false;
    size_t i = (s[0] == '-') ? 1 : 0;
    if (i >= s.size()) return false;
    bool hasDigit = false;
    for (; i < s.size(); i++) {
        if (isdigit(static_cast<unsigned char>(s[i]))) { hasDigit = true; continue; }
        if (s[i] == '.') continue;
        return false;
    }
    return hasDigit;
}

ScriptValue ExpressionEvaluator::ResolveOperand(const std::string& rawToken) {
    std::string token = Trim(rawToken);

    // Chaîne littérale : "texte"
    if (token.size() >= 2 && token.front() == '"' && token.back() == '"') {
        return ScriptValue::FromString(token.substr(1, token.size() - 2));
    }

    // Booléens littéraux
    if (token == "True")  return ScriptValue::FromBool(true);
    if (token == "False") return ScriptValue::FromBool(false);

    // Nombre littéral
    if (LooksLikeNumber(token)) {
        return ScriptValue::FromNumber(std::atof(token.c_str()));
    }

    // Sinon : nom de variable (ex: "chapter", "persistent.playthrough")
    auto it = m_variables.find(token);
    if (it != m_variables.end()) {
        return it->second;
    }

    // Variable inconnue : on la traite comme 0 (Number) par défaut plutôt que
    // de planter. C'est plus cohérent que Bool(false) pour les comparaisons
    // numériques très fréquentes dans DDLC (ex: "persistent.playthrough == 0").
    return ScriptValue::FromNumber(0.0);
}

ScriptValue ExpressionEvaluator::Evaluate(const std::string& exprRaw) {
    std::string expr = Trim(exprRaw);

    // On ne gère qu'un seul opérateur de comparaison par expression (suffisant
    // pour les cas observés dans DDLC : "x == y", "x != y", "x >= y", etc.)
    // On cherche l'opérateur le plus long en premier pour éviter de couper
    // "==" en deux "=" par erreur.
    static const std::vector<std::string> ops = { "==", "!=", ">=", "<=", ">", "<" };

    for (const auto& op : ops) {
        size_t pos = expr.find(op);
        if (pos == std::string::npos) continue;

        std::string lhs = Trim(expr.substr(0, pos));
        std::string rhs = Trim(expr.substr(pos + op.size()));

        ScriptValue left = ResolveOperand(lhs);
        ScriptValue right = ResolveOperand(rhs);

        // Comparaison numérique si les deux sont des nombres (cas le plus courant),
        // sinon comparaison textuelle.
        bool result = false;
        if (left.type == ScriptValue::Type::Number && right.type == ScriptValue::Type::Number) {
            if (op == "==") result = (left.number == right.number);
            else if (op == "!=") result = (left.number != right.number);
            else if (op == ">=") result = (left.number >= right.number);
            else if (op == "<=") result = (left.number <= right.number);
            else if (op == ">")  result = (left.number > right.number);
            else if (op == "<")  result = (left.number < right.number);
        } else {
            std::string lt = left.ToString();
            std::string rt = right.ToString();
            if (op == "==") result = (lt == rt);
            else if (op == "!=") result = (lt != rt);
            else if (op == ">=") result = (lt >= rt);
            else if (op == "<=") result = (lt <= rt);
            else if (op == ">")  result = (lt > rt);
            else if (op == "<")  result = (lt < rt);
        }

        return ScriptValue::FromBool(result);
    }

    // Pas d'opérateur de comparaison : c'est un opérande seul (variable, littéral)
    // -- typiquement "persistent.demo" utilisé seul comme condition booléenne.
    return ResolveOperand(expr);
}
