/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Window.hpp
 * @brief The window every visual example shares: GLFW opens it, Dear ImGui
 *        draws into it, and the example only supplies what one frame draws.
 *
 * ```cpp
 * #include <GLFW/glfw3.h>
 * #include <imgui.h>
 * #include <imgui_impl_glfw.h>
 * #include <imgui_impl_opengl3.h>
 *
 * import std;
 * import aest.math;
 *
 * #include "Window.hpp"
 * ```
 *
 * `--capture <file.ppm>` draws a few frames, saves the last as an image and
 * quits, so a run can be checked without anyone at the screen.
 */
#pragma once

namespace aest::examples
{
/**
 * @brief Saves the window's pixels as a binary PPM image.
 * @param[in] window The window
 * @param[in] path The file to write
 * @return Whether the file was written.
 */
inline bool save_ppm(GLFWwindow* window, const std::string& path)
{
    int width  = 0; // GLFW's C interface takes int
    int height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    const auto columns = static_cast<std::size_t>(width);
    const auto rows    = static_cast<std::size_t>(height);
    std::vector<unsigned char> pixels(columns * rows * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    // OpenGL reads bottom-up; images go top-down
    std::ofstream file(path, std::ios::binary);
    file << "P6\n" << width << ' ' << height << "\n255\n";
    for (std::size_t row = rows; row-- > 0;)
        file.write(reinterpret_cast<const char*>(pixels.data() + row * columns * 3),
                   static_cast<std::streamsize>(columns * 3));
    return static_cast<bool>(file);
}

/**
 * @brief Opens a window and calls @p frame once a frame until it closes.
 * @tparam Frame A callable taking the size of the window in points, an
 *               `aest::math::Vec2<float>`, and drawing with ImGui
 * @param[in] title The window title
 * @param[in] arguments The command line, for `--capture <file.ppm>`
 * @param[in] frame What one frame draws
 * @return The exit code: 0, or 1 if the window or the capture failed.
 */
template <typename Frame>
inline int run_window(const char* title, const std::span<char* const> arguments, Frame&& frame)
{
    constexpr std::string_view captureFlag = "--capture";

    std::optional<std::string> capture;
    if (arguments.size() == 3 && arguments[1] == captureFlag)
        capture = arguments[2];

    glfwSetErrorCallback([](const int code, const char* description)
    {
        std::println(std::cerr, "GLFW error {:#x}: {}", code, description);
    });

    if (glfwInit() == GLFW_FALSE)
        return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    GLFWwindow* window = glfwCreateWindow(1280, 800, title, nullptr, nullptr);
    if (window == nullptr)
    {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr; // the layout starts fresh every run
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // ImGui lays a window out over its first frames; a capture waits for that
    std::int32_t framesLeft = 3;
    bool saved              = true;
    while (glfwWindowShouldClose(window) == GLFW_FALSE)
    {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // ImGui draws in window points, which differ from framebuffer pixels
        // on a scaled display
        const ImVec2 size = ImGui::GetIO().DisplaySize;
        frame(math::Vec2<float>{size.x, size.y});

        ImGui::Render();
        int width  = 0;
        int height = 0;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glClearColor(0.11F, 0.12F, 0.14F, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        if (capture && --framesLeft == 0)
        {
            saved = save_ppm(window, *capture);
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return saved ? 0 : 1;
}
} // namespace aest::examples
