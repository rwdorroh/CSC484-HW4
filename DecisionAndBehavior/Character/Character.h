#ifndef CHARACTER_H
#define CHARACTER_H

#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <memory>
#include "../environment/IndoorGraph.h"
#include "../DecisionTree/DecisionTreeNode.h"

class Monster; // Forward declaration

class Character {
public:
    Character(const sf::Texture& texture, const IndoorGraph& g);

    void update(float dt);
    void draw(sf::RenderWindow& window);

    void buildDecisionTree(const Monster& monster);
    void reset();
    bool hasReachedGoal() const { return reachedGoal; }

    sf::Vector2f getPosition() const { return position; }

private:
    sf::Sprite sprite;
    sf::Vector2f position;
    sf::Vector2f velocity;

    const IndoorGraph& graph;

    std::shared_ptr<DecisionTreeNode> decisionRoot = nullptr;

    // Movement behaviors
    void wander();
    void seekGoal();
    void flee(const sf::Vector2f& monsterPos);

    // Vision
    bool canSeeGoal();

    // State
    int wanderTargetId = -1;
    bool _hasSeenGoal = false;
    bool hasPath = false;
    bool reachedGoal = false;
    int pathIndex = 0;
    std::vector<int> path;

    // Utility
    float distance(const sf::Vector2f& a, const sf::Vector2f& b) {
        return std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y));
    }
};

#endif
