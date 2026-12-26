#ifndef L_MASH_H_
#define L_MASH_H_

#include "common.h"

typedef struct Vertex {
    float position[3];
    float color[3];
} Vertex;

constexpr Vertex vertices[] = {
    { .position = { -0.5f, 0.5f, 0.0f }, .color = { 1.0f, 0.0f, 0.0f } },
    { .position = { 0.0f, -0.5f, 0.0f }, .color = { 0.0f, 1.0f, 0.0f } },
    { .position = { 0.5f, 0.5f, 0.0f }, .color = { 0.0f, 0.0f, 1.0f } },
};

constexpr uint32_t vertexCount = ARRAY_SIZE(vertices);
    
#endif
