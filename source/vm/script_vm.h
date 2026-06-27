#pragma once
#include <vector>
#include <string>
#include <map>
#include <functional>
#include "../parser/script_parser.h"
#include "expression_evaluator.h"

struct VMCallbacks {
    std::function<void(const std::string& who, const std::string& text)> onSay;
    std::function<void(const std::string& imageName)>                    onScene;
    std::function<void(const std::string& spriteName)>                   onShow;
    std::function<void(const std::string& spriteName)>                   onHide;
    std::function<void(const std::string& musicFile)>                    onPlayMusic;
    std::function<void()>                                                 onStopMusic;
};

class ScriptVM {
public:
    ScriptVM();
    void LoadScript(const std::vector<Instruction>& instructions);
    void SetCallbacks(const VMCallbacks& cb) { m_callbacks = cb; }
    void Run();
    void Next();
    void SelectChoice(int index);

    bool IsPaused()           const { return m_isPaused; }
    bool IsWaitingForChoice() const { return m_isWaitingForChoice; }
    const std::vector<std::string>& GetMenuChoices() const { return m_menuChoices; }
    ScriptValue GetVariable(const std::string& name) const;

private:
    std::vector<Instruction>         m_instructions;
    size_t                           m_ip = 0;
    std::vector<size_t>              m_callStack;
    std::map<std::string, ScriptValue> m_variables;
    std::map<std::string, size_t>    m_labels;
    bool                             m_isPaused           = false;
    bool                             m_isWaitingForChoice = false;
    std::vector<std::string>         m_menuChoices;
    std::vector<size_t>              m_menuItemIps;
    VMCallbacks                      m_callbacks;

    void BuildLabelMap();
    bool EvaluateCondition(const std::string& expr);
    void SkipToNextBranchOrEndif(size_t fromIp);
    void SkipRemainingChain(size_t fromIp);
};
