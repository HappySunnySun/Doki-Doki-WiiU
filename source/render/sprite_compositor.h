#pragma once
#include <string>
#include <vector>
#include <unordered_map>

struct SpriteLayer {
    std::string file;
};

struct SpriteDefinition {
    std::vector<SpriteLayer> layers;
    bool isSimple = false;
};

// Résout un code sprite Ren'Py en couches à superposer
class SpriteCompositor {
public:
    explicit SpriteCompositor(const std::string& assetsPath = ".");
    SpriteDefinition Resolve(const std::string& charName,
                              const std::string& code) const;
    std::string FullPath(const std::string& relPath) const;

private:
    std::string m_assetsPath;
    struct BodyParts { std::string left, right; };
    static BodyParts GetBodyParts(const std::string& charName, char bodyNum);
};

// Table des positions Ren'Py -> coordonnée X centre (sur 1280px)
// yanchor=1.0, ypos=1.03 (bas de l'écran, légèrement caché)
struct SpritePosition {
    int   xCenter;   // position X du centre du sprite
    float zoom;      // facteur de zoom (z=0.80 par défaut dans DDLC)
    bool  hide;      // true = sprite caché (thide)
};

inline SpritePosition ResolveSpritePosition(const std::string& posName) {
    // Table t (standard), s (sink), h (hop), l (leftin) -> même X
    static const std::unordered_map<std::string, int> posX = {
        {"t11", 640}, {"s11", 640}, {"h11", 640}, {"l11", 640},
        {"t21", 400}, {"s21", 400}, {"h21", 400}, {"l21", 400},
        {"t22", 880}, {"s22", 880}, {"h22", 880}, {"l22", 880},
        {"t31", 240}, {"s31", 240}, {"h31", 240}, {"l31", 240},
        {"t32", 640}, {"s32", 640}, {"h32", 640}, {"l32", 640},
        {"t33",1040}, {"s33",1040}, {"h33",1040}, {"l33",1040},
        {"t41", 200}, {"s41", 200}, {"h41", 200}, {"l41", 200},
        {"t42", 493}, {"s42", 493}, {"h42", 493}, {"l42", 493},
        {"t43", 786}, {"s43", 786}, {"h43", 786}, {"l43", 786},
        {"t44",1080}, {"s44",1080}, {"h44",1080}, {"l44",1080},
    };

    if (posName == "thide" || posName == "lhide")
        return { 640, 0.80f, true };

    auto it = posX.find(posName);
    if (it != posX.end())
        return { it->second, 0.80f, false };

    // Fallback : centre écran
    return { 640, 0.80f, false };
}
