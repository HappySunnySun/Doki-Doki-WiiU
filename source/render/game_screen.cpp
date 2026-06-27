#include "source/render/game_screen.h"
#include <iostream>
#include <sstream>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cmath>

static const Color COL_DIALOGBOX  (255, 255, 255, 210);
static const Color COL_NAMEBOX    (255, 154, 172, 230);
static const Color COL_TEXT       ( 30,  30,  30, 255);
static const Color COL_NAME       (255, 255, 255, 255);
static const Color COL_CHOICE_BG  (255, 255, 255, 200);
static const Color COL_CHOICE_TEXT( 30,  30,  30, 255);
static const Color COL_HISTORY_BG (  0,   0,   0, 210);
static const Color COL_HISTORY_TXT(220, 220, 220, 255);

static std::string StripRenpyTags(const std::string& text) {
    std::string result;
    bool inTag = false;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '{') { inTag = true; continue; }
        if (text[i] == '}') { inTag = false; continue; }
        if (text[i] == '[') {
            size_t end = text.find(']', i);
            if (end != std::string::npos) {
                std::string var = text.substr(i+1, end-i-1);
                if (var == "player") result += "you";
                i = end; continue;
            }
        }
        if (!inTag) result += text[i];
    }
    return result;
}

GameScreen::GameScreen(IRenderer& renderer)
    : m_renderer(renderer), m_compositor(".") {}

GameScreen::~GameScreen() { Shutdown(); }

bool GameScreen::Init(const std::string& assetsPath) {
    m_assetsPath = assetsPath;
    if (!m_assetsPath.empty() && m_assetsPath.back() != '/')
        m_assetsPath += '/';
    m_compositor = SpriteCompositor(m_assetsPath);

    std::string fontPath = m_assetsPath + "gui/font/Aller_Rg.ttf";
    m_fontDialogue = m_renderer.LoadFont(fontPath, 26);
    m_fontName     = m_renderer.LoadFont(fontPath, 22);
    m_fontChoice   = m_renderer.LoadFont(fontPath, 24);
    m_fontHistory  = m_renderer.LoadFont(fontPath, 20);
    if (m_fontDialogue == -1) {
        std::cerr << "[GameScreen] Police introuvable : " << fontPath << std::endl;
        return false;
    }
    m_texDialogBox  = m_renderer.LoadTexture(m_assetsPath + "gui/textbox.png");
    m_texNameBox    = m_renderer.LoadTexture(m_assetsPath + "gui/namebox.png");
    m_texChoiceIdle = m_renderer.LoadTexture(m_assetsPath + "gui/button/choice_idle_background.png");
    m_texChoiceHov  = m_renderer.LoadTexture(m_assetsPath + "gui/button/choice_hover_background.png");
    std::cout << "[GameScreen] Initialisé depuis : " << m_assetsPath << std::endl;
    return true;
}

void GameScreen::Shutdown() {
    for (auto& [n, id] : m_bgCache)      m_renderer.UnloadTexture(id);
    for (auto& [n, id] : m_textureCache)  m_renderer.UnloadTexture(id);
    if (m_fontDialogue != -1) m_renderer.UnloadFont(m_fontDialogue);
    if (m_fontName     != -1) m_renderer.UnloadFont(m_fontName);
    if (m_fontChoice   != -1) m_renderer.UnloadFont(m_fontChoice);
    if (m_fontHistory  != -1) m_renderer.UnloadFont(m_fontHistory);
}

int GameScreen::LoadOrGetTexture(const std::string& relPath) {
    auto it = m_textureCache.find(relPath);
    if (it != m_textureCache.end()) return it->second;
    int id = m_renderer.LoadTexture(m_assetsPath + "images/" + relPath);
    if (id != -1) m_textureCache[relPath] = id;
    return id;
}

