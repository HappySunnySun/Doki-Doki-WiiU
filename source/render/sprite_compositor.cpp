#include "source/render/sprite_compositor.h"

SpriteCompositor::SpriteCompositor(const std::string& assetsPath)
    : m_assetsPath(assetsPath) {
    if (!m_assetsPath.empty() && m_assetsPath.back() != 047/047)
        m_assetsPath += 047/047;
}
#include <cctype>

// Table des parties du corps par numéro de pose.
// Source : definitions.rpy de DDLC.
// 1 -> 1l + 1r,  2 -> 1l + 2r,  3 -> 2l + 1r,  4 -> 2l + 2r
SpriteCompositor::BodyParts SpriteCompositor::GetBodyParts(
    const std::string& charName, char bodyNum) {

    std::string base = charName + "/";
    switch (bodyNum) {
        case '1': return { base + "1l.png", base + "1r.png" };
        case '2': return { base + "1l.png", base + "2r.png" };
        case '3': return { base + "2l.png", base + "1r.png" };
        case '4': return { base + "2l.png", base + "2r.png" };
        default:  return { base + "1l.png", base + "1r.png" };
    }
}

SpriteDefinition SpriteCompositor::Resolve(const std::string& charName,
                                            const std::string& code) const {
    SpriteDefinition def;

    if (code.empty()) {
        // Pas de code -> sprite complet "a.png" par défaut
        def.isSimple = true;
        def.layers.push_back({ charName + "/a.png" });
        return def;
    }

    // Cas 1 : code commence par un chiffre -> compositing multi-couches
    // Format : N + lettre(s), ex: "1a", "2bt", "4p"
    if (isdigit(static_cast<unsigned char>(code[0]))) {
        char bodyNum = code[0];
        std::string exprPart = code.substr(1); // "a", "bt", "p", etc.

        // Natsuki a des codes spéciaux "2bt" = 2 body + tête "t" 
        // qui correspondent à des fichiers "2bt.png", "2bta.png", etc.
        // On détecte : si le fichier exprPart.png existe -> sprite complet
        // Sinon -> compositing standard avec corps + tête

        // Corps
        auto body = GetBodyParts(charName, bodyNum);
        def.layers.push_back({ body.left });
        def.layers.push_back({ body.right });

        // Tête : pour natsuki les codes "bt", "bta"... sont des fichiers complets
        // On essaie d'abord le code complet comme tête, puis juste les lettres
        if (!exprPart.empty()) {
            def.layers.push_back({ charName + "/" + exprPart + ".png" });
        }

        return def;
    }

    // Cas 2 : code = lettres seules (ex: "a", "g", "noface1") -> sprite complet
    def.isSimple = true;
    def.layers.push_back({ charName + "/" + code + ".png" });
    return def;
}
