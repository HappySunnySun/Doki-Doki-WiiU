#include "script_vm.h"
#include <iostream>

ScriptVM::ScriptVM() {}

void ScriptVM::LoadScript(const std::vector<Instruction>& instructions) {
    m_instructions       = instructions;
    m_ip                 = 0;
    m_callStack.clear();
    m_isPaused           = false;
    m_isWaitingForChoice = false;
    m_menuChoices.clear();
    m_menuItemIps.clear();
    BuildLabelMap();
}

void ScriptVM::BuildLabelMap() {
    m_labels.clear();
    for (size_t i = 0; i < m_instructions.size(); ++i)
        if (m_instructions[i].op == OpCode::LABEL)
            m_labels[m_instructions[i].arg1] = i;
    std::cout << "[VM] " << m_labels.size() << " labels indexés." << std::endl;
}

bool ScriptVM::EvaluateCondition(const std::string& expr) {
    ExpressionEvaluator eval(m_variables);
    return eval.Evaluate(expr).IsTruthy();
}

void ScriptVM::SkipToNextBranchOrEndif(size_t fromIp) {
    int targetIndent = m_instructions[fromIp].indentLevel;
    size_t i = fromIp + 1;
    while (i < m_instructions.size()) {
        const Instruction& instr = m_instructions[i];
        if (instr.indentLevel == targetIndent &&
            (instr.op == OpCode::ELIF || instr.op == OpCode::ELSE || instr.op == OpCode::ENDIF)) {
            m_ip = i; return;
        }
        i++;
    }
    m_ip = m_instructions.size();
}

void ScriptVM::SkipRemainingChain(size_t fromIp) {
    int targetIndent = m_instructions[fromIp].indentLevel;
    size_t i = fromIp + 1;
    while (i < m_instructions.size()) {
        const Instruction& instr = m_instructions[i];
        if (instr.indentLevel == targetIndent && instr.op == OpCode::ENDIF) {
            m_ip = i; return;
        }
        i++;
    }
    m_ip = m_instructions.size();
}

ScriptValue ScriptVM::GetVariable(const std::string& name) const {
    auto it = m_variables.find(name);
    if (it != m_variables.end()) return it->second;
    return ScriptValue::FromNumber(0.0);
}

void ScriptVM::SelectChoice(int index) {
    if (!m_isWaitingForChoice) return;
    if (index < 0 || index >= static_cast<int>(m_menuItemIps.size())) return;
    m_isWaitingForChoice = false;
    m_isPaused           = false;
    m_ip                 = m_menuItemIps[static_cast<size_t>(index)] + 1;
    Run();
}

void ScriptVM::Next() {
    if (m_isPaused) {
        m_isPaused = false;
        Run();
    }
}

void ScriptVM::Run() {
    while (m_ip < m_instructions.size() && !m_isPaused && !m_isWaitingForChoice) {
        const Instruction& instr = m_instructions[m_ip];

        switch (instr.op) {

            case OpCode::SAY:
                if (m_callbacks.onSay) m_callbacks.onSay(instr.arg1, instr.arg2);
                m_isPaused = true;
                break;

            case OpCode::LABEL:
                break;

            case OpCode::JUMP:
                if (m_labels.count(instr.arg1)) { m_ip = m_labels[instr.arg1]; continue; }
                else std::cerr << "[VM] JUMP introuvable : " << instr.arg1 << std::endl;
                break;

            case OpCode::CALL:
                m_callStack.push_back(m_ip + 1);
                if (m_labels.count(instr.arg1)) { m_ip = m_labels[instr.arg1]; continue; }
                else { std::cerr << "[VM] CALL introuvable : " << instr.arg1 << std::endl; m_callStack.pop_back(); }
                break;

            case OpCode::RETURN:
                if (!m_callStack.empty()) {
                    m_ip = m_callStack.back(); m_callStack.pop_back(); continue;
                } else {
                    m_ip = m_instructions.size();
                }
                break;

            case OpCode::IF: {
                bool ok = EvaluateCondition(instr.arg1);
                if (ok) { m_ip++; continue; }
                else { SkipToNextBranchOrEndif(m_ip); continue; }
            }

            case OpCode::ELIF: {
                if (m_ip > 0 && m_instructions[m_ip-1].indentLevel > instr.indentLevel) {
                    SkipRemainingChain(m_ip); continue;
                }
                bool ok = EvaluateCondition(instr.arg1);
                if (ok) { m_ip++; continue; }
                else { SkipToNextBranchOrEndif(m_ip); continue; }
            }

            case OpCode::ELSE:
                if (m_ip > 0 && m_instructions[m_ip-1].indentLevel > instr.indentLevel) {
                    SkipRemainingChain(m_ip); continue;
                }
                m_ip++; continue;

            case OpCode::ENDIF:
                m_ip++; continue;

            case OpCode::ASSIGN: {
                if (!instr.arg1.empty()) {
                    ExpressionEvaluator eval(m_variables);
                    m_variables[instr.arg1] = eval.Evaluate(instr.arg2);
                }
                break;
            }

            case OpCode::SCENE:
                if (m_callbacks.onScene) m_callbacks.onScene(instr.arg1);
                break;

            case OpCode::SHOW:
                if (m_callbacks.onShow) m_callbacks.onShow(instr.arg2.empty() ? instr.arg1 : instr.arg2);
                break;

            case OpCode::HIDE:
                if (m_callbacks.onHide) m_callbacks.onHide(instr.arg1);
                break;

            case OpCode::PLAY_MUSIC:
                if (m_callbacks.onPlayMusic) m_callbacks.onPlayMusic(instr.arg1);
                break;

            case OpCode::STOP_MUSIC:
                if (m_callbacks.onStopMusic) m_callbacks.onStopMusic();
                break;

            case OpCode::PLAY_SOUND:
            case OpCode::PAUSE:
            case OpCode::WITH_TRANSITION:
            case OpCode::PYTHON_HOOK:
            case OpCode::MENU_CAPTION:
                break;

            case OpCode::MENU_START: {
                m_menuChoices.clear();
                m_menuItemIps.clear();
                size_t j = m_ip + 1;
                while (j < m_instructions.size() && m_instructions[j].op != OpCode::MENU_END) {
                    if (m_instructions[j].op == OpCode::MENU_ITEM) {
                        m_menuChoices.push_back(m_instructions[j].arg1);
                        m_menuItemIps.push_back(j);
                    }
                    j++;
                }
                m_isWaitingForChoice = true;
                m_isPaused           = true;
                break;
            }

            case OpCode::MENU_ITEM:
            case OpCode::MENU_END:
                break;

            case OpCode::UNKNOWN:
            default:
                break;
        }

        m_ip++;
    }
}
