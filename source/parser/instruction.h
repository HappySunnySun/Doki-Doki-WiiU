#pragma once
#include <string>
#include <vector>

// Tous les opcodes que notre VM saura exécuter.
// Volontairement minimal : on ne couvre que ce qui apparaît dans les
// scripts narratifs (script.rpy, script-ch*.rpy), pas le langage
// d'écrans (screens.rpy) qui est codé en dur côté C++.
enum class OpCode {
    LABEL,        // label nom: / label nom(arg=val):
    ASSIGN,       // $ var = expr
    CALL,         // call nom / call nom(args)
    JUMP,         // jump nom
    IF,           // if expr:
    ELIF,         // elif expr:
    ELSE,         // else:
    ENDIF,        // marqueur de fin de bloc conditionnel (généré par le parser)
    RETURN,       // return
    SAY,          // "texte"  ou  perso "texte"
    MENU_START,   // menu:
    MENU_ITEM,    // "texte": (choix cliquable, suivi d'un bloc d'action)
    MENU_CAPTION, // "texte": (texte d'intro du menu, pas cliquable -- pas de bloc d'action)
    MENU_END,     // marqueur de fin de menu (généré en post-traitement comme ENDIF)
    SCENE,        // scene nom [with transition]
    SHOW,         // show nom [with transition]
    HIDE,         // hide nom
    PLAY_MUSIC,   // play music "fichier"
    STOP_MUSIC,   // stop music [fadeout X]
    PLAY_SOUND,   // play sound "fichier"
    PAUSE,        // pause X
    WITH_TRANSITION, // with nom_transition (seul sur sa ligne)
    PYTHON_HOOK,  // python: ...  -> remplacé par un hook C++ nommé
    UNKNOWN       // tout ce qui n'est pas encore géré (on le log, on ne plante pas)
};

struct Instruction {
    OpCode op = OpCode::UNKNOWN;
    std::string arg1;                  // ex: nom de label, nom de perso, nom d'image
    std::string arg2;                  // ex: texte du dialogue, valeur d'expression
    std::vector<std::string> extra;    // arguments additionnels (params d'appel, etc.)
    int sourceLine = 0;                // ligne d'origine dans le .rpy, pour debug
    int indentLevel = 0;                // niveau d'indentation d'origine
};

inline const char* OpCodeToString(OpCode op) {
    switch (op) {
        case OpCode::LABEL:       return "LABEL";
        case OpCode::ASSIGN:      return "ASSIGN";
        case OpCode::CALL:        return "CALL";
        case OpCode::JUMP:        return "JUMP";
        case OpCode::IF:          return "IF";
        case OpCode::ELIF:        return "ELIF";
        case OpCode::ELSE:        return "ELSE";
        case OpCode::ENDIF:       return "ENDIF";
        case OpCode::RETURN:      return "RETURN";
        case OpCode::SAY:         return "SAY";
        case OpCode::MENU_START:   return "MENU_START";
        case OpCode::MENU_ITEM:    return "MENU_ITEM";
        case OpCode::MENU_CAPTION: return "MENU_CAPTION";
        case OpCode::MENU_END:     return "MENU_END";
        case OpCode::SCENE:       return "SCENE";
        case OpCode::SHOW:        return "SHOW";
        case OpCode::HIDE:        return "HIDE";
        case OpCode::PLAY_MUSIC:  return "PLAY_MUSIC";
        case OpCode::STOP_MUSIC:  return "STOP_MUSIC";
        case OpCode::PLAY_SOUND:  return "PLAY_SOUND";
        case OpCode::PAUSE:       return "PAUSE";
        case OpCode::WITH_TRANSITION: return "WITH_TRANSITION";
        case OpCode::PYTHON_HOOK: return "PYTHON_HOOK";
        default:                  return "UNKNOWN";
    }
}
