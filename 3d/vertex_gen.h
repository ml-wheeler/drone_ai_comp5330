#define _USE_MATH_DEFINES
#include <vector>
#include <cmath>

void createSphere(
    std::vector<float>& vertices,
    std::vector<unsigned int>& indices,
    int sectors,
    int stacks
){
    float radius = 1.0;
    const float pi = 3.14159265358979323846f;
    for (int i = 0; i <= stacks; i++) {
        float phi = pi * i/stacks;

        for (int j = 0; j <= sectors; j++) {
            float theta = 2.0f * pi * j/sectors;
            float x = radius * sin(phi) * cos(theta);
            float y = radius * cos(phi);
            float z = radius * sin(phi) * sin(theta);

            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(z);
        }
    }

    for (int i = 0; i < stacks; i++) {
        for (int j = 0; j <= sectors; j++){
            unsigned int first = i * (sectors + 1) + j;
            unsigned int second = first + sectors + 1;

            indices.push_back(first);
            indices.push_back(second);
            indices.push_back(first + 1);
            
            indices.push_back(second);
            indices.push_back(second + 1);
            indices.push_back(first + 1);
        }
    }
}



void create_grid(std::vector<float> &gridVertices, int gridSize){
    for (int i = -gridSize; i <= gridSize; i++){
        float p = (float) i;

        // Grid parallel to x axis

        gridVertices.push_back(-gridSize);
        gridVertices.push_back(0.0f);
        gridVertices.push_back(p);

        gridVertices.push_back(gridSize);
        gridVertices.push_back(0.0f);
        gridVertices.push_back(p);

        // Grid parallel to z axis

        gridVertices.push_back(p);
        gridVertices.push_back(0.0f);
        gridVertices.push_back(-gridSize);

        gridVertices.push_back(p);
        gridVertices.push_back(0.0f);
        gridVertices.push_back(gridSize);
    }

    gridVertices.push_back(0.0f);
    gridVertices.push_back(-gridSize);
    gridVertices.push_back(0.0f);

    gridVertices.push_back(0.0f);
    gridVertices.push_back(gridSize);
    gridVertices.push_back(0.0f);
}