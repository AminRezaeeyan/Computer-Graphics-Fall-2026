#pragma once

#include <citylab/CityLab.h>
#include <array>
#include <random>

namespace team21 {

inline constexpr float fountainX = -11.5f, fountainZ = 11.0f;
inline constexpr float basinScale = 1.12f;

class Fountain {
public:
    void reset();
    void togglePattern() { alternating = !alternating; }
    void update(float dt, float wind);
    void draw(bool night, bool distant) const;

private:
    struct Drop {
        glm::vec3 position{}, velocity{};
        float age = 0, lifetime = 0;
    };
    struct Ripple {
        glm::vec3 center{};
        float age = 1;
    };
    float launchSpeed(int jet, float launchTime) const;
    void emit(Drop& drop, int jet);
    void shapeStreams(glm::vec3 acceleration);
    std::array<std::array<glm::vec3, 19>, 9> streams{};
    std::array<Drop, 288> drops{};
    std::array<Ripple, 14> ripples{};
    std::mt19937 generator{21};
    float time = 0;
    bool alternating = false;
    float pattern = 0;
    unsigned nextRipple = 0;
};

}  // namespace team21
