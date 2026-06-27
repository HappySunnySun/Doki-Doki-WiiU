#include <iostream>
#include "source/parser/script_parser.h"
#include "source/vm/script_vm.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <fichier.rpy> [label_de_depart]" << std::endl;
        return 1;
    }

    ScriptParser parser;
    auto instructions = parser.ParseFile(argv[1]);

    std::cout << "=== " << instructions.size() << " instructions parsées ===\n\n";

    ScriptVM vm;
    vm.LoadScript(instructions);

    std::cout << "\n=== Exécution ===\n";
    vm.Run();

    // Boucle simple : tant que la VM est en pause (attend un SAY), on simule
    // un appui sur "suivant" automatiquement, jusqu'à un certain nombre d'étapes
    // pour éviter une boucle infinie en cas de bug.
    int steps = 0;
    const int maxSteps = 100;
    while ((vm.IsPaused() || vm.IsWaitingForChoice()) && steps < maxSteps) {
        if (vm.IsWaitingForChoice()) {
            std::cout << "[TEST] Sélection automatique du choix 0 : '"
                      << vm.GetMenuChoices()[0] << "'\n";
            vm.SelectChoice(0);
        } else {
            vm.Next();
        }
        steps++;
    }

    if (steps >= maxSteps) {
        std::cout << "\n[TEST] Arrêt après " << maxSteps << " étapes (sécurité anti-boucle infinie)." << std::endl;
    }

    std::cout << "\n=== Variables finales ===\n";
    std::cout << "chapter = " << vm.GetVariable("chapter").ToString() << std::endl;

    return 0;
}
