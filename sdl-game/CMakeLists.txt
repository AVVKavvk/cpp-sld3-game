find_package(SDL3 REQUIRED)
find_package(SDL3_mixer REQUIRED)
find_package(SDL3_image REQUIRED)
find_package(glm REQUIRED)

add_executable (sdl-game "sdl-game.cpp" "timer.h" "animation.h" "ext/stb/stb_image.h")

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET sdl-game PROPERTY CXX_STANDARD 20)
endif()

target_link_libraries(sdl-game PRIVATE 
    SDL3::SDL3 
    SDL3_mixer::SDL3_mixer 
    SDL3_image::SDL3_image
    glm::glm
    fmt
)

target_include_directories(sdl-game PRIVATE "ext/")