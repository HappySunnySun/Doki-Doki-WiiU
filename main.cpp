#include <iostream>
#include <unordered_map>
#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include "source/parser/script_parser.h"
#include "source/vm/script_vm.h"
#include "source/render/sdl2_renderer.h"
#include "source/render/game_screen.h"

static std::string ResolveCharacterName(const std::string& id) {
    if (id == "m")  return "Monika";
    if (id == "s")  return "Sayori";
    if (id == "n")  return "Natsuki";
    if (id == "y")  return "Yuri";
    if (id == "mc") return "";
    return id;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <fichier.rpy> [assets_path]" << std::endl;
        return 1;
    }
    std::string scriptPath = argv[1];
    std::string assetsPath = (argc >= 3) ? argv[2] : "assets";
    if (!assetsPath.empty() && assetsPath.back() != '/') assetsPath += '/';

    ScriptParser parser;
    auto instructions = parser.ParseFile(scriptPath);
    if (instructions.empty()) { std::cerr << "Erreur parsing" << std::endl; return 1; }
    std::cout << "[Main] " << instructions.size() << " instructions." << std::endl;

    SDL2Renderer renderer;
    if (!renderer.Init(GameScreen::GAME_W, GameScreen::GAME_H, "Doki Doki WiiU Port"))
        return 1;

    Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048);
    Mix_Music* currentMusic = nullptr;

    GameScreen screen(renderer);
    if (!screen.Init(assetsPath)) return 1;

    ScriptVM vm;
    VMCallbacks cb;

    cb.onSay = [&](const std::string& who, const std::string& text) {
        screen.SetDialogue(ResolveCharacterName(who), text);
    };
    cb.onScene = [&](const std::string& name) {
        screen.StartFade(true, 200);
        screen.HideAllSprites();
        screen.SetBackground(name);
        screen.ClearDialogue();
        screen.StartFade(false, 200);
    };
    cb.onShow = [&](const std::string& name) {
        screen.ShowSprite(name);
    };
    cb.onHide = [&](const std::string& name) {
        screen.HideSprite(name);
    };
    cb.onPlayMusic = [&](const std::string& name) {
        static const std::unordered_map<std::string,std::string> mus = {
            {"t1","bgm/1.ogg"},{"t2","bgm/2.ogg"},{"t3","bgm/3.ogg"},
            {"t4","bgm/4.ogg"},{"t5","bgm/5.ogg"},{"t6","bgm/6.ogg"},
            {"t6g","bgm/6g.ogg"},{"t6r","bgm/6r.ogg"},{"t6s","bgm/6s.ogg"},
            {"t7","bgm/7.ogg"},{"t7g","bgm/7g.ogg"},{"t8","bgm/8.ogg"},
            {"t9","bgm/9.ogg"},{"t9g","bgm/9g.ogg"},{"t10","bgm/10.ogg"},
            {"t10y","bgm/10-yuri.ogg"},{"td","bgm/d.ogg"},
            {"g1","bgm/g1.ogg"},{"g2","bgm/g2.ogg"},{"m1","bgm/m1.ogg"},
            {"ghostmenu","bgm/ghostmenu.ogg"},
        };
        auto it = mus.find(name);
        std::string path = assetsPath + (it != mus.end() ? it->second : "bgm/"+name+".ogg");
        if (currentMusic) { Mix_HaltMusic(); Mix_FreeMusic(currentMusic); currentMusic=nullptr; }
        currentMusic = Mix_LoadMUS(path.c_str());
        if (currentMusic) Mix_PlayMusic(currentMusic, -1);
        else std::cerr << "[Audio] Introuvable : " << path << std::endl;
    };
    cb.onStopMusic = [&]() {
        if (currentMusic) { Mix_HaltMusic(); Mix_FreeMusic(currentMusic); currentMusic=nullptr; }
    };

    vm.SetCallbacks(cb);
    vm.LoadScript(instructions);
    vm.Run();

    bool running  = true;
    Uint32 lastMs = SDL_GetTicks();

    while (running) {
        Uint32 now = SDL_GetTicks();
        float  dt  = (now - lastMs) / 1000.f;
        lastMs     = now;

        renderer.BeginFrame();
        if (!renderer.PollEvents()) { running = false; break; }

        if (renderer.IsKeyJustPressed(SDLK_h))
            screen.ToggleHistory();

        if (!screen.IsShowingHistory()) {
            int mx, my;
            bool clicked = renderer.IsMouseClicked(mx, my);
            bool space   = renderer.IsKeyJustPressed(SDLK_SPACE);
            bool enter   = renderer.IsKeyJustPressed(SDLK_RETURN);

            if (vm.IsWaitingForChoice()) {
                if (clicked) {
                    int choice = screen.GetHoveredChoice(mx, my);
                    if (choice >= 0) { screen.ClearChoices(); vm.SelectChoice(choice); }
                }
            } else if (vm.IsPaused()) {
                if (clicked || space || enter) { screen.ClearDialogue(); vm.Next(); }
            } else {
                if (space || enter || clicked) running = false;
            }
        }

        screen.Update(dt);
        screen.Render();
        renderer.EndFrame();
    }

    if (currentMusic) { Mix_HaltMusic(); Mix_FreeMusic(currentMusic); }
    Mix_CloseAudio();
    screen.Shutdown();
    renderer.Shutdown();
    return 0;
}
