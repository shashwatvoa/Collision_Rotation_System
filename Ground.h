#pragma once

#include <vector>
#include "shaderClass.h"
#include <glm/glm.hpp>
#include <GLFW/glfw3.h>


void createGround(std::vector<float>& vertices,
    std::vector<unsigned int>& indices,
    float size,
    unsigned int& VAO,
    unsigned int& VBO,
    unsigned int& EBO,
    unsigned int& texture);

void renderGround(Shader& shader,
    unsigned int VAO,
    unsigned int texture,
    int indexCount);