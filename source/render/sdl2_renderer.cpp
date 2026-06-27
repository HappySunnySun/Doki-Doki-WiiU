#include "sdl2_renderer.h"
#include <SDL2/SDL_mixer.h>
#include <iostream>
#include <cstring>

bool SDL2Renderer::Init(int width, int height, const std::string& title) {
    m_width  = width;
    m_height = height;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        std::cerr << "[SDL2] Erreur SDL_Init : " << SDL_GetError() << std::endl;
        return false;
    }

    // Initialisation du Mixer Audio pour le format OGG (DDLC utilise .ogg)
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        std::cerr << "[SDL2] Erreur Mix_OpenAudio : " << Mix_GetError() << std::endl;
        return false;
    }
    if (!(Mix_Init(MIX_INIT_OGG) & MIX_INIT_OGG)) {
        std::cerr << "[SDL2] Erreur Mix_Init OGG : " << Mix_GetError() << std::endl;
        return false;
    }

    if (!(IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG) & (IMG_INIT_PNG | IMG_INIT_JPG))) {
        std::cerr << "[SDL2] Erreur IMG_Init : " << IMG_GetError() << std::endl;
        return false;
    }

    if (TTF_Init() != 0) {
        std::cerr << "[SDL2] Erreur TTF_Init : " << TTF_GetError() << std::endl;
        return false;
    }

    m_window = SDL_CreateWindow(
        title.c_str(),
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        width, height,
        SDL_WINDOW_SHOWN
    );
    if (!m_window) {
        std::cerr << "[SDL2] Erreur CreateWindow : " << SDL_GetError() << std::endl;
        return false;
    }

    m_renderer = SDL_CreateRenderer(m_window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!m_renderer) {
        std::cerr << "[SDL2] Erreur CreateRenderer : " << SDL_GetError() << std::endl;
        return false;
    }

    return true;
}

void SDL2Renderer::BeginFrame() {
    m_mouseClicked = false;
    m_justPressedKeys.clear();
}

void SDL2Renderer::EndFrame() {
    SDL_RenderPresent(m_renderer);
}

void SDL2Renderer::Shutdown() {
    StopMusic(); // Arrête et libère proprement la mémoire audio

    for (auto& pair : m_textures) {
        SDL_DestroyTexture(pair.second);
    }
    m_textures.clear();

    for (auto& pair : m_fonts) {
        TTF_CloseFont(pair.second);
    }
    m_fonts.clear();

    if (m_renderer) {
        SDL_DestroyRenderer(m_renderer);
        m_renderer = nullptr;
    }
    if (m_window) {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }

    Mix_CloseAudio();
    Mix_Quit();
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
}

void SDL2Renderer::Clear(Color color) {
    SDL_SetRenderDrawColor(m_renderer, color.r, color.g, color.b, color.a);
    SDL_RenderClear(m_renderer);
}

int SDL2Renderer::LoadTexture(const std::string& path) {
    SDL_Texture* tex = IMG_LoadTexture(m_renderer, path.c_str());
    if (!tex) return -1;
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    int id = m_nextTextureId++;
    m_textures[id] = tex;
    return id;
}

void SDL2Renderer::DrawTexture(int textureId, const Rect& dst) {
    auto it = m_textures.find(textureId);
    if (it == m_textures.end()) return;
    SDL_Rect sdlDst = { dst.x, dst.y, dst.w, dst.h };
    SDL_RenderCopy(m_renderer, it->second, nullptr, &sdlDst);
}

void SDL2Renderer::DrawTextureFull(int textureId) {
    auto it = m_textures.find(textureId);
    if (it == m_textures.end()) return;
    SDL_RenderCopy(m_renderer, it->second, nullptr, nullptr);
}

void SDL2Renderer::UnloadTexture(int textureId) {
    auto it = m_textures.find(textureId);
    if (it == m_textures.end()) return;
    SDL_DestroyTexture(it->second);
    m_textures.erase(it);
}

int SDL2Renderer::LoadFont(const std::string& path, int ptSize) {
    TTF_Font* font = TTF_OpenFont(path.c_str(), ptSize);
    if (!font) return -1;
    int id = m_nextFontId++;
    m_fonts[id] = font;
    return id;
}

void SDL2Renderer::DrawText(int fontId, const std::string& text, int x, int y, Color color, int wrapWidth) {
    auto it = m_fonts.find(fontId);
    if (it == m_fonts.end() || text.empty()) return;

    SDL_Color sdlColor = { color.r, color.g, color.b, color.a };
    SDL_Surface* surface = nullptr;

    if (wrapWidth > 0) {
        surface = TTF_RenderUTF8_Blended_Wrapped(it->second, text.c_str(), sdlColor, wrapWidth);
    } else {
        surface = TTF_RenderUTF8_Blended(it->second, text.c_str(), sdlColor);
    }

    if (!surface) return;

    SDL_Texture* tex = SDL_CreateTextureFromSurface(m_renderer, surface);
    SDL_FreeSurface(surface);
    if (!tex) return;

    int w, h;
    SDL_QueryTexture(tex, nullptr, nullptr, &w, &h);
    SDL_Rect dst = { x, y, w, h };
    SDL_RenderCopy(m_renderer, tex, nullptr, &dst);
    SDL_DestroyTexture(tex);
}

void SDL2Renderer::UnloadFont(int fontId) {
    auto it = m_fonts.find(fontId);
    if (it == m_fonts.end()) return;
    TTF_CloseFont(it->second);
    m_fonts.erase(it);
}

void SDL2Renderer::DrawRect(const Rect& rect, Color color) {
    SDL_SetRenderDrawColor(m_renderer, color.r, color.g, color.b, color.a);
    SDL_Rect sdlRect = { rect.x, rect.y, rect.w, rect.h };
    SDL_RenderFillRect(m_renderer, &sdlRect);
}

bool SDL2Renderer::PollEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            m_quit = true;
        }
        if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
            m_mouseClicked = true;
            m_mouseX = event.button.x;
            m_mouseY = event.button.y;
        }
        if (event.type == SDL_KEYDOWN) {
            m_justPressedKeys[event.key.keysym.sym] = true;
        }
    }
    return !m_quit;
}

bool SDL2Renderer::IsKeyJustPressed(int keyCode) {
    return m_justPressedKeys[keyCode];
}

bool SDL2Renderer::IsMouseClicked(int& outX, int& outY) {
    if (m_mouseClicked) {
        outX = m_mouseX;
        outY = m_mouseY;
        return true;
    }
    return false;
}

// Implémentation de la lecture de musique (.ogg)
void SDL2Renderer::PlayMusic(const std::string& path) {
    StopMusic(); // On nettoie la musique précédente s'il y en a une

    m_currentMusic = Mix_LoadMUS(path.c_str());
    if (!m_currentMusic) {
        std::cerr << "[SDL2 Audio] Impossible de charger la musique : " << path 
                  << " -> " << Mix_GetError() << std::endl;
        return;
    }

    // -1 joue la musique en boucle infinie (comportement d'un visual novel)
    if (Mix_PlayMusic(m_currentMusic, -1) == -1) {
        std::cerr << "[SDL2 Audio] Erreur de lecture de la musique : " << Mix_GetError() << std::endl;
    }
}

void SDL2Renderer::StopMusic() {
    if (Mix_PlayingMusic()) {
        Mix_HaltMusic();
    }
    if (m_currentMusic) {
        Mix_FreeMusic(m_currentMusic);
        m_currentMusic = nullptr;
    }
}
