#pragma  once
#include <vector>

class Perlin {
public:
	Perlin(int seed = 227);
	double noice(double x, double y, double z = 0.0);

private:
	std::vector<int> p;
	double fade(double t);
	double lerp(double t, double a, double b);
	double grad(int hash, double x, double y, double z);

};