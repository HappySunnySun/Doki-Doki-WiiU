#pragma once
#include <string>
#include <vector>
#include "instruction.h"

class ScriptParser {
public:
    // Parse un fichier .rpy et retourne la liste d'instructions linéarisées.
    std::vector<Instruction> ParseFile(const std::string& path);

    // Parse directement du texte (utile pour les tests unitaires).
    std::vector<Instruction> ParseSource(const std::string& source);

private:
    std::vector<Instruction> m_instructions;

    // Découpe le texte en lignes "logiques" : (indentation, contenu, numéro de ligne)
    struct RawLine {
        int indent;
        std::string content;
        int lineNumber;
    };
    std::vector<RawLine> Tokenize(const std::string& source);

    // Traite une ligne et pousse l'instruction correspondante.
    void ParseLine(const RawLine& line);

    // Détecte 'python:' et consomme toutes les lignes plus indentées qui suivent.
    // Retourne true si un bloc python a été traité (et avance 'index' en conséquence).
    bool TryParsePythonBlock(const std::vector<RawLine>& lines, size_t& index);
    bool TryParseMenuBlock(const std::vector<RawLine>& lines, size_t& index);

    // Post-traitement : insère les marqueurs ENDIF après chaque bloc conditionnel.
    void InsertEndifMarkers(std::vector<Instruction>& instructions);

    // Helpers de reconnaissance
    bool TryParseLabel(const RawLine& line);
    bool TryParseAssign(const RawLine& line);
    bool TryParseCall(const RawLine& line);
    bool TryParseJump(const RawLine& line);
    bool TryParseCondition(const RawLine& line);
    bool TryParseReturn(const RawLine& line);
    bool TryParseSay(const RawLine& line);
    bool TryParseScene(const RawLine& line);
    bool TryParseShow(const RawLine& line);
    bool TryParseHide(const RawLine& line);
    bool TryParseMusic(const RawLine& line);
    bool TryParseSound(const RawLine& line);
    bool TryParsePause(const RawLine& line);
    bool TryParseWithStandalone(const RawLine& line);

    static std::string Trim(const std::string& s);
    static int CountIndent(const std::string& rawLine);
};
