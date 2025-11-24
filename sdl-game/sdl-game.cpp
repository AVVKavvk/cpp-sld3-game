#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>

#include <filesystem>
#include <iostream>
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

void cleanup(SDLState& state);
bool initialize(SDLState& state);

int main(int argc, char* argv[]) {
    SDLState state;

    if (!initialize(state)) {
        return 1;
    }

    // Load game assets
    SDL_Texture* idelTex = IMG_LoadTexture(state.renderer, getAssetPath("data/idle.png").c_str());
    if (!idelTex) {
        std::cerr << "Failed to load texture: " << SDL_GetError() << std::endl;
        std::cerr << "Current directory: " << std::filesystem::current_path() << std::endl;
    }

    SDL_SetTextureScaleMode(idelTex, SDL_SCALEMODE_NEAREST);

    // setup game data

    const bool* keys = SDL_GetKeyboardState(nullptr);

    float playerX = 150;
    const float floor = state.logH;
    bool flipHorizontally = false;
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

        // Handle Movement
        float movement = 0;
        if (keys[SDL_SCANCODE_A]) {
            movement += -75.0f;
            flipHorizontally = true;
        }
        if (keys[SDL_SCANCODE_D]) {
            movement += 75.0f;
            flipHorizontally = false;
        }

        playerX += movement * timeDelta;

        std::cout << "Player X: " << playerX << std::endl;

        // perform drawing commands
        SDL_SetRenderDrawColor(state.renderer, 20, 10, 30, 255);
        SDL_RenderClear(state.renderer);

        const float spriteSize = 32;
        SDL_FRect src{.x = 0, .y = 0, .w = spriteSize, .h = spriteSize};
        SDL_FRect dst{.x = playerX, .y = floor - spriteSize, .w = spriteSize, .h = spriteSize};

        SDL_RenderTextureRotated(state.renderer, idelTex, &src, &dst, 0, nullptr,
                                 flipHorizontally ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);

        // swap buffers and present
        SDL_RenderPresent(state.renderer);
        prevTime = nowTime;
    }

    SDL_DestroyTexture(idelTex);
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