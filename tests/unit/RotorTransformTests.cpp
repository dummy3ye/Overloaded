#include <cmath>

#include "TestSupport.hpp"
#include "game/Collision.hpp"
#include "renderer/RotorTransform.hpp"

using namespace overloaded;

namespace {

bool nearly(float a, float b) {
    return std::fabs(a - b) < 1e-4f;
}

} // namespace

OV_TEST(renderedOffsetArmCenterMatchesItsCollisionCenter) {
    game::RotorLayer layer;
    layer.angle = 0.4f;
    layer.hubRadius = 0.0f;

    game::RotorArm arm;
    arm.angleOffset = 1.57079632679f;
    arm.offset = {2.0f, -1.0f};
    arm.outerRadius = 6.0f;
    arm.halfWidth = 0.4f;
    layer.arms.push_back(arm);

    const glm::mat4 model = renderer::rotorArmModelMatrix({0.0f, 0.0f, 0.0f}, layer, arm);
    const glm::vec4 renderedCenter = model * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    const glm::vec2 expected = game::rotate2D(arm.offset, layer.angle) +
                               game::rotate2D({3.0f, 0.0f}, layer.angle + arm.angleOffset);

    OV_CHECK(nearly(renderedCenter.x, expected.x));
    OV_CHECK(nearly(renderedCenter.z, expected.y));
    OV_CHECK(game::layerIntersects(layer, expected, 0.2f));
}
