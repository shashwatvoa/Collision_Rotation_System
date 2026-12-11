#include "Physics.h"
#include <glm/gtx/norm.hpp>

glm::vec3 closestPointTriangle(glm::vec3 p, const Triangle& tri)
{
    glm::vec3 ab = tri.b - tri.a;
    glm::vec3 ac = tri.c - tri.a;
    glm::vec3 ap = p - tri.a;

    float d1 = glm::dot(ab, ap);
    float d2 = glm::dot(ac, ap);

    if (d1 <= 0.0f && d2 <= 0.0f)
        return tri.a;

    glm::vec3 bp = p - tri.b;
    float d3 = glm::dot(ab, bp);
    float d4 = glm::dot(ac, bp);

    if (d3 >= 0.0f && d4 <= d3)
        return tri.b;

    float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f)
    {
        float v = d1 / (d1 - d3);
        return tri.a + v * ab;
    }

    glm::vec3 cp = p - tri.c;
    float d5 = glm::dot(ab, cp);
    float d6 = glm::dot(ac, cp);

    if (d6 >= 0.0f && d5 <= d6)
        return tri.c;

    float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f)
    {
        float w = d2 / (d2 - d6);
        return tri.a + w * ac;
    }

    float va = d3 * d6 - d5 * d4;
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f)
    {
        float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        return tri.b + w * (tri.c - tri.b);
    }

    float denom = 1.0f / (va + vb + vc);
    float v = vb * denom;
    float w = vc * denom;

    return tri.a + ab * v + ac * w;
}

void collideSphereTriangle(SphereState& sphere, const Triangle& tri)
{
    glm::vec3 closest = closestPointTriangle(sphere.position, tri);

    glm::vec3 delta = sphere.position - closest;
    float dist2 = glm::length2(delta);

    if (dist2 >= sphere.radius * sphere.radius)
        return;

    float dist = sqrt(dist2);

    if (dist == 0.0f)
        return;

    glm::vec3 normal = delta / dist;
    float penetration = sphere.radius - dist;

    sphere.position += normal * penetration;

    if (glm::dot(sphere.velocity, normal) < 0.0f)
        sphere.velocity = glm::reflect(sphere.velocity, normal) * 0.7f;
}

void collideSphereTerrain(SphereState& sphere, MarchingCubes& terrain)
{
    for (auto& tri : terrain.triangles)
    {
        collideSphereTriangle(sphere, tri);
    }
}

void updateSpherePhysics(SphereState& sphere, MarchingCubes& terrain, float dt)
{
    // gravity
    sphere.velocity.y -= 9.8f * dt;

    // integrate position
    sphere.position += sphere.velocity * dt;

    // solve collisions multiple times for stability
    for (int i = 0; i < 3; i++)
    {
        collideSphereTerrain(sphere, terrain);
    }
}