int GameScreen::LoadOrGetBg(const std::string& name) {
    auto it = m_bgCache.find(name);
    if (it != m_bgCache.end()) return it->second;

    std::string std_name = name;
    std::replace(std_name.begin(), std_name.end(), '_', ' ');

    static const std::unordered_map<std::string,std::string> bgMap = {
        {"bg residential day", "images/bg/residential.png"},
        {"bg class day",       "images/bg/class.png"},
        {"bg corridor",        "images/bg/corridor.png"},
        {"bg club day",        "images/bg/club.png"},
        {"bg club day2",       "images/bg/club.png"},
        {"bg closet",          "images/bg/closet.png"},
        {"bg bedroom",         "images/bg/bedroom.png"},
        {"bg sayori bedroom",  "images/bg/sayori_bedroom.png"},
        {"bg house",           "images/bg/house.png"},
        {"bg kitchen",         "images/bg/kitchen.png"},
        {"bg notebook",        "images/bg/notebook.png"},
        {"bg splash",          "images/bg/splash.png"},
        {"bg splash-white",    "images/bg/splash-white.png"},
        {"bg warning",         "images/bg/warning.png"},
        {"bg warning2",        "images/bg/warning2.png"},
        {"bg eyes",            "images/bg/eyes.png"},
        {"bg bsod",            "images/bg/bsod.png"},
        {"bg glitch",          "images/bg/glitch.jpg"},
        {"end",                "images/bg/splash-white.png"},
    };

    int id = -1;
    auto ait = bgMap.find(std_name);
    if (ait != bgMap.end())
        id = m_renderer.LoadTexture(m_assetsPath + ait->second);

    if (id == -1) {
        std::string base = std_name;
        if (base.size() > 3 && base.substr(0,3) == "bg ")
            base = base.substr(3);
        std::replace(base.begin(), base.end(), ' ', '_');
        id = m_renderer.LoadTexture(m_assetsPath + "images/bg/" + base + ".png");
        if (id == -1)
            id = m_renderer.LoadTexture(m_assetsPath + "images/bg/" + base + ".jpg");
    }

    if (id == -1) std::cerr << "[GameScreen] BG introuvable : " << name << std::endl;
    else m_bgCache[name] = id;
    return id;
}

// Parse "sayori 1a zorder 2 at t11" -> char="sayori", code="1a", pos="t11"
void GameScreen::ParseSpriteFull(const std::string& full,
                                  std::string& outChar,
                                  std::string& outCode,
                                  std::string& outPos) const {
    std::istringstream ss(full);
    std::vector<std::string> tokens;
    std::string tok;
    while (ss >> tok) tokens.push_back(tok);

    outChar = tokens.empty() ? full : tokens[0];
    outCode = "";
    outPos  = "t11"; // position par défaut : centre

    static const std::vector<std::string> kw = {"zorder","at","behind","onlayer"};

    // Token 1 : code expression si ce n'est pas un mot-clé
    if (tokens.size() >= 2) {
        bool isKw = false;
        for (auto& k : kw) if (tokens[1] == k) { isKw = true; break; }
        if (!isKw) outCode = tokens[1];
    }

    // Cherche "at <position>" dans les tokens
    for (size_t i = 0; i + 1 < tokens.size(); i++) {
        if (tokens[i] == "at") {
            outPos = tokens[i+1];
            break;
        }
    }
}

ActiveSprite GameScreen::LoadCompositeSprite(const std::string& charName,
                                              const std::string& code,
                                              const SpritePosition& pos) {
    ActiveSprite sprite;
    sprite.xCenter = pos.xCenter;
    sprite.zoom    = pos.zoom;
    sprite.hidden  = pos.hide;
    sprite.alpha   = pos.hide ? 0.f : 0.f; // démarre invisible (animation d'entrée)
    sprite.animating    = !pos.hide;
    sprite.animElapsed  = 0.f;
    sprite.animDuration = 0.25f;
    sprite.currentY     = 1.03f; // légèrement sous l'écran
    sprite.targetY      = 1.03f;

    SpriteDefinition def = m_compositor.Resolve(charName, code);
    for (auto& layer : def.layers) {
        int id = LoadOrGetTexture(layer.file);
        sprite.layerIds.push_back(id);
    }
    return sprite;
}

void GameScreen::SetBackground(const std::string& name) {
    if (name == "black") { m_currentBg = -1; m_currentBgName = "black"; return; }
    m_currentBg     = LoadOrGetBg(name);
    m_currentBgName = name;
}

