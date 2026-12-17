#include "Fountain.h"
#include "Geometry.h"

#include <algorithm>
#include <cmath>

namespace team21 {
namespace {
constexpr float tau = 6.28318531f;
constexpr float waterLevel = 0.518f;
constexpr float gravity = 9.81f;
constexpr float drag = 0.12f;
constexpr float rippleLife = 0.64f;
}

void Fountain::emit(Drop& drop, int jet) {
    auto random = [&](float low, float high) {
        return std::uniform_real_distribution<float>(low, high)(generator);
    };
    const bool central = jet == 0;
    const float angle = central ? random(0, tau) : (jet - 1) * tau / 8;
    const glm::vec3 radial{std::cos(angle), 0, std::sin(angle)};
    const float pulse = std::sin(tau * time / 4 + (alternating ? jet * tau / 8 : 0));
    const float vertical = central ? 8.25f + 0.32f * pulse : 4.9f + 1.1f * pulse;
    drop.position = central ? glm::vec3{0, 1.39f, 0} : radial * 2.58f;
    if (!central) drop.position.y = 0.59f;
    drop.velocity = radial * (central ? random(0.82f, 1.22f) : random(-1.32f, -1.16f));
    drop.velocity += glm::vec3{random(-0.09f, 0.09f), vertical + random(-0.16f, 0.16f),
                               random(-0.09f, 0.09f)};
    drop.age = 0;
    drop.lifetime = central ? random(1.55f, 2.05f) : random(1.08f, 1.48f);
}

void Fountain::reset() {
    generator.seed(21);
    alternating = false;
    nextRipple = 0;
    ripples.fill(Ripple{});
    time = -2;
    // Stagger the emitters so all nine streams are established on the first frame.
    for (int i = 0; i < static_cast<int>(drops.size()); ++i) {
        drops[i] = {};
        drops[i].age = i < 96 ? -1.65f * i / 96 : -1.02f * (i - 96) / 192;
    }
    update(2, 1);
}

void Fountain::update(float dt, float wind) {
    constexpr float maxStep = 1.0f / 120;
    const glm::vec3 acceleration{0.23f * wind, -gravity, 0.07f * wind};
    while (dt > 0) {
        const float step = std::min(dt, maxStep);
        dt -= step;
        time += step;
        for (auto& ring : ripples) ring.age += step;
        for (int i = 0; i < static_cast<int>(drops.size()); ++i) {
            auto& drop = drops[i];
            drop.age += step;
            if (drop.age < 0) continue;
            // Semi-implicit Euler, velocity first as in Lecture 17.
            drop.velocity += (acceleration - drag * drop.velocity) * step;
            drop.position += drop.velocity * step;
            const bool landed = drop.position.y <= waterLevel;
            if (landed && drop.lifetime > 0 && i % 9 == 0) {
                auto& ring = ripples[nextRipple++ % ripples.size()];
                ring.center = drop.position;
                ring.center.y = waterLevel + 0.014f;
                ring.age = 0;
            }
            if (landed || drop.age >= drop.lifetime) {
                emit(drop, i < 96 ? 0 : 1 + i % 8);
            }
        }
    }
}

void Fountain::draw(bool night) const {
    glPushMatrix();
    glTranslatef(fountainX, 0, fountainZ);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    const float brightness = night ? 0.85f : 1;
    glBegin(GL_TRIANGLES);
    for (const auto& drop : drops) {
        const float age = drop.age / drop.lifetime;
        const auto& p = drop.position;
        const glm::vec3 tail = p - 0.031f * drop.velocity;
        const float radius = 0.034f - 0.017f * age;
        glColor3f(brightness * (0.46f + 0.39f * age), brightness * 0.88f, brightness);
        for (const auto& axis : {glm::vec3{radius, 0, 0}, glm::vec3{0, 0, radius}}) {
            const auto left = p - axis;
            const auto right = p + axis;
            glVertex3fv(&left.x);
            glVertex3fv(&right.x);
            glVertex3fv(&tail.x);
        }
    }
    glEnd();
    for (const auto& ring : ripples) {
        if (ring.age >= rippleLife) continue;
        const float u = ring.age / rippleLife;
        const float radius = 0.04f + 0.21f * u;
        glColor3f(0.75f - 0.4f * u, 0.93f - 0.36f * u, 1 - 0.4f * u);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 12; ++i) {
            const float angle = tau * i / 12;
            glVertex3f(ring.center.x + radius * std::cos(angle), ring.center.y,
                       ring.center.z + radius * std::sin(angle));
        }
        glEnd();
    }
    glPopAttrib();
    glPopMatrix();
}

}  // namespace team21
