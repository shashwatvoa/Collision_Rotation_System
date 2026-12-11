#pragma once
#include <glm/glm.hpp>
#include <vector>

struct Triangle
{
    glm::vec3 a;
    glm::vec3 b;
    glm::vec3 c;
};

struct SphereState
{
    glm::vec3 position;
    glm::vec3 velocity;
    float radius;
};

struct MarchingCubes
{
    std::vector<Triangle> triangles;
};

void collideSphereTerrain(SphereState& sphere, MarchingCubes& terrain);
void updateSpherePhysics(SphereState& sphere, MarchingCubes& terrain, float dt);