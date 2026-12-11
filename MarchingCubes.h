#pragma once
#include <vector>
#include <glm/glm.hpp>


struct  Triangle {

	glm::vec3 a;
	glm::vec3 b;
	glm::vec3 c;
};

class MarchingCubes {
	public:

		std::vector<Triangle> triangles;

		MarchingCubes(int sizeX, int sizeY, int sizeZ);
		void generateDensity();
		void generateMesh();
		void uploadMesh();
		void render();

	private:
		glm::vec3 vertexInterp(float iso, glm::vec3 p1, glm::vec3 p2, float v1, float v2);
		float sampleDensity(int x, int y, int z);

		int sizeX, sizeY, sizeZ;
		float isoLevel = 0.0f;

		std::vector<float> mesh;

		unsigned int VAO = 0, VBO = 0;

};