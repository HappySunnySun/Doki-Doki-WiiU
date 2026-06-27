#pragma once
#include "source/render/i_renderer.h"
#include "source/render/sprite_compositor.h"
#include <string>
#include <vector>
#include <unordered_map>

struct ActiveSprite {
    std::vector<int> layerIds;
    int   xCenter  = 640;
    float zoom     = 0.80f;
    bool  hidden   = false;
    float alpha    = 1.0f;
    // Animation d'entrée (tcommon "on show")
    bool  animating   = false;
    float animElapsed = 0.f;
    float animDuration = 0.25f; // secondes
    int   startX  = 640;
    float startY  = 1.03f; // ypos relatif (1.0 = bas, 1.03 = légèrement hors écran)
    float currentY = 1.03f;
    float targetY  = 1.03f;
};

class GameScreen {
public:
    static constexpr int GAME_W      = 1280;
    static constexpr int GAME_H      = 720;
    static constexpr int DIALOGBOX_X = 40;
    static constexpr int DIALOGBOX_Y = 510;
    static constexpr int DIALOGBOX_W = 1200;
    static constexpr int DIALOGBOX_H = 185;
    static constexpr int NAMEBOX_X   = 42;
    static constexpr int NAMEBOX_Y   = 478;
    static constexpr int NAMEBOX_W   = 230;
    static constexpr int NAMEBOX_H   = 38;

    explicit GameScreen(IRenderer& renderer);
    ~GameScreen();

    bool Init(const std::string& assetsPath);
    void Shutdown();

    void SetBackground(const std::string& imageName);
    void ShowSprite(const std::string& spriteName);
    void HideSprite(const std::string& spriteName);
    void HideAllSprites();
    void SetDialogue(const std::string& who, const std::string& text);
    void ClearDialogue();
    void ShowChoices(const std::vector<std::string>& choices);
    void ClearChoices();
    int  GetHoveredChoice(int mouseX, int mouseY) const;

    // Transitions scène
    void StartFade(bool fadeOut, int durationMs = 300);
    bool IsFading() const { return m_fading; }

    // Historique
    void ToggleHistory();
    bool IsShowingHistory() const { return m_showHistory; }

    void Update(float deltaSeconds);
    void Render();

private:
    IRenderer&       m_renderer;
    std::string      m_assetsPath;
    SpriteCompositor m_compositor{"."};

    int m_fontDialogue = -1;
    int m_fontName     = -1;
    int m_fontChoice   = -1;
    int m_fontHistory  = -1;

    int m_texDialogBox  = -1;
    int m_texNameBox    = -1;
    int m_texChoiceIdle = -1;
    int m_texChoiceHov  = -1;

    int         m_currentBg = -1;
    std::string m_currentBgName;
    std::unordered_map<std::string, int> m_bgCache;
    std::unordered_map<std::string, int> m_textureCache;

    // Sprites actifs indexés par nom de personnage
    std::unordered_map<std::string, ActiveSprite> m_activeSprites;
    std::unordered_map<std::string, std::string>  m_lastSpriteCode;

    std::string m_dialogueWho;
    std::string m_dialogueText;
    bool m_hasDialogue = false;

    std::vector<std::string> m_choices;
    bool m_hasChoices = false;

    // Fondu scène
    bool  m_fading       = false;
    bool  m_fadeOut      = false;
    float m_fadeAlpha    = 0.f;
    float m_fadeDuration = 0.3f;
    float m_fadeElapsed  = 0.f;

    // Historique
    struct HistoryEntry { std::string who; std::string text; };
    std::vector<HistoryEntry> m_history;
    bool m_showHistory   = false;
    int  m_historyScroll = 0;

    int  LoadOrGetTexture(const std::string& relPath);
    int  LoadOrGetBg(const std::string& renPyName);
    ActiveSprite LoadCompositeSprite(const std::string& charName,
                                     const std::string& code,
                                     const SpritePosition& pos);
    void ParseSpriteFull(const std::string& full,
                         std::string& outChar,
                         std::string& outCode,
                         std::string& outPos) const;

    void RenderBackground();
    void RenderSprites();
    void RenderDialogueBox();
    void RenderChoices();
    void RenderFade();
    void RenderHistory();
};
