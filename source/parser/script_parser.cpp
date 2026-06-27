#include "script_parser.h"
#include <fstream>
#include <sstream>
#include <regex>
#include <iostream>
#include <stack>
#include <algorithm>

// ---------- Helpers généraux ----------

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
        else if (c == '\t') count += 4; // on normalise tab = 4 espaces
        else break;
    }
    return count;
}

// ---------- Tokenizer : découpe en lignes logiques ----------

std::vector<ScriptParser::RawLine> ScriptParser::Tokenize(const std::string& source) {
    std::vector<RawLine> lines;
    std::istringstream stream(source);
    std::string rawLine;
    int lineNumber = 0;

    while (std::getline(stream, rawLine)) {
        lineNumber++;

        // Supprime les commentaires de fin de ligne (# ...), sauf dans les chaînes.
        // Simplification volontaire : DDLC n'a pas de '#' dans ses dialogues testés.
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

        if (trimmed.empty()) continue; // ligne vide ou commentaire pur : ignorée

        lines.push_back({indent, trimmed, lineNumber});
    }
    return lines;
}

// ---------- Reconnaissance des constructions ----------

bool ScriptParser::TryParseLabel(const RawLine& line) {
    // label nom:                ou
    // label nom(arg=val):
    static const std::regex re(R"RGX(^label\s+(\w+)\s*(\(([^)]*)\))?\s*:\s*$)RGX");
    std::smatch m;
    if (!std::regex_match(line.content, m, re)) return false;

    Instruction instr;
    instr.op = OpCode::LABEL;
    instr.arg1 = m[1].str();           // nom du label
    if (m[3].matched) {
        instr.arg2 = m[3].str();       // paramètres bruts, ex: "pause_length=4.0"
    }
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;
    m_instructions.push_back(instr);
    return true;
}

bool ScriptParser::TryParseAssign(const RawLine& line) {
    // $ chapter = 0
    static const std::regex re(R"RGX(^\$\s*(.+)$)RGX");
    std::smatch m;
    if (!std::regex_match(line.content, m, re)) return false;

    std::string expr = Trim(m[1].str());

    Instruction instr;
    instr.op = OpCode::ASSIGN;

    // On essaie de séparer "var = valeur" pour faciliter la VM,
    // mais on garde l'expression complète en arg2 dans tous les cas
    // (utile si c'est plus complexe qu'une simple affectation).
    size_t eq = expr.find('=');
    if (eq != std::string::npos && expr[eq + 1] != '=' &&
        (eq == 0 || (expr[eq - 1] != '!' && expr[eq - 1] != '<' && expr[eq - 1] != '>'))) {
        instr.arg1 = Trim(expr.substr(0, eq));
        instr.arg2 = Trim(expr.substr(eq + 1));
    } else {
        instr.arg2 = expr; // expression sans affectation simple (ex: appel de fonction)
    }

    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;
    m_instructions.push_back(instr);
    return true;
}

bool ScriptParser::TryParseCall(const RawLine& line) {
    // call nom
    // call nom(args)
    static const std::regex re(R"RGX(^call\s+(\w+)\s*(\(([^)]*)\))?\s*$)RGX");
    std::smatch m;
    if (!std::regex_match(line.content, m, re)) return false;

    Instruction instr;
    instr.op = OpCode::CALL;
    instr.arg1 = m[1].str();
    if (m[3].matched) {
        instr.arg2 = m[3].str();
    }
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;
    m_instructions.push_back(instr);
    return true;
}

