#include <iostream>
#include <iomanip>
#include "source/parser/script_parser.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <fichier.rpy>" << std::endl;
        return 1;
    }

    ScriptParser parser;
    auto instructions = parser.ParseFile(argv[1]);

    std::cout << "=== " << instructions.size() << " instructions générées ===\n\n";

    int unknownCount = 0;

    for (const auto& instr : instructions) {
        std::cout << "L" << std::setw(4) << instr.sourceLine << " "
                  << "[indent " << std::setw(2) << instr.indentLevel << "] "
                  << std::setw(12) << OpCodeToString(instr.op) << "  ";

        if (!instr.arg1.empty()) std::cout << "arg1='" << instr.arg1 << "' ";
        if (!instr.arg2.empty()) std::cout << "arg2='" << instr.arg2 << "' ";

        std::cout << "\n";

        if (instr.op == OpCode::UNKNOWN) unknownCount++;
    }

    std::cout << "\n=== Résumé ===\n";
    std::cout << "Total instructions : " << instructions.size() << "\n";
    std::cout << "Non reconnues (UNKNOWN) : " << unknownCount << "\n";

    return 0;
}
