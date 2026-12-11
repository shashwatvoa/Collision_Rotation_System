// main.cpp
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include "Ground.h"
#include "shaderClass.h"
#include "Camara.h"
#include "Callback.h"
//#include "VoxelRender.h"
#include "Sphere.h"
#include "MarchingCubes.h"
#include "Perlin.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <stb/stb_image.h>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"

//UI maode
static bool tabPressed = false;

// Window size
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// Timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;
const int size = 50;
float accumulator = 0.0f;
const float fixedDT = 1.0f / 60.0f;

// Sphere Draw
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

//ImGui variables
glm::vec3 spawnPos(0.0f);
glm::vec3 spawnVel(0.0f);

float spawnRadius = 1.0f;
float spawnMass = 1.0f;

bool paused = false;
bool showVelocity = false;
bool showNormals = false;

int main()
{
    //SPHERE
    SphereState s1;
    s1.position = glm::vec3(0.0f, 110.0f, 0.0f);
    s1.velocity = glm::vec3(10.0f, 0.0f, 0.0f);
    s1.radius = 1.0f;
    SphereState s2;
    
    spheres.push_back(s1);

    for (int i = 0; i < 5; i++)
    {
        s2.position = glm::vec3(0.0f + i , 50 + i * 2, 0 );
        s2.velocity = glm::vec3(i * 50, 0.0f, i/2);
        s2.radius = 1.0f;
        spheres.push_back(s2);
    }

    // GLFW INIT
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Trying to make a Physics engine", nullptr, nullptr);

    if (!window)
    {
        std::cout << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    // Callbacks
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // Capture mouse
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // GLAD INIT
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD\n";
        return -1;
    }

    //Physics
    float currentFrame = glfwGetTime();
    deltaTime = currentFrame - lastFrame;
    lastFrame = currentFrame;

    // OPENGL STATE
    glEnable(GL_DEPTH_TEST);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    // SHADER
    Shader shader("default.vert", "default.frag");
    shader.use();
    shader.setInt("texture1", 0);

    // VOXELS
    //initVoxelRenderer();
    createSphere(sphereVertices, sphereIndices, 1.0f, 36, 18, sphereVAO, sphereVBO, sphereEBO);
    createGround(groundVertices, groundIndices, size, groundVAO, groundVBO, groundEBO, groundTexture);
    
    //Marching Cubes
    //MarchingCubes terrain(64, 64, 64);
    //terrain.generateMesh();
    //terrain.uploadMesh();

    //IMGUI
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // ~~~~~~~~~~~~~~~~~~~~~~~~~
    // MAIN LOOP
    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        glClearColor(0.05f, 0.11f, 0.17f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.use();

        // ------------------ Projection ------------------
        glm::mat4 projection = glm::perspective(glm::radians(fov), (float)SCR_WIDTH / (float)SCR_HEIGHT, 
        0.1f, 500.0f);
        shader.setMat4("projection", projection);

        // ------------------ View ------------------
        glm::mat4 view = glm::lookAt(camaraPos, camaraPos + camaraFront, camaraUp);
        shader.setMat4("view", view);

        //Draw Cube
        accumulator += deltaTime;

        //Sphere Physics Update
        while (accumulator >= fixedDT)
        {
            if (!paused) {
                updateAllSpherePhysics(spheres, fixedDT);
            }
			accumulator -= fixedDT;

        }

        //DRAW GROUND

        shader.use();

        // Enable wireframe mode
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

        // Disable texture for ground
        shader.setInt("useTexture", false);

        // Set wireframe color (Cyan)
        shader.setVec3("wireframeColor",glm::vec3(0.0f, 0.8f, 1.0f));

        // Draw ground
        renderGround(shader,groundVAO,groundTexture,groundIndices.size());

        // Restore solid rendering
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);


        //DRAW SPHERES

        shader.use();

        // Enable texture
        shader.setInt("useTexture", true);
        shader.setInt("texture1", 0);

        // Bind stone texture
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, groundTexture);

        for (auto& sphere : spheres) {
            renderSphere(shader, sphereVAO, sphereIndices, sphere);
        }



        //UI mode
        if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS  && !tabPressed) {
            
            tabPressed = true;
            uiMode = !uiMode;

            if (uiMode) {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            }
            else
            {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                firstMouse = true;
            }
        }

        if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_RELEASE) {
            tabPressed = false;
        }


        //~~~~~~~~~~~~~~~~~~~~~~~~~~~~ImGui~~~~~~~~~~~~~~~~~~~~~~~~~~~~

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("Sphere State");
        ImGui::InputFloat3("Posistion", &spawnPos.x);
        ImGui::InputFloat3("Velocity", &spawnVel.x);
        ImGui::InputFloat("Radius", &spawnRadius);
        ImGui::InputFloat("Mass", &spawnMass);

        if (ImGui::Button("Spawn Sphere")) {
            SphereState sphere;
            sphere.position = spawnPos;
            sphere.velocity = spawnVel;
            //error
            sphere.radius = spawnRadius;
            sphere.mass = spawnMass;

            sphere.orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
            sphere.angularVelocity = glm::vec3(0.0f);
            initSphere(sphere);
            spheres.push_back(sphere);

        }

        if (ImGui::Button("Clear Sphere")) {
            spheres.clear();
        }

        ImGui::SameLine();

        if (ImGui::Button(paused ? "Resume" : "Paused")) {
            paused = !paused;
        }

        ImGui::Text("Camera Position : (%.2f, %.2f, %.2f)", camaraPos.x, camaraPos.y, camaraPos.z);

        ImGui::Checkbox("Show Velocity", &showVelocity);
        ImGui::Checkbox("Show Normals", &showNormals);

        ImGui::Separator();
        ImGui::Text("Sphere Count : %d ", (int)spheres.size());

        ImGui::End();

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        //~~~~~~~~~~~~~~~~~~~~~~~~~~~~ImGui~~~~~~~~~~~~~~~~~~~~~~~~~~~~


     
        // Draw Terrain
        //model = glm::translate(glm::mat4(1.0f),
        //glm::vec3(-16.0f, 0.0f, -16.0f)); // center chunk
        //shader.setMat4("model", model);
        //glm::mat4 terrainModel = glm::mat4(1.0f);

        //shader.setMat4("model", terrainModel);
        //terrain.render();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // =========================
    // CLEANUP
    // =========================
    glDeleteVertexArrays(1, &sphereVAO);
    glDeleteBuffers(1, &sphereVBO);
    glDeleteBuffers(1, &sphereEBO);
    
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    //cleanupVoxelRenderer();
    glfwTerminate();
    return 0;
}
