// main.cpp
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <string>
#include <unordered_map>
#include "Ground.h"
#include "shaderClass.h"
#include "Camara.h"
#include "Callback.h"
#include "Sphere.h"
#include "MarchingCubes.h"
#include "Perlin.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/quaternion.hpp>
#include <vector>
#include <stb/stb_image.h>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"

// UI mode
static bool tabPressed = false;

// Window size
const unsigned int SCR_WIDTH = 1000;
const unsigned int SCR_HEIGHT = 800;

// Timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;
const int size = 50;
float accumulator = 0.0f;
const float fixedDT = 1.0f / 60.0f;

// Sphere draw data
std::vector<float> sphereVertices;
std::vector<unsigned int> sphereIndices;
unsigned int sphereVAO, sphereVBO, sphereEBO;

std::vector<float> groundVertices;
std::vector<unsigned int> groundIndices;
std::vector<SphereState> spheres;

unsigned int groundVAO;
unsigned int groundVBO;
unsigned int groundEBO;
unsigned int groundTexture;
unsigned int sphereTexture;

// ImGui creation form
glm::vec3 spawnPos(0.0f);
glm::vec3 spawnVel(0.0f);
glm::vec3 spawnAngularVelocity(0.0f);
glm::quat spawnOrientation(1.0f, 0.0f, 0.0f, 0.0f);
float spawnRadius = 1.0f;
float spawnMass = 1.0f;

// Stable IDs keep each inspector attached to the same sphere.
std::vector<int> sphereIds;
std::unordered_map<int, bool> sphereInspectorOpen;
int nextSphereId = 1;

bool paused = false;
bool showVelocity = false;
bool showNormals = false;

static void drawVector3(const char* label, const glm::vec3& value)
{
    ImGui::Text("%s:  X %.3f   Y %.3f   Z %.3f", label,
        value.x, value.y, value.z);
}

