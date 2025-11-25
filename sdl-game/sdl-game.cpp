#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>

#include <array>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "gameobject.h"

using namespace std;

struct SDLState {
    SDL_Window* window;
    SDL_Renderer* renderer;
    int width, height, logW, logH;
};

std::string getAssetPath(const std::string& relativePath) {
    // Try current directory first
    if (std::filesystem::exists(relativePath)) {
        return relativePath;
    }

    // Parent directory
    std::string parentPath = "../../" + relativePath;
    if (std::filesystem::exists(parentPath)) {
        return parentPath;
    }

    std::cerr << "Asset not found: " << relativePath << std::endl;
    return relativePath;  // Return original path as fallback
}

const size_t LAYER_IDX_LEVEL = 0;
const size_t LAYER_IDX_CHARACTERS = 1;

struct GameState {
    std::array<std::vector<GameObject>, 2> layers;
    int playerIndex;

    GameState() { playerIndex = 0; }
};

struct Resources {
    const int ANIM_PLAYER_IDLE = 0;
    std::vector<Animation> playerAnims;
    std::vector<SDL_Texture*> textures;
    SDL_Texture* textIdle;

    SDL_Texture* loadTexture(SDL_Renderer* renderer, const std::string filepath) {
        const std::string pathWithRespectToRoot = getAssetPath(filepath);
        SDL_Texture* tex = IMG_LoadTexture(renderer, pathWithRespectToRoot.c_str());
        SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);
        textures.push_back(tex);
        return tex;
    }

    void load(SDLState& state) {
        playerAnims.resize(5);
        playerAnims[ANIM_PLAYER_IDLE] = Animation(8, 1.6f);
        textIdle = loadTexture(state.renderer, "data/idle.png");
    }

    void unload() {
        for (SDL_Texture* tex : textures) {
            SDL_DestroyTexture(tex);
        }
    }
};

void cleanup(SDLState& state);
bool initialize(SDLState& state);
void drawObject(const SDLState& state, GameState& gs, GameObject& obj, float deltaTime);
int main(int argc, char* argv[]) {
    SDLState state;

    if (!initialize(state)) {
        return 1;
    }

    Resources res;
    // Load game assets
    res.load(state);

    // setup game data
    GameState gs;

    // player
    GameObject player;
    player.texture = res.textIdle;
    player.type = ObjectType::player;
    player.animations = res.playerAnims;
    player.currentAnimation = res.ANIM_PLAYER_IDLE;
    gs.layers[LAYER_IDX_LEVEL].push_back(player);

    //  Keyboard state
    const bool* keys = SDL_GetKeyboardState(nullptr);

    uint64_t prevTime = SDL_GetTicks();

    bool running = true;

    while (running) {
        uint64_t nowTime = SDL_GetTicks();
        float timeDelta = (nowTime - prevTime) / 1000.0f;  // in seconds
        SDL_Event event{0};

        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT: {
                    running = false;
                    break;
                }
                case SDL_EVENT_WINDOW_RESIZED: {
                    state.width = event.window.data1;
                    state.height = event.window.data2;

                    std::cout << "Width: " << state.width << " Height: " << state.height << std::endl;
                    break;
                }
            }
        }

        // pdate all object
        for (auto& layer : gs.layers) {
            for (GameObject& obj : layer) {
                if (obj.currentAnimation != -1) {
                    obj.animations[obj.currentAnimation].step(timeDelta);
                }
            }
        }

        // perform drawing commands
        SDL_SetRenderDrawColor(state.renderer, 20, 10, 30, 255);
        SDL_RenderClear(state.renderer);

        // draw all object
        for (auto& layer : gs.layers) {
            for (GameObject& obj : layer) {
                drawObject(state, gs, obj, timeDelta);
            }
        }

        // swap buffers and present
        SDL_RenderPresent(state.renderer);
        prevTime = nowTime;
    }

    res.unload();
    cleanup(state);
    return 0;
}

void cleanup(SDLState& state) {
    SDL_DestroyRenderer(state.renderer);
    SDL_DestroyWindow(state.window);
    SDL_Quit();
}

bool initialize(SDLState& state) {
    bool initSuccess = true;
    state.width = 1600;
    state.height = 900;
    state.logH = 320;
    state.logW = 640;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error initializing SDL3", nullptr);
        initSuccess = false;
    }

    // Creating Window
    state.window = SDL_CreateWindow("SDL3 Demo", state.width, state.height, SDL_WINDOW_RESIZABLE);

    if (!state.window) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error creating window", nullptr);
        cleanup(state);
        initSuccess = false;
    }

    state.renderer = SDL_CreateRenderer(state.window, nullptr);

    if (!state.renderer) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error creating renderer", state.window);
        cleanup(state);
        initSuccess = false;
    }

    // Configure presentation parameters

    SDL_SetRenderLogicalPresentation(state.renderer, state.logW, state.logH, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    std::cout << "Hello SDL3 World\n";
    return initSuccess;
}

void drawObject(const SDLState& state, GameState& gs, GameObject& obj, float deltaTime) {
    const float spriteSize = 32;

    if (obj.texture == nullptr) {
        return;
    }
    float srcX = obj.currentAnimation != -1 ? obj.animations[obj.currentAnimation].currentFrame() * spriteSize : 0.0f;
    SDL_FRect src{.x = srcX, .y = 0, .w = spriteSize, .h = spriteSize};
    SDL_FRect dst{.x = obj.position.x, .y = obj.position.y, .w = spriteSize, .h = spriteSize};

    SDL_FlipMode flipMode = obj.direction == -1 ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;

    SDL_RenderTextureRotated(state.renderer, obj.texture, &src, &dst, 0, nullptr, flipMode);
}