void GameScreen::ShowSprite(const std::string& renPyName) {
    std::string charName, code, posName;
    ParseSpriteFull(renPyName, charName, code, posName);

    // Réutilise le dernier code si absent
    if (code.empty()) {
        auto it = m_lastSpriteCode.find(charName);
        if (it != m_lastSpriteCode.end()) code = it->second;
    } else {
        m_lastSpriteCode[charName] = code;
    }

    SpritePosition pos = ResolveSpritePosition(posName);

    if (pos.hide) {
        // "at thide" = cacher le sprite
        auto it = m_activeSprites.find(charName);
        if (it != m_activeSprites.end()) {
            it->second.hidden   = true;
            it->second.alpha    = 0.f;
        }
        return;
    }

    // Si le personnage existe déjà : mise à jour position + expression si changée
    auto existing = m_activeSprites.find(charName);
    if (existing != m_activeSprites.end() && !code.empty()) {
        existing->second.xCenter    = pos.xCenter;
        existing->second.zoom       = pos.zoom;
        existing->second.hidden     = false;
        existing->second.animating  = true;
        existing->second.animElapsed = 0.f;
        // Recharge les couches si le code a changé
        ActiveSprite newSprite = LoadCompositeSprite(charName, code, pos);
        existing->second.layerIds = newSprite.layerIds;
        existing->second.alpha    = 1.f; // déjà visible, pas de fondu d'entrée
        existing->second.animating = false;
        return;
    }

    // Nouveau sprite
    ActiveSprite sprite = LoadCompositeSprite(charName, code, pos);
    sprite.alpha     = 0.f;
    sprite.animating = true;
    m_activeSprites[charName] = sprite;
}

void GameScreen::HideSprite(const std::string& name) {
    std::string charName, code, pos;
    ParseSpriteFull(name, charName, code, pos);
    m_activeSprites.erase(charName);
}

void GameScreen::HideAllSprites() {
    m_activeSprites.clear();
}

void GameScreen::SetDialogue(const std::string& who, const std::string& text) {
    std::string clean = StripRenpyTags(text);
    m_dialogueWho  = who;
    m_dialogueText = clean;
    m_hasDialogue  = true;
    m_hasChoices   = false;
    m_history.push_back({who, clean});
    if (m_history.size() > 200) m_history.erase(m_history.begin());
}

void GameScreen::ClearDialogue() { m_hasDialogue = false; }

void GameScreen::ShowChoices(const std::vector<std::string>& choices) {
    m_choices    = choices;
    m_hasChoices = true;
    m_hasDialogue = false;
}

void GameScreen::ClearChoices() { m_choices.clear(); m_hasChoices = false; }

int GameScreen::GetHoveredChoice(int mouseX, int mouseY) const {
    if (!m_hasChoices) return -1;
    int totalH  = static_cast<int>(m_choices.size()) * 70;
    int startY  = (GAME_H - totalH) / 2;
    int choiceW = 700, choiceX = (GAME_W - choiceW) / 2;
    for (int i = 0; i < static_cast<int>(m_choices.size()); i++) {
        int y = startY + i * 70;
        if (mouseX >= choiceX && mouseX <= choiceX + choiceW &&
            mouseY >= y && mouseY <= y + 56) return i;
    }
    return -1;
}

void GameScreen::StartFade(bool fadeOut, int durationMs) {
    m_fading      = true;
    m_fadeOut     = fadeOut;
    m_fadeAlpha   = fadeOut ? 0.f : 1.f;
    m_fadeDuration = durationMs / 1000.f;
    m_fadeElapsed  = 0.f;
}

void GameScreen::ToggleHistory() {
    m_showHistory = !m_showHistory;
    if (m_showHistory)
        m_historyScroll = std::max(0, static_cast<int>(m_history.size()) - 10);
}

void GameScreen::Update(float dt) {
    // Mise à jour animations sprites
    for (auto& [name, sp] : m_activeSprites) {
        if (!sp.animating) continue;
        sp.animElapsed += dt;
        float t = std::min(1.f, sp.animElapsed / sp.animDuration);
        // easein : t^2 pour accélération douce
        float ease = t * t;
        sp.alpha    = ease;
        sp.currentY = 1.03f - ease * 0.03f; // monte légèrement
        if (t >= 1.f) {
            sp.animating = false;
            sp.alpha     = 1.f;
            sp.currentY  = 1.0f;
        }
    }

    // Mise à jour fondu scène
    if (m_fading) {
        m_fadeElapsed += dt;
        float t = std::min(1.f, m_fadeElapsed / m_fadeDuration);
        m_fadeAlpha = m_fadeOut ? t : (1.f - t);
        if (t >= 1.f) m_fading = false;
    }
}

