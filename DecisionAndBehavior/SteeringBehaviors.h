#ifndef STEERING_BEHAVIORS_H
#define STEERING_BEHAVIORS_H

#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include "environment/IndoorGraph.h"

inline sf::Vector2f normalize(const sf::Vector2f& v) {
    float length = std::sqrt(v.x * v.x + v.y * v.y);
    return (length != 0) ? v / length : sf::Vector2f(0.f, 0.f);
}

inline float distance(const sf::Vector2f& a, const sf::Vector2f& b) {
    return std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y));
}

namespace SteeringBehaviors {

    inline sf::Vector2f wander(const sf::Vector2f& currentPos, const IndoorGraph& graph, sf::Vector2f& targetOut) {
        const std::vector<Node>& nodes = graph.getNodes();
        int randomIndex = std::rand() % nodes.size();
        targetOut = nodes[randomIndex].position;

        sf::Vector2f direction = normalize(targetOut - currentPos);
        float speed = 60.f;
        return direction * speed;
    }

    inline sf::Vector2f seek(const sf::Vector2f& currentPos, const sf::Vector2f& targetPos, float speed = 80.f) {
        sf::Vector2f direction = normalize(targetPos - currentPos);
        return direction * speed;
    }

    inline sf::Vector2f flee(const sf::Vector2f& currentPos, const sf::Vector2f& threatPos, float speed = 100.f) {
        sf::Vector2f direction = normalize(currentPos - threatPos);
        return direction * speed;
    }

        inline float mapToRange(float angle) {
        while (angle > 180.f) angle -= 360.f;
        while (angle < -180.f) angle += 360.f;
        return angle;
    }

    inline float align(
        float currentOrientation,
        const sf::Vector2f& velocity,
        float maxAngularSpeed = 600.f,   // degrees per second
        float alignThreshold = 0.01f
    ) {
        if (std::hypot(velocity.x, velocity.y) < alignThreshold) {
            return 0.f;  // No angular change if not moving
        }

        float targetAngle = std::atan2(velocity.y, velocity.x) * 180.f / 3.14159f;
        float delta = mapToRange(targetAngle - currentOrientation);

        float rotationSpeed = std::clamp(delta, -maxAngularSpeed, maxAngularSpeed);
        return rotationSpeed;
    }

}

#endif // STEERING_BEHAVIORS_H
