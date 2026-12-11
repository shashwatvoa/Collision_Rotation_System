#include "Mainfold.h"
#include "Clipper.h"
#include "CollisionFeature.h"

#include <glm/geometric.hpp>

void ContactMainfold::Build(
    RigidBody* A,
    RigidBody* B,
    const SATResult& sat)
{
    Clear();

    bodyA = A;
    bodyB = B;

    normal = sat.normal;
    penetration = sat.penetration;

    if (sat.referenceIsA)
    {
        referenceFace =
            CollisionFeature::GetFace(
                *A,
                sat.referenceAxis,
                true);

        incidentFace =
            CollisionFeature::GetIncidentFace(
                *B,
                sat.normal);
    }
    else
    {
        referenceFace = CollisionFeature::GetFace(*B, sat.referenceAxis, false);

        incidentFace = CollisionFeature::GetIncidentFace(*A, -sat.normal);
    }

    std::vector<ClipVertex> clipped =
        Clipper::ClipFace(
            referenceFace,
            incidentFace);

    if (clipped.empty())
        return;

    float referenceOffset =
        glm::dot(referenceFace.normal, referenceFace.vertices[0]);

    for (const ClipVertex& vertex : clipped)
    {
        float distance =
            glm::dot(
                referenceFace.normal,
                vertex.position)
            - referenceOffset;

        if (distance <= 0.0f)
        {
            AddContact(vertex.position, -distance);
        }
    }

    if (contactCount == 0)
        return;

    for (int i = 0; i < contactCount; i++)
    {
        contacts[i].normal = normal;

        contacts[i].rA = contacts[i].position - bodyA -> transform.position;

        contacts[i].rB = contacts[i].position - bodyB -> transform.position;
    }
}