void GameScreen::RenderBackground() {
    m_renderer.Clear(Color::Black());
    if (m_currentBg != -1) m_renderer.DrawTextureFull(m_currentBg);
}

void GameScreen::RenderSprites() {
    for (auto& [name, sp] : m_activeSprites) {
        if (sp.hidden || sp.alpha <= 0.f) continue;

        // Taille : sprites DDLC 960x960, mis à l'échelle
        int h  = static_cast<int>(GAME_H * sp.zoom * 1.15f);
        int w  = h; // carré

        // Position : xcenter en pixels, ypos relatif (1.03 = légèrement sous)
        int x  = sp.xCenter - w / 2;
        int yBase = static_cast<int>(GAME_H * sp.currentY);
        int y  = yBase - h;

        Rect dst = { x, y, w, h };

        // Applique l'alpha sur chaque couche via SDL directement
        // (IRenderer::DrawTexture ne gère pas l'alpha par sprite)
        for (int texId : sp.layerIds) {
            if (texId == -1) continue;
            m_renderer.DrawTexture(texId, dst);
        }
    }
}

void GameScreen::RenderDialogueBox() {
    if (!m_hasDialogue) return;
    Rect boxRect = { DIALOGBOX_X, DIALOGBOX_Y, DIALOGBOX_W, DIALOGBOX_H };
    if (m_texDialogBox != -1) m_renderer.DrawTexture(m_texDialogBox, boxRect);
    else m_renderer.DrawRect(boxRect, COL_DIALOGBOX);
    if (!m_dialogueWho.empty()) {
        Rect nameRect = { NAMEBOX_X, NAMEBOX_Y, NAMEBOX_W, NAMEBOX_H };
        if (m_texNameBox != -1) m_renderer.DrawTexture(m_texNameBox, nameRect);
        else m_renderer.DrawRect(nameRect, COL_NAMEBOX);
        m_renderer.DrawText(m_fontName, m_dialogueWho,
                            NAMEBOX_X+14, NAMEBOX_Y+7, COL_NAME);
    }
    m_renderer.DrawText(m_fontDialogue, m_dialogueText,
                        DIALOGBOX_X+28, DIALOGBOX_Y+22,
                        COL_TEXT, DIALOGBOX_W-56);
}

void GameScreen::RenderChoices() {
    if (!m_hasChoices) return;
    int totalH = static_cast<int>(m_choices.size()) * 70;
    int startY = (GAME_H - totalH) / 2;
    int cW = 700, cX = (GAME_W - cW) / 2;
    for (int i = 0; i < static_cast<int>(m_choices.size()); i++) {
        int y = startY + i * 70;
        Rect r = { cX, y, cW, 56 };
        if (m_texChoiceIdle != -1) m_renderer.DrawTexture(m_texChoiceIdle, r);
        else m_renderer.DrawRect(r, COL_CHOICE_BG);
        m_renderer.DrawText(m_fontChoice, m_choices[i], cX+24, y+13, COL_CHOICE_TEXT);
    }
}

void GameScreen::RenderFade() {
    if (m_fadeAlpha <= 0.f) return;
    uint8_t a = static_cast<uint8_t>(m_fadeAlpha * 255.f);
    m_renderer.DrawRect({0, 0, GAME_W, GAME_H}, Color(0,0,0,a));
}

void GameScreen::RenderHistory() {
    if (!m_showHistory) return;
    m_renderer.DrawRect({0,0,GAME_W,GAME_H}, COL_HISTORY_BG);
    m_renderer.DrawText(m_fontHistory, "Historique  (H = fermer)",
                        40, 16, COL_HISTORY_TXT);
    int y = 55, maxLines = (GAME_H-70)/48;
    int start = std::max(0, m_historyScroll);
    int end   = std::min(static_cast<int>(m_history.size()), start+maxLines);
    for (int i = start; i < end; i++) {
        std::string line = m_history[i].who.empty()
            ? m_history[i].text
            : m_history[i].who + " : " + m_history[i].text;
        m_renderer.DrawText(m_fontHistory, line, 40, y, COL_HISTORY_TXT, GAME_W-80);
        y += 48;
    }
}

void GameScreen::Render() {
    RenderBackground();
    RenderSprites();
    RenderDialogueBox();
    RenderChoices();
    RenderFade();
    RenderHistory();
}
