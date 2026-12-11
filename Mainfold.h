#pragma once

#include "RigidBody.h"
#include "Contact.h"
#include "Face.h"
#include "SAT.h"

constexpr int MAX_CONTACT_POINTS = 4;

struct ContactMainfold {

	RigidBody* bodyA;
	RigidBody* bodyB;

	Face referenceFace;
	Face incidentFace;
	
	glm::vec3 normal;
	float penetration;

	int pointCount;

	ContactPoint contacts[MAX_CONTACT_POINTS];
	int contactCount;

	void Clear();
	ContactMainfold();
	bool AddContact(const glm::vec3 point, float penetration);
	void Build(RigidBody* A, RigidBody* B, const SATResult& sat);

};