#include "script_parser.h"
#include <fstream>
#include <sstream>
#include <regex>
#include <iostream>
#include <stack>

std::string ScriptParser::Trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

int ScriptParser::CountIndent(const std::string& rawLine) {
    int count = 0;
    for (char c : rawLine) {
        if (c == ' ') count++;
        else if (c == '\t') count += 4;
        else break;
    }
    return count;
}

std::vector<ScriptParser::RawLine> ScriptParser::Tokenize(const std::string& source) {
    std::vector<RawLine> lines;
    std::istringstream stream(source);
    std::string rawLine;
    int lineNumber = 0;

    while (std::getline(stream, rawLine)) {
        lineNumber++;
        std::string content = rawLine;
        bool inString = false;
        for (size_t i = 0; i < content.size(); i++) {
            if (content[i] == '"') inString = !inString;
            if (content[i] == '#' && !inString) {
                content = content.substr(0, i);
                break;
            }
        }

        int indent = CountIndent(rawLine);
        std::string trimmed = Trim(content);
        if (trimmed.empty()) continue;

        lines.push_back({indent, trimmed, lineNumber});
    }
    return lines;
}

bool ScriptParser::TryParseLabel(const RawLine& line) {
    static const std::regex re(R"RGX(^label\s+(\w+)\s*(\(([^)]*)\))?\s*:\s*$)RGX");
    std::smatch m;
    if (!std::regex_match(line.content, m, re)) return false;

    Instruction instr;
    instr.op = OpCode::LABEL;
    instr.arg1 = m[1].str();
    if (m[3].matched) instr.arg2 = m[3].str();
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;
    m_instructions.push_back(instr);
    return true;
}

bool ScriptParser::TryParseAssign(const RawLine& line) {
    static const std::regex re(R"RGX(^\$\s*(.+)$)RGX");
    std::smatch m;
    if (!std::regex_match(line.content, m, re)) return false;

    std::string expr = Trim(m[1].str());
    Instruction instr;
    instr.op = OpCode::ASSIGN;

    size_t eq = expr.find('=');
    if (eq != std::string::npos && expr[eq + 1] != '=' &&
        (eq == 0 || (expr[eq - 1] != '!' && expr[eq - 1] != '<' && expr[eq - 1] != '>'))) {
        instr.arg1 = Trim(expr.substr(0, eq));
        instr.arg2 = Trim(expr.substr(eq + 1));
    } else {
        instr.arg2 = expr;
    }

    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;
    m_instructions.push_back(instr);
    return true;
}

bool ScriptParser::TryParseCall(const RawLine& line) {
    static const std::regex re(R"RGX(^call\s+(\w+)\s*(\(([^)]*)\))?\s*$)RGX");
    std::smatch m;
    if (!std::regex_match(line.content, m, re)) return false;

    Instruction instr;
    instr.op = OpCode::CALL;
    instr.arg1 = m[1].str();
    if (m[3].matched) instr.arg2 = m[3].str();
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;
    m_instructions.push_back(instr);
    return true;
}

bool ScriptParser::TryParseJump(const RawLine& line) {
    static const std::regex re(R"RGX(^jump\s+(\w+)\s*$)RGX");
    std::smatch m;
    if (!std::regex_match(line.content, m, re)) return false;

    Instruction instr;
    instr.op = OpCode::JUMP;
    instr.arg1 = m[1].str();
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;
    m_instructions.push_back(instr);
    return true;
}

bool ScriptParser::TryParseCondition(const RawLine& line) {
    static const std::regex reIf(R"RGX(^if\s+(.+):\s*$)RGX");
    static const std::regex reElif(R"RGX(^elif\s+(.+):\s*$)RGX");
    static const std::regex reElse(R"RGX(^else\s*:\s*$)RGX");
    std::smatch m;

    Instruction instr;
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;

    if (std::regex_match(line.content, m, reIf)) {
        instr.op = OpCode::IF;
        instr.arg1 = Trim(m[1].str());
        m_instructions.push_back(instr);
        return true;
    }
    if (std::regex_match(line.content, m, reElif)) {
        instr.op = OpCode::ELIF;
        instr.arg1 = Trim(m[1].str());
        m_instructions.push_back(instr);
        return true;
    }
    if (std::regex_match(line.content, reElse)) {
        instr.op = OpCode::ELSE;
        m_instructions.push_back(instr);
        return true;
    }
    return false;
}

