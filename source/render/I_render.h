#pragma once
#include <string>
#include <cstdint>
#include <vector>

struct Color {
    uint8_t r, g, b, a;
    Color(uint8_t r, uint8_t g, uint8_t b, uint8_t a) : r(r), g(g), b(b), a(a) {}
    static Color Black()  { return {0,   0,   0,   255}; }
    static Color White()  { return {255, 255, 255, 255}; }
    static Color Clear()  { return {0,   0,   0,   0};   }
};

// Rectangle position + dimensions en pixels
struct Rect {
    int x, y, w, h;
};

// Interface que la VM utilise pour tout ce qui est visuel.
// Aucune dépendance à SDL2 ou à la WiiU ici.
class IRenderer {
public:
    virtual ~IRenderer() = default;

    // Cycle de rendu
    virtual bool Init(int width, int height, const std::string& title) = 0;
    virtual void BeginFrame() = 0;
    virtual void EndFrame() = 0;
    virtual void Shutdown() = 0;

    // Résolution de l'écran
    virtual int GetWidth()  const = 0;
    virtual int GetHeight() const = 0;

    // Fond uni
    virtual void Clear(Color color) = 0;

    // Sprites et backgrounds : charge une image depuis un chemin, retourne un ID
    virtual int  LoadTexture(const std::string& path) = 0;
    virtual void DrawTexture(int textureId, const Rect& dst) = 0;
    virtual void DrawTextureFull(int textureId) = 0; // remplit tout l'écran
    virtual void UnloadTexture(int textureId) = 0;

    // Rendu de texte (police + taille + couleur)
    virtual int  LoadFont(const std::string& path, int ptSize) = 0;
    virtual void DrawText(int fontId, const std::string& text,
                          int x, int y, Color color, int wrapWidth = 0) = 0;
    virtual void UnloadFont(int fontId) = 0;

    // Rectangle coloré (utile pour boîte de dialogue, fond semi-transparent, etc.)
    virtual void DrawRect(const Rect& rect, Color color) = 0;

    // Input : récupère les événements de cette frame
    // Retourne false si l'utilisateur veut quitter
    virtual bool PollEvents() = 0;
    virtual bool IsKeyJustPressed(int keyCode) = 0;
    virtual bool IsMouseClicked(int& outX, int& outY) = 0;
};
