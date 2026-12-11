#pragma once
#include <glm/glm.hpp>
#include <GLFW/glfw3.h>

extern glm::vec3 camaraPos;
extern glm::vec3 camaraFront;
extern glm::vec3 camaraUp;

extern float yaw;
extern float pitch;
extern float fov;

//GUI Interaction
extern bool uiMode;
extern bool firstMouse;

void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);