bool ScriptParser::TryParseReturn(const RawLine& line) {
    if (line.content != "return") return false;

    Instruction instr;
    instr.op = OpCode::RETURN;
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;
    m_instructions.push_back(instr);
    return true;
}

bool ScriptParser::TryParseSay(const RawLine& line) {
    static const std::regex reNarrator(R"RGX(^"((?:[^"\\]|\\.)*)"\s*$)RGX");
    static const std::regex reCharacter(R"RGX(^(\w+)\s+"((?:[^"\\]|\\.)*)"\s*$)RGX");
    static const std::regex reCharacterExpr(R"RGX(^(\w+)\s+(\w+)\s+"((?:[^"\\]|\\.)*)"\s*$)RGX");
    std::smatch m;

    Instruction instr;
    instr.op = OpCode::SAY;
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;

    if (std::regex_match(line.content, m, reCharacterExpr)) {
        instr.arg1 = m[1].str();
        instr.arg2 = m[3].str();
        instr.extra.push_back(m[2].str());
        m_instructions.push_back(instr);
        return true;
    }
    if (std::regex_match(line.content, m, reCharacter)) {
        instr.arg1 = m[1].str();
        instr.arg2 = m[2].str();
        m_instructions.push_back(instr);
        return true;
    }
    if (std::regex_match(line.content, m, reNarrator)) {
        instr.arg1 = "";
        instr.arg2 = m[1].str();
        m_instructions.push_back(instr);
        return true;
    }
    return false;
}

bool ScriptParser::TryParseScene(const RawLine& line) {
    static const std::regex re(R"RGX(^scene\s+([\w\s]+?)(\s+with\s+(\w+))?\s*$)RGX");
    std::smatch m;
    if (!std::regex_match(line.content, m, re)) return false;

    Instruction instr;
    instr.op = OpCode::SCENE;
    instr.arg1 = Trim(m[1].str());
    if (m[3].matched) instr.arg2 = m[3].str();
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;
    m_instructions.push_back(instr);
    return true;
}

bool ScriptParser::TryParseShow(const RawLine& line) {
    static const std::regex re(R"RGX(^show\s+([\w\s]+?)(\s+with\s+(\w+))?\s*$)RGX");
    std::smatch m;
    if (!std::regex_match(line.content, m, re)) return false;

    Instruction instr;
    instr.op = OpCode::SHOW;
    instr.arg1 = Trim(m[1].str());
    if (m[3].matched) instr.arg2 = m[3].str();
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;
    m_instructions.push_back(instr);
    return true;
}

bool ScriptParser::TryParseHide(const RawLine& line) {
    static const std::regex re(R"RGX(^hide\s+(\w+)\s*$)RGX");
    std::smatch m;
    if (!std::regex_match(line.content, m, re)) return false;

    Instruction instr;
    instr.op = OpCode::HIDE;
    instr.arg1 = m[1].str();
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;
    m_instructions.push_back(instr);
    return true;
}

bool ScriptParser::TryParseMusic(const RawLine& line) {
    static const std::regex rePlayQuoted(R"RGX(^play\s+music\s+"([^"]+)"\s*$)RGX");
    static const std::regex rePlayBare(R"RGX(^play\s+music\s+(\w+)\s*$)RGX");
    static const std::regex reStop(R"RGX(^stop\s+music(\s+fadeout\s+([\d.]+))?\s*$)RGX");
    std::smatch m;

    Instruction instr;
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;

    if (std::regex_match(line.content, m, rePlayQuoted)) {
        instr.op = OpCode::PLAY_MUSIC;
        instr.arg1 = m[1].str();
        m_instructions.push_back(instr);
        return true;
    }
    if (std::regex_match(line.content, m, rePlayBare)) {
        instr.op = OpCode::PLAY_MUSIC;
        instr.arg1 = m[1].str();
        m_instructions.push_back(instr);
        return true;
    }
    if (std::regex_match(line.content, m, reStop)) {
        instr.op = OpCode::STOP_MUSIC;
        if (m[2].matched) instr.arg1 = m[2].str();
        m_instructions.push_back(instr);
        return true;
    }
    return false;
}

bool ScriptParser::TryParseSound(const RawLine& line) {
    static const std::regex re(R"RGX(^play\s+sound\s+"([^"]+)"\s*$)RGX");
    std::smatch m;
    if (!std::regex_match(line.content, m, re)) return false;

    Instruction instr;
    instr.op = OpCode::PLAY_SOUND;
    instr.arg1 = m[1].str();
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;
    m_instructions.push_back(instr);
    return true;
}

bool ScriptParser::TryParseWithStandalone(const RawLine& line) {
    static const std::regex re(R"RGX(^with\s+(\w+)\s*$)RGX");
    std::smatch m;
    if (!std::regex_match(line.content, m, re)) return false;

    Instruction instr;
    instr.op = OpCode::WITH_TRANSITION;
    instr.arg1 = m[1].str();
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;
    m_instructions.push_back(instr);
    return true;
}

bool ScriptParser::TryParsePause(const RawLine& line) {
    static const std::regex re(R"RGX(^pause\s+([\w.]+)\s*$)RGX");
    std::smatch m;
    if (!std::regex_match(line.content, m, re)) return false;

    Instruction instr;
    instr.op = OpCode::PAUSE;
    instr.arg1 = m[1].str();
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;
    m_instructions.push_back(instr);
    return true;
}

bool ScriptParser::TryParsePythonBlock(const std::vector<RawLine>& lines, size_t& index) {
    const RawLine& line = lines[index];
    if (line.content != "python:") return false;

    int blockIndent = line.indent;
    int firstLine = line.lineNumber;

    size_t j = index + 1;
    while (j < lines.size() && lines[j].indent > blockIndent) {
        j++;
    }
    int lastLine = (j > index + 1) ? lines[j - 1].lineNumber : firstLine;

    Instruction instr;
    instr.op = OpCode::PYTHON_HOOK;
    instr.arg1 = "python_hook_L" + std::to_string(firstLine);
    instr.sourceLine = firstLine;
    instr.indentLevel = blockIndent;

    for (size_t k = index + 1; k < j; k++) {
        instr.extra.push_back(lines[k].content);
    }
    instr.arg2 = "lines " + std::to_string(firstLine) + "-" + std::to_string(lastLine);

    m_instructions.push_back(instr);
    index = j - 1;
    return true;
}

void ScriptParser::ParseLine(const RawLine& line) {
    if (TryParseLabel(line))     return;
    if (TryParseAssign(line))    return;
    if (TryParseCall(line))      return;
    if (TryParseJump(line))      return;
    if (TryParseCondition(line)) return;
    if (TryParseReturn(line))    return;
    if (TryParseSay(line))       return;
    if (TryParseScene(line))     return;
    if (TryParseShow(line))      return;
    if (TryParseHide(line))      return;
    if (TryParseMusic(line))     return;
    if (TryParseSound(line))     return;
    if (TryParsePause(line))     return;
    if (TryParseWithStandalone(line)) return;

    Instruction instr;
    instr.op = OpCode::UNKNOWN;
    instr.arg2 = line.content;
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;
    m_instructions.push_back(instr);
}

std::vector<Instruction> ScriptParser::ParseSource(const std::string& source) {
    m_instructions.clear();
    auto lines = Tokenize(source);
    for (size_t i = 0; i < lines.size(); i++) {
        if (TryParsePythonBlock(lines, i)) continue;
        ParseLine(lines[i]);
    }
    return m_instructions;
}

std::vector<Instruction> ScriptParser::ParseFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Erreur : impossible d'ouvrir " << path << std::endl;
        return {};
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return ParseSource(buffer.str());
}
