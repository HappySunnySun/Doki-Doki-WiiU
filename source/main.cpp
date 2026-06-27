#include <iostream>
#include <SDL2/SDL.h>
#include "source/parser/script_parser.h"
#include "source/vm/script_vm.h"
#include "source/render/sdl2_renderer.h"
#include "source/render/game_screen.h"

// Noms des personnages Ren'Py -> noms affichables
static std::string ResolveCharacterName(const std::string& id) {
    if (id == "m")  return "Monika";
    if (id == "s")  return "Sayori";
    if (id == "n")  return "Natsuki";
    if (id == "y")  return "Yuri";
    if (id == "mc") return ""; // le protagoniste n'a pas de namebox
    return id; // fallback : on affiche l'id brut
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <fichier.rpy> [assets_path]" << std::endl;
        std::cerr << "  assets_path : chemin vers le dossier assets/ (défaut: assets/)" << std::endl;
        return 1;
    }

    std::string scriptPath = argv[1];
    std::string assetsPath = (argc >= 3) ? argv[2] : "assets";

    // --- Parser ---
    ScriptParser parser;
    auto instructions = parser.ParseFile(scriptPath);
    if (instructions.empty()) {
        std::cerr << "Erreur : impossible de parser " << scriptPath << std::endl;
        return 1;
    }
    std::cout << "[Main] " << instructions.size() << " instructions parsées." << std::endl;

    // --- Renderer SDL2 ---
    SDL2Renderer renderer;
    if (!renderer.Init(GameScreen::GAME_W, GameScreen::GAME_H, "Doki Doki WiiU Port")) {
        return 1;
    }

    // --- Écran de jeu ---
    GameScreen screen(renderer);
    if (!screen.Init(assetsPath)) {
        std::cerr << "[Main] Erreur d'initialisation du GameScreen." << std::endl;
        // On continue quand même sans textures (le jeu sera en mode "boîtes colorées")
    }

    // --- VM ---
    ScriptVM vm;
    vm.LoadScript(instructions);

    // Lance l'exécution jusqu'au premier SAY ou MENU
    vm.Run();

    // --- Boucle principale ---
    bool running = true;
    while (running) {
        renderer.BeginFrame();

        // Gestion des événements
        if (!renderer.PollEvents()) {
            running = false;
            break;
        }

        // Espace ou clic gauche -> avancer dans le dialogue
        int mx, my;
        bool clicked = renderer.IsMouseClicked(mx, my);
        bool spacePressed = renderer.IsKeyJustPressed(SDLK_SPACE);
        bool enterPressed = renderer.IsKeyJustPressed(SDLK_RETURN);

        if (vm.IsPaused() && !vm.IsWaitingForChoice()) {
            // Dialogue en attente : n'importe quel clic ou espace avance
            if (clicked || spacePressed || enterPressed) {
                vm.Next();
            }
        } else if (vm.IsWaitingForChoice()) {
            // Menu en attente : on détecte quel choix est cliqué
            if (clicked) {
                int choice = screen.GetHoveredChoice(mx, my);
                if (choice >= 0) {
                    screen.ClearChoices();
                    vm.SelectChoice(choice);
                }
            }
        } else {
            // La VM a fini ou plante -- on arrête
            if (spacePressed || enterPressed) running = false;
        }

        // Synchronisation VM -> GameScreen
        // On remet à jour l'écran à chaque frame selon l'état courant de la VM.
        // Plutôt qu'un callback complexe, la VM expose son état via GetVariable()
        // pour les commandes visuelles.
        // (Pour l'instant on garde le dialogue courant via la VM directement)

        // Rendu
        screen.Render();
        renderer.EndFrame();
    }

    screen.Shutdown();
    renderer.Shutdown();
    return 0;
}
