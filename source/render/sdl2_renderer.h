#pragma once
#include "source/render/i_renderer.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h> // Ajout pour la gestion audio (.ogg)
#include <unordered_map>

class SDL2Renderer : public IRenderer {
public:
    SDL2Renderer() = default;
    ~SDL2Renderer() override { Shutdown(); }

    bool Init(int width, int height, const std::string& title) override;
    void BeginFrame() override;
    void EndFrame() override;
    void Shutdown() override;

    int  GetWidth()  const override { return m_width; }
    int  GetHeight() const override { return m_height; }

    void Clear(Color color) override;

    int  LoadTexture(const std::string& path) override;
    void DrawTexture(int textureId, const Rect& dst) override;
    void DrawTextureFull(int textureId) override;
    void UnloadTexture(int textureId) override;

    int  LoadFont(const std::string& path, int ptSize) override;
    void DrawText(int fontId, const std::string& text,
                  int x, int y, Color color, int wrapWidth = 0) override;
    void UnloadFont(int fontId) override;

    void DrawRect(const Rect& rect, Color color) override;

    bool PollEvents() override;
    bool IsKeyJustPressed(int keyCode) override;
    bool IsMouseClicked(int& outX, int& outY) override;

    // --- AUDIO ---
    void PlayMusic(const std::string& path) override;
    void StopMusic() override;

private:
    SDL_Window* m_window   = nullptr;
    SDL_Renderer* m_renderer = nullptr;
    int m_width  = 0;
    int m_height = 0;

    int m_nextTextureId = 1;
    int m_nextFontId    = 1;
    std::unordered_map<int, SDL_Texture*> m_textures;
    std::unordered_map<int, TTF_Font*>    m_fonts;

    bool m_quit         = false;
    bool m_mouseClicked = false;
    int  m_mouseX       = 0;
    int  m_mouseY       = 0;
    std::unordered_map<int, bool> m_justPressedKeys;

    // Instance de la musique SDL_mixer courante
    Mix_Music* m_currentMusic = nullptr; 
};