static void drawSphereInspector(const SphereState& sphere, int sphereId)
{
    const std::string title = "Sphere #" + std::to_string(sphereId) + " Inspector";
    bool* isOpen = &sphereInspectorOpen[sphereId];

    if (!*isOpen)
        return;

    ImGui::SetNextWindowSize(ImVec2(390.0f, 470.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin(title.c_str(), isOpen))
    {
        ImGui::Text("Live physical state");
        ImGui::Separator();

        ImGui::Text("IDENTITY");
        ImGui::Text("Sphere ID: %d", sphereId);
        ImGui::Spacing();

        ImGui::Text("LINEAR MOTION");
        drawVector3("Position", sphere.position);
        drawVector3("Velocity", sphere.velocity);
        ImGui::Text("Speed: %.4f units/s", glm::length(sphere.velocity));
        ImGui::Spacing();

        ImGui::Text("ROTATIONAL MOTION");
        ImGui::Text("Orientation (quaternion)");
        ImGui::Text("W: %.5f   X: %.5f", sphere.orientation.w, sphere.orientation.x);
        ImGui::Text("Y: %.5f   Z: %.5f", sphere.orientation.y, sphere.orientation.z);
        drawVector3("Angular velocity (rad/s)", sphere.angularVelocity);
        ImGui::Spacing();

        ImGui::Text("PHYSICAL PROPERTIES");
        ImGui::Text("Mass: %.4f", sphere.mass);
        ImGui::Text("Radius: %.4f", sphere.radius);
        ImGui::Text("Inertia: %.5f", sphere.inertia);
        ImGui::Text("Inverse inertia: %.5f", sphere.invInertia);
        ImGui::Spacing();

        ImGui::Text("SIMULATION STATE");
        ImGui::Text("Sleeping: %s", sphere.isSleeping ? "Yes" : "No");
        ImGui::Text("Sleep timer: %.4f s", sphere.sleepTimer);
    }
    ImGui::End();
}

int main()
{
    // Initial spheres
    SphereState s1;
    s1.position = glm::vec3(0.0f, 110.0f, 0.0f);
    s1.velocity = glm::vec3(10.0f, 0.0f, 0.0f);
    s1.radius = 1.0f;
    initSphere(s1);
    spheres.push_back(s1);
    sphereIds.push_back(nextSphereId++);

    SphereState s2;
    for (int i = 0; i < 5; i++)
    {
        s2.position = glm::vec3(0.0f + i, 50.0f + i * 2.0f, 0.0f);
        s2.velocity = glm::vec3(i * 50.0f, 0.0f, i / 2.0f);
        s2.radius = 1.0f;
        initSphere(s2);
        spheres.push_back(s2);
        sphereIds.push_back(nextSphereId++);
    }

    // GLFW init
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT,
        "Collision Rotation System", nullptr, nullptr);

    if (!window)
    {
        std::cout << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD\n";
        glfwTerminate();
        return -1;
    }

    float currentFrame = static_cast<float>(glfwGetTime());
    deltaTime = currentFrame - lastFrame;
    lastFrame = currentFrame;

    glEnable(GL_DEPTH_TEST);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    Shader shader("default.vert", "default.frag");
    shader.use();
    shader.setInt("texture1", 0);

    createSphere(sphereVertices, sphereIndices, 1.0f, 36, 18,
        sphereVAO, sphereVBO, sphereEBO);
    createGround(groundVertices, groundIndices, size,
        groundVAO, groundVBO, groundEBO, groundTexture);

    // ImGui init
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    while (!glfwWindowShouldClose(window))
    {
        float frameTime = static_cast<float>(glfwGetTime());
        deltaTime = frameTime - lastFrame;
        lastFrame = frameTime;

        processInput(window);

        glClearColor(0.05f, 0.11f, 0.17f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.use();

        glm::mat4 projection = glm::perspective(glm::radians(fov),
            static_cast<float>(SCR_WIDTH) / static_cast<float>(SCR_HEIGHT),
            0.1f, 500.0f);
        shader.setMat4("projection", projection);

        glm::mat4 view = glm::lookAt(camaraPos, camaraPos + camaraFront, camaraUp);
        shader.setMat4("view", view);

        accumulator += deltaTime;
        while (accumulator >= fixedDT)
        {
            if (!paused)
                updateAllSpherePhysics(spheres, fixedDT);

            accumulator -= fixedDT;
        }

        // Ground
        shader.use();
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        shader.setInt("useTexture", false);
        shader.setVec3("wireframeColor", glm::vec3(0.0f, 0.8f, 1.0f));
        renderGround(shader, groundVAO, groundTexture, groundIndices.size());
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        // Spheres
        shader.use();
        shader.setInt("useTexture", true);
        shader.setInt("texture1", 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, groundTexture);

        for (const auto& sphere : spheres)
            renderSphere(shader, sphereVAO, sphereIndices, sphere);

        // Toggle cursor / UI mode with TAB
        if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS && !tabPressed)
        {
            tabPressed = true;
            uiMode = !uiMode;

            if (uiMode)
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            else
            {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                firstMouse = true;
            }
        }

        if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_RELEASE)
            tabPressed = false;

        // ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Sphere creation window
        ImGui::SetNextWindowSize(ImVec2(390.0f, 390.0f), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Create Sphere"))
        {
            ImGui::Text("Initial conditions");
            ImGui::Separator();

            ImGui::InputFloat3("Position (X, Y, Z)", &spawnPos.x);
            ImGui::InputFloat3("Velocity (X, Y, Z)", &spawnVel.x);
            ImGui::InputFloat("Radius", &spawnRadius);
            ImGui::InputFloat("Mass", &spawnMass);

            ImGui::Separator();
            ImGui::Text("Initial rotation");
            ImGui::InputFloat4("Orientation (W, X, Y, Z)", &spawnOrientation.w);
            ImGui::InputFloat3("Angular velocity (rad/s)", &spawnAngularVelocity.x);

            if (ImGui::Button("Spawn Sphere", ImVec2(-1.0f, 0.0f)))
            {
                SphereState sphere;
                sphere.position = spawnPos;
                sphere.velocity = spawnVel;
                sphere.radius = spawnRadius > 0.0f ? spawnRadius : 0.1f;
                sphere.mass = spawnMass > 0.0f ? spawnMass : 0.1f;
                sphere.orientation = glm::length(glm::vec4(
                    spawnOrientation.w, spawnOrientation.x,
                    spawnOrientation.y, spawnOrientation.z)) > 0.0001f
                    ? glm::normalize(spawnOrientation)
                    : glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
                sphere.angularVelocity = spawnAngularVelocity;

                initSphere(sphere);
                spheres.push_back(sphere);
                sphereIds.push_back(nextSphereId++);
            }
        }
        ImGui::End();

        // Sphere manager: every sphere gets its own inspector window.
        ImGui::SetNextWindowSize(ImVec2(390.0f, 420.0f), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Sphere Manager"))
        {
            ImGui::Text("Total spheres: %d", static_cast<int>(spheres.size()));
            ImGui::Separator();

            for (size_t i = 0; i < spheres.size(); ++i)
            {
                const int id = sphereIds[i];
                ImGui::PushID(id);

                ImGui::Text("Sphere #%d", id);
                ImGui::SameLine();
                if (ImGui::SmallButton(sphereInspectorOpen[id]
                    ? "Close Inspector" : "Inspect"))
                {
                    sphereInspectorOpen[id] = !sphereInspectorOpen[id];
                }

                ImGui::SameLine();
                ImGui::TextDisabled("Pos: %.1f, %.1f, %.1f",
                    spheres[i].position.x,
                    spheres[i].position.y,
                    spheres[i].position.z);
                ImGui::Separator();

                ImGui::PopID();
            }

            if (ImGui::Button("Close All Inspectors"))
            {
                for (auto& entry : sphereInspectorOpen)
                    entry.second = false;
            }

            if (ImGui::Button("Clear All Spheres", ImVec2(-1.0f, 0.0f)))
            {
                spheres.clear();
                sphereIds.clear();
                sphereInspectorOpen.clear();
            }

            if (ImGui::Button(paused ? "Resume Simulation" : "Pause Simulation",
                ImVec2(-1.0f, 0.0f)))
            {
                paused = !paused;
            }

            ImGui::Text("Camera: %.2f, %.2f, %.2f",
                camaraPos.x, camaraPos.y, camaraPos.z);
            ImGui::Checkbox("Show Velocity", &showVelocity);
            ImGui::Checkbox("Show Normals", &showNormals);
        }
        ImGui::End();

        // Draw every open inspector. Values are read from the live SphereState.
        for (size_t i = 0; i < spheres.size(); ++i)
            drawSphereInspector(spheres[i], sphereIds[i]);

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &sphereVAO);
    glDeleteBuffers(1, &sphereVBO);
    glDeleteBuffers(1, &sphereEBO);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwTerminate();
    return 0;
}
