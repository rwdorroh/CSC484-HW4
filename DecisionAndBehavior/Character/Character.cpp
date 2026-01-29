#include "Character.h"
#include <iostream>
#include <random>
#include <chrono>
#include "../SteeringBehaviors.h"
#include "../DecisionTree/ActionNode.h"
#include "../DecisionTree/ConditionNode.h"
#include "../Monster/Monster.h"
#include "PathFinding.h"

Character::Character(const sf::Texture& texture, const IndoorGraph& g)
    : sprite(texture), graph(g) {
    sprite.setOrigin(texture.getSize().x / 2, texture.getSize().y / 2);
    position = graph.getNodes()[6].position;  // Start at bottom-left
}

void Character::update(float dt) {

    if (decisionRoot) {
        decisionRoot->evaluate();
    }

    position += velocity * dt;

    if (std::hypot(velocity.x, velocity.y) > 0.1f) {
        float angle = std::atan2(velocity.y, velocity.x) * 180.f / 3.14159f;
        sprite.setRotation(angle);
    }

    sprite.setPosition(position);
}

void Character::draw(sf::RenderWindow& window) {
    window.draw(sprite);
}

bool Character::canSeeGoal() {
    const sf::Vector2f& goalPos = graph.getNodes()[2].position;

    int closestId = 0;
    float closestDist = std::numeric_limits<float>::max();
    for (const auto& node : graph.getNodes()) {
        float dist = distance(position, node.position);
        if (dist < closestDist) {
            closestDist = dist;
            closestId = node.id;
        }
    }

    return (closestId == 0 || closestId == 1 || closestId == 5);
}

void Character::wander() {
    int currentId = 0;
    float closest = std::numeric_limits<float>::max();
    for (const auto& node : graph.getNodes()) {
        float dist = distance(position, node.position);
        if (dist < closest) {
            closest = dist;
            currentId = node.id;
        }
    }

    if (wanderTargetId != -1 &&
        distance(position, graph.getNodes()[wanderTargetId].position) < 5.f) {
        position = graph.getNodes()[wanderTargetId].position;
        wanderTargetId = -1;
    }

    if (wanderTargetId == -1) {
        std::vector<int> neighbors;
        for (const auto& edge : graph.getEdges()) {
            if (edge.fromId == currentId)
                neighbors.push_back(edge.toId);
        }

        if (!neighbors.empty()) {
            static std::mt19937 rng(std::chrono::steady_clock::now().time_since_epoch().count());
            std::uniform_int_distribution<int> dist(0, neighbors.size() - 1);
            wanderTargetId = neighbors[dist(rng)];
        } else {
            velocity = sf::Vector2f(0.f, 0.f);
            return;
        }
    }

    sf::Vector2f target = graph.getNodes()[wanderTargetId].position;
    velocity = SteeringBehaviors::seek(position, target);

    if (canSeeGoal()) {
        _hasSeenGoal = true;
    }
}

void Character::seekGoal() {
    if (!hasPath) {
        int currentId = 0;
        float closest = std::numeric_limits<float>::max();
        for (const auto& node : graph.getNodes()) {
            float dist = distance(position, node.position);
            if (dist < closest) {
                closest = dist;
                currentId = node.id;
            }
        }

        path = aStarPath(graph, currentId, 2);  // 2 = goal node
        pathIndex = 0;
        hasPath = true;
        reachedGoal = false;
    }

    if (pathIndex < path.size()) {
        sf::Vector2f target = graph.getNodes()[path[pathIndex]].position;

        if (distance(position, target) < 5.f) {
            position = target;
            ++pathIndex;
        } else {
            velocity = SteeringBehaviors::seek(position, target);
        }
    } else {
        velocity = sf::Vector2f(0.f, 0.f);
        if (!reachedGoal) {
            reachedGoal = true;
        }
    }
}

void Character::flee(const sf::Vector2f& monsterPos) {
    if (!_hasSeenGoal) {
        wander();
        return;
    }

    sf::Vector2f diff = position - monsterPos;
    if (diff.x > 0 && diff.y > 0) {
        // Monster is behind; try lateral escape
        int currentId = 0;
        float closest = std::numeric_limits<float>::max();
        for (const auto& node : graph.getNodes()) {
            float d = distance(position, node.position);
            if (d < closest) {
                closest = d;
                currentId = node.id;
            }
        }

        std::vector<int> lateral;
        for (const auto& edge : graph.getEdges()) {
            if (edge.fromId == currentId) {
                int dx = edge.toId % 3 - currentId % 3;
                int dy = edge.toId / 3 - currentId / 3;
                if (dx != 0 && dy == 0) {
                    lateral.push_back(edge.toId);
                }
            }
        }

        if (!lateral.empty()) {
            int pick = lateral[std::rand() % lateral.size()];
            wanderTargetId = pick;
            velocity = SteeringBehaviors::seek(position, graph.getNodes()[pick].position);
        } else {
            seekGoal();
        }
    } else {
        seekGoal();
    }
}

void Character::reset() {
    position = graph.getNodes()[6].position;
    velocity = sf::Vector2f(0.f, 0.f);
    pathIndex = 0;
    hasPath = false;
    _hasSeenGoal = false;
    wanderTargetId = -1;
}

void Character::buildDecisionTree(const Monster& monster) {
    auto wanderNode = std::make_shared<ActionNode>([this]() {
        this->wander();
    });

    auto seekNode = std::make_shared<ActionNode>([this]() {
        this->seekGoal();
    });

    auto fleeNode = std::make_shared<ActionNode>([this, &monster]() {
        this->flee(monster.getPosition());
    });

    auto monsterChasing = std::make_shared<ConditionNode>([&monster]() {
        return monster.canSeeCharacter();
    }, fleeNode, seekNode);

    auto seenGoal = std::make_shared<ConditionNode>([this]() {
        return _hasSeenGoal;
    }, monsterChasing, wanderNode);

    decisionRoot = seenGoal;
}
