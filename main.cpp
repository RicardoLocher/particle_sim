#include <algorithm>
#include <chrono>
#include <iostream>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "src/Renderer.hpp"
#include "src/Simulation.hpp"

// ---------------------------------------------------------------------------
// Config
// ---------------------------------------------------------------------------
static constexpr int   WINDOW_W      = 1920;
static constexpr int   WINDOW_H      = 1080;
static constexpr float ARENA_RADIUS  = 530.0f;
static constexpr float MAX_RADIUS    = 14.0f;
static constexpr int   PARTICLE_COUNT = 500;
static constexpr float FIXED_DT      = 1.0f / 120.0f;

// ---------------------------------------------------------------------------
// Globals (only used for GLFW callbacks)
// ---------------------------------------------------------------------------
static Renderer*   g_renderer   = nullptr;
static Simulation* g_simulation = nullptr;

// ---------------------------------------------------------------------------
// GLFW callbacks
// ---------------------------------------------------------------------------
static void on_resize(GLFWwindow*, int w, int h) {
    if (g_renderer) g_renderer->resize(w, h);
}

static void on_mouse_button(GLFWwindow* window, int button, int action, int) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double mx, my;
        glfwGetCursorPos(window, &mx, &my);
        int w, h;
        glfwGetWindowSize(window, &w, &h);
        // Convert from window coords (top-left origin) to world coords (center origin, Y-up)
        float wx = static_cast<float>(mx) - w * 0.5f;
        float wy = h * 0.5f - static_cast<float>(my);
        if (g_simulation) g_simulation->spawn_at({wx, wy}, 5);
    }
}

static void on_key(GLFWwindow* window, int key, int, int action, int) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
}

// ---------------------------------------------------------------------------
// Main
// ---------------------------------------------------------------------------
int main() {
    if (!glfwInit()) {
        std::cerr << "Failed to init GLFW\n";
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4); // MSAA

    GLFWwindow* window = glfwCreateWindow(WINDOW_W, WINDOW_H,
                                          "Particle Simulation", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // vsync

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    std::cout << "OpenGL Version: "
              << glGetString(GL_VERSION)
              << '\n';

    std::cout << "Renderer: "
              << glGetString(GL_RENDERER)
              << '\n';

    std::cout << "OpenGL " << glGetString(GL_VERSION) << "\n";

    // Register callbacks
    glfwSetFramebufferSizeCallback(window, on_resize);
    glfwSetMouseButtonCallback(window, on_mouse_button);
    glfwSetKeyCallback(window, on_key);

    // Init subsystems
    Renderer   renderer;
    Simulation simulation(ARENA_RADIUS, MAX_RADIUS);

    g_renderer   = &renderer;
    g_simulation = &simulation;

    renderer.init(WINDOW_W, WINDOW_H);
    simulation.spawn(PARTICLE_COUNT);

    // Fixed-timestep loop
    float accumulator = 0.0f;
    auto  last_time   = std::chrono::steady_clock::now();

    while (!glfwWindowShouldClose(window)) {
        auto   now     = std::chrono::steady_clock::now();
        float  real_dt = std::chrono::duration<float>(now - last_time).count();
        last_time      = now;

        // Cap to avoid spiral of death on slow frames / debugger pauses
        real_dt = std::min(real_dt, 0.05f);

        accumulator += real_dt;
        while (accumulator >= FIXED_DT) {
            simulation.step(FIXED_DT);
            accumulator -= FIXED_DT;
        }

        renderer.draw(simulation.particles(), ARENA_RADIUS);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    renderer.shutdown();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
