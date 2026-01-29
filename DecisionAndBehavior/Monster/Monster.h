#ifndef MONSTER_H
#define MONSTER_H

#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>
#include <cmath>
#include "../environment/IndoorGraph.h"
#include "../BehaviorTree/BehaviorTreeNode.h"

class Monster {
public:
    Monster(const sf::Texture& texture, const IndoorGraph& g, const sf::Vector2f& initialCharacterPos);

    void update(float dt, const sf::Vector2f& characterPos);
    void draw(sf::RenderWindow& window);
    void reset();

    void buildBehaviorTree();

    bool canSeeCharacter() const;
    sf::Vector2f getPosition() const { return position; }

    BTStatus idleScan();
    BTStatus seek();
    BTStatus wander();

private:
    sf::ConvexShape triangle;
    sf::Vector2f position;
    sf::Vector2f velocity;

    const IndoorGraph& graph;
    sf::Vector2f characterLastSeen;

    // Behavior Tree root
    std::shared_ptr<BehaviorTreeNode> behaviorRoot;

    void clampToBounds(sf::Vector2f& pos);

    // Pathfinding memory
    bool hasSeenCharacter = false;
    bool hasPath = false;
    int lastSeenNodeId = -1;
    std::vector<int> path;
    int pathIndex = 0;

    // Wandering
    int wanderTargetId = -1;
    bool isWandering = false;

    // Idle scanning
    bool lastActionWasIdle = false;
    bool isScanning = false;
    float scanTime = 0.f;
    float scanTimer = 0.f;
    float scanInterval = 0.8f;
    int scanDirectionIndex = 0;

    std::string currentAction = "IDLE";

    float distance(const sf::Vector2f& a, const sf::Vector2f& b) const {
        return std::sqrt((b.x - a.x)*(b.x - a.x) + (b.y - a.y)*(b.y - a.y));
    }
};

// Helper for pathfinding and visibility
int getClosestNodeId(const sf::Vector2f& pos, const IndoorGraph& graph);

#endif // MONSTER_H
