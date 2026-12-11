#include "Sphere.h"
#include <cmath>
#include <iostream>
#include <algorithm>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <stb/stb_image.h>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include "shaderClass.h"
#include "MarchingCubes.h"
#include <glm/gtx/quaternion.hpp>

#define M_PI 3.14159265358979323846

#define _USE_MATH_DEFINES

void createSphere(std::vector<float>& vertices, std::vector<unsigned int>& indices,
    float radius, int sectorCount, int stackCount,
    unsigned int& VAO, unsigned int& VBO, unsigned int& EBO)
{
    float x, y, z, xy;
    float nx, ny, nz, lengthInv = 1.0f / radius;
    float s, t;

    float sectorStep = 2 * M_PI / sectorCount;
    float stackStep = M_PI / stackCount;
    float sectorAngle, stackAngle;

    for (int i = 0; i <= stackCount; ++i)
    {
        stackAngle = M_PI / 2 - i * stackStep;
        xy = radius * cosf(stackAngle);
        z = radius * sinf(stackAngle);

        for (int j = 0; j <= sectorCount; ++j)
        {
            sectorAngle = j * sectorStep;

            x = xy * cosf(sectorAngle);
            y = xy * sinf(sectorAngle);
            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(z);

            nx = x * lengthInv;
            ny = y * lengthInv;
            nz = z * lengthInv;
            vertices.push_back(nx);
            vertices.push_back(ny);
            vertices.push_back(nz);

            s = (float)j / sectorCount;
            t = (float)i / stackCount;
            vertices.push_back(s);
            vertices.push_back(t);
        }
    }

    unsigned int k1, k2;
    for (int i = 0; i < stackCount; ++i)
    {
        k1 = i * (sectorCount + 1);
        k2 = k1 + sectorCount + 1;

        for (int j = 0; j < sectorCount; ++j, ++k1, ++k2)
        {
            if (i != 0)
            {
                indices.push_back(k1);
                indices.push_back(k2);
                indices.push_back(k1 + 1);
            }
            if (i != (stackCount - 1))
            {
                indices.push_back(k1 + 1);
                indices.push_back(k2);
                indices.push_back(k2 + 1);
            }
        }
    }

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

void renderSphere(Shader& shader, unsigned int VAO, const std::vector<unsigned int>& indices, const SphereState& state)
{
    glm::mat4 model = glm::translate(glm::mat4(1.0f), state.position);
    model *= glm::mat4_cast(state.orientation);
    shader.setMat4("model", model);

    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, (GLsizei)indices.size(), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void initSphere(SphereState& s)
{
    float I = (2.0f / 5.0f) * s.mass * s.radius * s.radius;
    s.inertia = I;
    s.invInertia = (I > 0.0f) ? 1.0f / I : 0.0f;
}

void integrateRotation(SphereState& s, float dt)
{
    glm::quat omegaQuat(0.0f, s.angularVelocity.x, s.angularVelocity.y, s.angularVelocity.z);
    glm::quat dq = 0.5f * s.orientation * omegaQuat;

    s.orientation += dq * dt;
    s.orientation = glm::normalize(s.orientation);
}

static void solveStaticPlaneContact(SphereState& state, const glm::vec3& normal, const glm::vec3& contactPoint, float restitution, float friction)
{
    glm::vec3 r = contactPoint - state.position;
    glm::vec3 contactVelocity = state.velocity + glm::cross(state.angularVelocity, r);

    float velAlongNormal = glm::dot(contactVelocity, normal);
    if (velAlongNormal >= 0.0f)
        return;

    float jn = -(1.0f + restitution) * velAlongNormal * state.mass;
    glm::vec3 normalImpulse = jn * normal;

    state.velocity += normalImpulse / state.mass;   //normalImpulse -> momentum
    state.angularVelocity += state.invInertia * glm::cross(r, normalImpulse);

    contactVelocity = state.velocity + glm::cross(state.angularVelocity, r);

    glm::vec3 tangentVelocity = contactVelocity - glm::dot(contactVelocity, normal) * normal;
    float tangentSpeed = glm::length(tangentVelocity);

    if (tangentSpeed > 1e-6f)
    {
        glm::vec3 tangentDir = tangentVelocity / tangentSpeed;
        glm::vec3 rxT = glm::cross(r, tangentDir);

        float tangentDenom = (1.0f / state.mass) + state.invInertia * glm::dot(rxT, rxT); //translational resistance (1/mass) rotational resistance(invInertia * | r × t | ²)
        float jt = -glm::dot(contactVelocity, tangentDir) / tangentDenom; //Friction impulse (stop sliding)
        jt = glm::clamp(jt, -friction * jn, friction * jn);

        glm::vec3 frictionImpulse = jt * tangentDir;
        state.velocity += frictionImpulse / state.mass;
        state.angularVelocity += state.invInertia * glm::cross(r, frictionImpulse);
    }
}

void updateSpherePhysics(SphereState& state, float deltaTime)
{
    if (state.isSleeping)
    {
        float speed = glm::length(state.velocity);
        float spin = glm::length(state.angularVelocity);
        if (speed < 0.05f && spin < 0.05f)return;

        state.isSleeping = false;
        state.sleepTimer = 0.0f;
    }

    state.velocity += gravity * deltaTime;
    state.position += state.velocity * deltaTime;

    float floorY = 0.0f;
    float wallMin = -50.0f;
    float wallMax = 50.0f;
    float bounciness = 0.5f; //Restitiution [a measure of the "bounciness" or elasticity of a collision between two objects]
    float mu_floor = 0.6f;
    float mu_wall = 0.6f;

    //Wall Y or Floor
    if (state.position.y - state.radius < floorY)
    {
        state.position.y = floorY + state.radius;

        glm::vec3 normal = { 0.0f, 1.0f, 0.0f };
        glm::vec3 contactPoint = state.position - normal * state.radius;

        solveStaticPlaneContact(state, normal, contactPoint, bounciness, mu_floor);
    }

    //Wall X
    if (state.position.x - state.radius < wallMin)
    {
        state.position.x = wallMin + state.radius;

        glm::vec3 normal = { 1.0f, 0.0f, 0.0f };
        glm::vec3 contactPoint = state.position - normal * state.radius;

        solveStaticPlaneContact(state, normal, contactPoint, bounciness, mu_wall);
    }
    else if (state.position.x + state.radius > wallMax)
    {
        state.position.x = wallMax - state.radius;

        glm::vec3 normal = { -1.0f, 0.0f, 0.0f };
        glm::vec3 contactPoint = state.position - normal * state.radius;

        solveStaticPlaneContact(state, normal, contactPoint, bounciness, mu_wall);
    }

    //Wall Z
    if (state.position.z - state.radius < wallMin)
    {
        state.position.z = wallMin + state.radius;

        glm::vec3 normal = { 0.0f, 0.0f, 1.0f };
        glm::vec3 contactPoint = state.position - normal * state.radius;

        solveStaticPlaneContact(state, normal, contactPoint, bounciness, mu_wall);
    }
    else if (state.position.z + state.radius > wallMax)
    {
        state.position.z = wallMax - state.radius;

        glm::vec3 normal = { 0.0f, 0.0f, -1.0f };
        glm::vec3 contactPoint = state.position - normal * state.radius;

        solveStaticPlaneContact(state, normal, contactPoint, bounciness, mu_wall);
    }
    
    integrateRotation(state, deltaTime);
    

    float damping = std::pow(0.995f, deltaTime * 60.0f);
    state.angularVelocity *= damping;
    state.velocity *= damping;


    float linearSpeed = glm::length(state.velocity);
    float angularSpeed = glm::length(state.angularVelocity);

    const float sleepLinearThreshold = 0.05f;
    const float sleepAngularThreshold = 0.05f;
    const float sleepTimeThreshold = 1.0f;

    if (linearSpeed < sleepLinearThreshold && angularSpeed < sleepAngularThreshold)
    {
        state.sleepTimer += deltaTime;
        if (state.sleepTimer >= sleepTimeThreshold)
        {
            state.isSleeping = true;
            state.velocity = glm::vec3(0.0f);
            state.angularVelocity = glm::vec3(0.0f);
        }
    }
    else
    {
        state.sleepTimer = 0.0f;
    }
}

bool resolveSphereCollisionRotation(SphereState& a, SphereState& b, float restitution, float friction)
{
    glm::vec3 diff = a.position - b.position;
    float dist = glm::length(diff);
    if (dist < 1e-6f) return false;

    float penetration = (a.radius + b.radius) - dist;
    if (penetration <= 0.0f) return false;

    glm::vec3 normal = diff / dist;

    float totalInvMass = (1.0f / a.mass + 1.0f / b.mass);
    if (totalInvMass <= 0.0f) return false;

    const float slop = 0.01f;
    const float percent = 0.8f;

    float correctionMag = std::max(penetration - slop, 0.0f) / totalInvMass * percent;
    glm::vec3 correction = correctionMag * normal;

    a.position += correction * (1.0f / a.mass);
    b.position -= correction * (1.0f / b.mass);

    glm::vec3 contactPoint = a.position - normal * (a.radius - penetration * 0.5f);
    glm::vec3 ra = contactPoint - a.position;
    glm::vec3 rb = contactPoint - b.position;

    glm::vec3 va = a.velocity + glm::cross(a.angularVelocity, ra);
    glm::vec3 vb = b.velocity + glm::cross(b.angularVelocity, rb);
    glm::vec3 reVel = va - vb;

    float velAlongNormal = glm::dot(reVel, normal);
    if (velAlongNormal < 0.0f)
    {
        float invMassSum = 1.0f / a.mass + 1.0f / b.mass;

        glm::vec3 raXn = glm::cross(ra, normal);
        float termA = glm::dot(glm::cross(a.invInertia * raXn, ra), normal);

        glm::vec3 rbXn = glm::cross(rb, normal);
        float termB = glm::dot(glm::cross(b.invInertia * rbXn, rb), normal);

        float denom = invMassSum + termA + termB;
        if (denom <= 1e-6f) return false;

        float jn = -(1.0f + restitution) * velAlongNormal / denom;
        glm::vec3 impulse = jn * normal;

        a.velocity += impulse / a.mass;
        b.velocity -= impulse / b.mass;
        a.angularVelocity += a.invInertia * glm::cross(ra, impulse);
        b.angularVelocity -= b.invInertia * glm::cross(rb, impulse);

        glm::vec3 tangentVel = reVel - velAlongNormal * normal;
        if (glm::length(tangentVel) > 1e-6f)
        {
            glm::vec3 tangentDir = glm::normalize(tangentVel);
            float vt = glm::dot(reVel, tangentDir);
            glm::vec3 raXt = glm::cross(ra, tangentDir);
            glm::vec3 rbXt = glm::cross(rb, tangentDir);

            float tangentDenom = invMassSum + a.invInertia * glm::dot(raXt, raXt) + b.invInertia * glm::dot(rbXt, rbXt);
            if (tangentDenom <= 1e-6f) return true;

            float jt = -vt / tangentDenom;

            jt = glm::clamp(jt, -friction * jn, friction * jn);
            glm::vec3 frictionImpulse = jt * tangentDir;

            a.velocity += frictionImpulse / a.mass;
            b.velocity -= frictionImpulse / b.mass;

            a.angularVelocity += a.invInertia * glm::cross(ra, frictionImpulse);
            b.angularVelocity -= b.invInertia * glm::cross(rb, frictionImpulse);
        }
    }
          return true;
}

void handleSphereCollision(SphereState& a, SphereState& b)
{
    if (resolveSphereCollisionRotation(a, b, 0.8f, 1.0f))
    {
        a.isSleeping = false;
        b.isSleeping = false;
        a.sleepTimer = 0.0f;
        b.sleepTimer = 0.0f;
    }
}

void updateAllSpherePhysics(std::vector<SphereState>& spheres, float dt)
{
    for (auto& s : spheres)
        updateSpherePhysics(s, dt);

    for (size_t i = 0; i < spheres.size(); i++)
    {
        for (size_t j = i + 1; j < spheres.size(); j++)
        {
            handleSphereCollision(spheres[i], spheres[j]);
        }
    }
}