bool ScriptParser::TryParseJump(const RawLine& line) {
    // jump nom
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
    // if expr:   elif expr:   else:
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
    // "texte"                       -> narrateur
    // perso "texte"                 -> dialogue d'un personnage
    // perso expr "texte"            -> dialogue avec code d'expression/pose (ex: s 4p "...")
    static const std::regex reNarrator(R"RGX(^"((?:[^"\\]|\\.)*)"\s*$)RGX");
    static const std::regex reCharacter(R"RGX(^(\w+)\s+"((?:[^"\\]|\\.)*)"\s*$)RGX");
    static const std::regex reCharacterExpr(R"RGX(^(\w+)\s+(\w+)\s+"((?:[^"\\]|\\.)*)"\s*$)RGX");
    std::smatch m;

    Instruction instr;
    instr.op = OpCode::SAY;
    instr.sourceLine = line.lineNumber;
    instr.indentLevel = line.indent;

    if (std::regex_match(line.content, m, reCharacterExpr)) {
        instr.arg1 = m[1].str();        // qui parle
        instr.arg2 = m[3].str();        // texte
        instr.extra.push_back(m[2].str()); // code d'expression/pose (ex: "4p")
        m_instructions.push_back(instr);
        return true;
    }
    if (std::regex_match(line.content, m, reCharacter)) {
        instr.arg1 = m[1].str();   // qui parle
        instr.arg2 = m[2].str();   // texte
        m_instructions.push_back(instr);
        return true;
    }
    if (std::regex_match(line.content, m, reNarrator)) {
        instr.arg1 = "";           // pas de personnage
        instr.arg2 = m[1].str();
        m_instructions.push_back(instr);
        return true;
    }
    return false;
}

bool ScriptParser::TryParseScene(const RawLine& line) {
    if (line.content.rfind("scene ", 0) == 0) {
        Instruction instr;
        instr.op = OpCode::SCENE;
        instr.sourceLine = line.lineNumber;
        instr.indentLevel = line.indent;

        std::string remainder = Trim(line.content.substr(6));
        
        // Idem, on extrait le premier mot pour le background (ex: "bg")
        // Mais dans DDLC, le nom complet est souvent "bg residential_day".
        // Si le deuxième mot est aussi une description d'image, on gère les deux premiers mots s'ils forment le nom du background.
        std::istringstream iss(remainder);
        std::string firstToken, secondToken;
        iss >> firstToken;
        
        if (firstToken == "bg") {
            iss >> secondToken;
            instr.arg1 = firstToken + "_" + secondToken; // Transforme "bg residential_day" en "bg_residential_day"
        } else {
            instr.arg1 = firstToken;
        }

        instr.arg2 = remainder;
        m_instructions.push_back(instr);
        return true;
    }
    return false;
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
    // play music "fichier"
    // play music t2              (identifiant nu, sans guillemets)
    // stop music fadeout 2.0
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
    // "with transition" seul sur sa ligne (souvent juste après show/scene/hide)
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

bool ScriptParser::TryParseShow(const ScriptParser::RawLine& line) {
    if (line.content.rfind("show ", 0) == 0) {
        Instruction instr;
        instr.op = OpCode::SHOW;
        instr.sourceLine = line.lineNumber;
        instr.indentLevel = line.indent;

        std::string remainder = Trim(line.content.substr(5));
        
        std::istringstream iss(remainder);
        std::string spriteName;
        iss >> spriteName; 

        instr.arg1 = spriteName; 
        instr.arg2 = remainder;  
        m_instructions.push_back(instr);
        return true;
    }
    return false;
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

    // On ne déclenche que sur "python:" exact (pas "init python:", traité ailleurs si besoin)
    if (line.content != "python:") return false;

    int blockIndent = line.indent;
    int firstLine = line.lineNumber;

    // On consomme toutes les lignes suivantes tant qu'elles sont plus indentées
    // que le "python:" lui-même -- c'est le corps du bloc.
    size_t j = index + 1;
    while (j < lines.size() && lines[j].indent > blockIndent) {
        j++;
    }
    int lastLine = (j > index + 1) ? lines[j - 1].lineNumber : firstLine;

    // Identifiant unique basé sur la ligne de départ : la VM/le code C++
    // pourra mapper "python_hook_L<firstLine>" vers une fonction écrite à la main.
    Instruction instr;
    instr.op = OpCode::PYTHON_HOOK;
    instr.arg1 = "python_hook_L" + std::to_string(firstLine);
    instr.sourceLine = firstLine;
    instr.indentLevel = blockIndent;

    // On garde le code source original en 'extra', une ligne par élément,
    // utile pour écrire le hook C++ correspondant sans devoir rouvrir le .rpy.
    for (size_t k = index + 1; k < j; k++) {
        instr.extra.push_back(lines[k].content);
    }
    instr.arg2 = "lines " + std::to_string(firstLine) + "-" + std::to_string(lastLine);

    m_instructions.push_back(instr);

    index = j - 1; // la boucle appelante fera index++, donc on se positionne juste avant j
    return true;
}

bool ScriptParser::TryParseMenuBlock(const std::vector<RawLine>& lines, size_t& index) {
    const RawLine& line = lines[index];
    if (line.content != "menu:") return false;

    int menuIndent = line.indent;

    // MENU_START
    Instruction start;
    start.op = OpCode::MENU_START;
    start.sourceLine = line.lineNumber;
    start.indentLevel = menuIndent;
    m_instructions.push_back(start);

    // On parcourt le contenu du bloc menu (lignes plus indentées que "menu:")
    size_t i = index + 1;
    static const std::regex reItem(R"RGX(^"((?:[^"\\]|\\.)*)":\s*$)RGX");
    static const std::regex reCaption(R"RGX(^"((?:[^"\\]|\\.)*)"\s*$)RGX");

    while (i < lines.size() && lines[i].indent > menuIndent) {
        const RawLine& cur = lines[i];
        std::smatch m;

        if (std::regex_match(cur.content, m, reItem)) {
            // Item cliquable : "texte":
            bool hasBody = (i + 1 < lines.size() && lines[i + 1].indent > cur.indent);

            Instruction item;
            item.op = hasBody ? OpCode::MENU_ITEM : OpCode::MENU_CAPTION;
            item.arg1 = m[1].str();
            item.sourceLine = cur.lineNumber;
            item.indentLevel = cur.indent;
            m_instructions.push_back(item);

            i++;

            if (hasBody) {
                int bodyIndent = lines[i].indent;
                while (i < lines.size() && lines[i].indent >= bodyIndent && lines[i].indent > cur.indent) {
                    if (TryParsePythonBlock(lines, i)) { i++; continue; }
                    ParseLine(lines[i]);
                    i++;
                }
            }
        } else if (std::regex_match(cur.content, m, reCaption)) {
            // Caption sans deux-points : "texte" -- texte affiché au-dessus des choix
            Instruction caption;
            caption.op = OpCode::MENU_CAPTION;
            caption.arg1 = m[1].str();
            caption.sourceLine = cur.lineNumber;
            caption.indentLevel = cur.indent;
            m_instructions.push_back(caption);
            i++;
        } else {
            // Ligne non reconnue dans le menu (rare) : on la parse normalement
            ParseLine(cur);
            i++;
        }
    }

    // MENU_END
    Instruction end;
    end.op = OpCode::MENU_END;
    end.sourceLine = (i < lines.size()) ? lines[i].lineNumber : line.lineNumber;
    end.indentLevel = menuIndent;
    m_instructions.push_back(end);

    index = i - 1; // la boucle appelante fera index++
    return true;
}

// ---------- Dispatcher principal ----------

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

    // Rien n'a matché : on ne plante pas, on log et on marque UNKNOWN.
    // Important pour DDLC vu la diversité des constructions (menu:, python:, etc.)
    // qu'on traitera dans des passes ultérieures.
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
        if (TryParseMenuBlock(lines, i))   continue;
        ParseLine(lines[i]);
    }

    InsertEndifMarkers(m_instructions);

    return m_instructions;
}

void ScriptParser::InsertEndifMarkers(std::vector<Instruction>& instructions) {
    // Pour chaque IF/ELIF/ELSE, on détermine où se termine son bloc de contenu :
    // la prochaine instruction dont l'indentation est <= à la sienne, SAUF si
    // cette instruction est un ELIF/ELSE à la même indentation (suite de chaîne,
    // pas un nouveau bloc -- pas de ENDIF entre les maillons d'un même if/elif/else).
    struct PendingEndif {
        size_t insertBeforeIndex; // index dans le vecteur ORIGINAL (avant insertion)
        int indentLevel;
        int sourceLine;
    };
    std::vector<PendingEndif> pending;

    for (size_t i = 0; i < instructions.size(); i++) {
        bool isConditionStart = (instructions[i].op == OpCode::IF ||
                                  instructions[i].op == OpCode::ELIF ||
                                  instructions[i].op == OpCode::ELSE);
        if (!isConditionStart) continue;

        int condIndent = instructions[i].indentLevel;

        size_t j = i + 1;
        while (j < instructions.size() && instructions[j].indentLevel > condIndent) {
            j++;
        }

        bool nextIsChainContinuation = false;
        if (j < instructions.size() && instructions[j].indentLevel == condIndent &&
            (instructions[j].op == OpCode::ELIF || instructions[j].op == OpCode::ELSE)) {
            nextIsChainContinuation = true;
        }

        if (!nextIsChainContinuation) {
            PendingEndif p;
            p.insertBeforeIndex = j;
            p.indentLevel = condIndent;
            p.sourceLine = (j < instructions.size()) ? instructions[j].sourceLine : instructions[i].sourceLine;
            pending.push_back(p);
        }
    }

    if (pending.empty()) return;

    std::sort(pending.begin(), pending.end(), [](const PendingEndif& a, const PendingEndif& b) {
        return a.insertBeforeIndex < b.insertBeforeIndex;
    });

    std::vector<Instruction> result;
    result.reserve(instructions.size() + pending.size());

    size_t pendingIdx = 0;
    for (size_t i = 0; i <= instructions.size(); i++) {
        while (pendingIdx < pending.size() && pending[pendingIdx].insertBeforeIndex == i) {
            Instruction endif;
            endif.op = OpCode::ENDIF;
            endif.sourceLine = pending[pendingIdx].sourceLine;
            endif.indentLevel = pending[pendingIdx].indentLevel;
            result.push_back(endif);
            pendingIdx++;
        }
        if (i < instructions.size()) {
            result.push_back(instructions[i]);
        }
    }

    instructions = result;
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
