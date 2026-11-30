#include "renderer/MeshFactory.hpp"

#include <cmath>
#include <vector>

#include "utils/MathUtils.hpp"

namespace overloaded::renderer::meshFactory {

Mesh createCube() {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;

    const glm::vec3 normals[6] = {{1, 0, 0},  {-1, 0, 0}, {0, 1, 0},
                                  {0, -1, 0}, {0, 0, 1},  {0, 0, -1}};
    for (const glm::vec3 &n : normals) {
        const glm::vec3 u = (std::abs(n.y) > 0.5f) ? glm::vec3(1, 0, 0) : glm::vec3(0, 1, 0);
        const glm::vec3 v = glm::cross(n, u);
        const auto base = static_cast<std::uint32_t>(vertices.size());
        const glm::vec2 corners[4] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
        for (const glm::vec2 &c : corners) {
            Vertex vertex;
            vertex.position = n * 0.5f + u * (0.5f * c.x) + v * (0.5f * c.y);
            vertex.normal = n;
            vertex.uv = (c + 1.0f) * 0.5f;
            vertices.push_back(vertex);
        }
        for (std::uint32_t i : {0u, 1u, 2u, 0u, 2u, 3u})
            indices.push_back(base + i);
    }
    return Mesh(vertices, indices);
}

Mesh createWedgeBlade(float innerScale) {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;

    const float innerHalf = 0.5f * innerScale;
    const float outerHalf = 0.5f;
    const float slope = outerHalf - innerHalf;

    const auto addQuad = [&](const glm::vec3 &a, const glm::vec3 &b, const glm::vec3 &c,
                             const glm::vec3 &d, const glm::vec3 &normal) {
        const auto base = static_cast<std::uint32_t>(vertices.size());
        vertices.push_back({a, normal, {0.0f, 0.0f}});
        vertices.push_back({b, normal, {1.0f, 0.0f}});
        vertices.push_back({c, normal, {1.0f, 1.0f}});
        vertices.push_back({d, normal, {0.0f, 1.0f}});
        for (std::uint32_t i : {0u, 1u, 2u, 0u, 2u, 3u})
            indices.push_back(base + i);
    };

    // Top and bottom.
    addQuad({-0.5f, 0.5f, -innerHalf}, {0.5f, 0.5f, -outerHalf}, {0.5f, 0.5f, outerHalf},
            {-0.5f, 0.5f, innerHalf}, {0.0f, 1.0f, 0.0f});
    addQuad({-0.5f, -0.5f, innerHalf}, {0.5f, -0.5f, outerHalf}, {0.5f, -0.5f, -outerHalf},
            {-0.5f, -0.5f, -innerHalf}, {0.0f, -1.0f, 0.0f});

    // Hub and tip caps.
    addQuad({-0.5f, -0.5f, innerHalf}, {-0.5f, -0.5f, -innerHalf}, {-0.5f, 0.5f, -innerHalf},
            {-0.5f, 0.5f, innerHalf}, {-1.0f, 0.0f, 0.0f});
    addQuad({0.5f, -0.5f, -outerHalf}, {0.5f, -0.5f, outerHalf}, {0.5f, 0.5f, outerHalf},
            {0.5f, 0.5f, -outerHalf}, {1.0f, 0.0f, 0.0f});

    // Slanted leading and trailing faces.
    const glm::vec3 leading = glm::normalize(glm::vec3(-slope, 0.0f, 1.0f));
    const glm::vec3 trailing = glm::normalize(glm::vec3(-slope, 0.0f, -1.0f));
    addQuad({-0.5f, -0.5f, innerHalf}, {0.5f, -0.5f, outerHalf}, {0.5f, 0.5f, outerHalf},
            {-0.5f, 0.5f, innerHalf}, leading);
    addQuad({-0.5f, 0.5f, -innerHalf}, {0.5f, 0.5f, -outerHalf}, {0.5f, -0.5f, -outerHalf},
            {-0.5f, -0.5f, -innerHalf}, trailing);

    return Mesh(vertices, indices);
}

Mesh createCylinder(int sides) {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;

    // Side wall
    for (int i = 0; i <= sides; ++i) {
        const float a = utils::twoPi * static_cast<float>(i) / static_cast<float>(sides);
        const float x = std::cos(a);
        const float z = std::sin(a);
        const float u = static_cast<float>(i) / static_cast<float>(sides);
        vertices.push_back({{0.5f * x, 0.5f, 0.5f * z}, {x, 0.0f, z}, {u, 1.0f}});
        vertices.push_back({{0.5f * x, -0.5f, 0.5f * z}, {x, 0.0f, z}, {u, 0.0f}});
    }
    for (int i = 0; i < sides; ++i) {
        const auto k = static_cast<std::uint32_t>(i * 2);
        for (std::uint32_t o : {0u, 1u, 2u, 2u, 1u, 3u})
            indices.push_back(k + o);
    }

    // Caps
    for (const float sign : {1.0f, -1.0f}) {
        const auto center = static_cast<std::uint32_t>(vertices.size());
        vertices.push_back({{0.0f, 0.5f * sign, 0.0f}, {0.0f, sign, 0.0f}, {0.5f, 0.5f}});
        for (int i = 0; i <= sides; ++i) {
            const float a = utils::twoPi * static_cast<float>(i) / static_cast<float>(sides);
            vertices.push_back({{0.5f * std::cos(a), 0.5f * sign, 0.5f * std::sin(a)},
                                {0.0f, sign, 0.0f},
                                {0.0f, 0.0f}});
        }
        for (int i = 0; i < sides; ++i) {
            indices.push_back(center);
            indices.push_back(center + 1 + static_cast<std::uint32_t>(i));
            indices.push_back(center + 2 + static_cast<std::uint32_t>(i));
        }
    }
    return Mesh(vertices, indices);
}

Mesh createTube(float radius, float height, int sides) {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    const float halfHeight = height * 0.5f;

    for (int i = 0; i < sides; ++i) {
        const float a0 = utils::twoPi * static_cast<float>(i) / static_cast<float>(sides);
        const float a1 = utils::twoPi * static_cast<float>(i + 1) / static_cast<float>(sides);
        const float mid = (a0 + a1) * 0.5f;
        const glm::vec3 normal(-std::cos(mid), 0.0f, -std::sin(mid));
        const float face = static_cast<float>(i);

        const auto base = static_cast<std::uint32_t>(vertices.size());
        vertices.push_back(
            {{radius * std::cos(a0), -halfHeight, radius * std::sin(a0)}, normal, {0.0f, face}});
        vertices.push_back(
            {{radius * std::cos(a1), -halfHeight, radius * std::sin(a1)}, normal, {1.0f, face}});
        vertices.push_back(
            {{radius * std::cos(a1), halfHeight, radius * std::sin(a1)}, normal, {1.0f, face}});
        vertices.push_back(
            {{radius * std::cos(a0), halfHeight, radius * std::sin(a0)}, normal, {0.0f, face}});
        for (std::uint32_t o : {0u, 1u, 2u, 0u, 2u, 3u})
            indices.push_back(base + o);
    }
    return Mesh(vertices, indices);
}

} // namespace overloaded::renderer::meshFactory
