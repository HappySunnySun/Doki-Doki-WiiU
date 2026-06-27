#pragma once
#include <string>
#include <map>

struct ScriptValue {
    enum class Type { Number, String, Bool } type = Type::Number;
    double number = 0.0;
    std::string text;
    bool boolean = false;

    static ScriptValue FromNumber(double n) { ScriptValue v; v.type = Type::Number; v.number = n; return v; }
    static ScriptValue FromString(const std::string& s) { ScriptValue v; v.type = Type::String; v.text = s; return v; }
    static ScriptValue FromBool(bool b) { ScriptValue v; v.type = Type::Bool; v.boolean = b; return v; }

    bool IsTruthy() const {
        switch (type) {
            case Type::Number: return number != 0.0;
            case Type::Bool:   return boolean;
            case Type::String: return !text.empty();
        }
        return false;
    }

    std::string ToString() const {
        switch (type) {
            case Type::Number:
                if (number == static_cast<long long>(number))
                    return std::to_string(static_cast<long long>(number));
                return std::to_string(number);
            case Type::Bool:   return boolean ? "True" : "False";
            case Type::String: return text;
        }
        return "";
    }
};

class ExpressionEvaluator {
public:
    explicit ExpressionEvaluator(std::map<std::string, ScriptValue>& variables);
    ScriptValue Evaluate(const std::string& expr);

private:
    std::map<std::string, ScriptValue>& m_variables;
    static std::string Trim(const std::string& s);
    ScriptValue ResolveOperand(const std::string& token);
    bool LooksLikeNumber(const std::string& s) const;
};
