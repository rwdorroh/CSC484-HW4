#ifndef LEARNED_MONSTER_H
#define LEARNED_MONSTER_H

#include <SFML/Graphics.hpp>
#include "../environment/IndoorGraph.h"
#include <string>
#include <vector>

class LearnedMonster {
public:
    LearnedMonster(const IndoorGraph& g);

    void update(float dt, const sf::Vector2f& characterPos, bool canSee, bool hasSeen, int monsterRoom, int characterRoom, float dist);
    void draw(sf::RenderWindow& window);
    void reset();

    sf::Vector2f getPosition() const { return position; }
    std::string getCurrentAction() const { return currentAction; }

private:
    const IndoorGraph& graph;
    sf::Vector2f position;
    sf::Vector2f velocity;

    std::string currentAction = "IDLE";

    int wanderTargetId = -1;

    // Tree representation
    struct TreeNode {
        std::string value;
        TreeNode* left = nullptr;
        TreeNode* right = nullptr;

        TreeNode(const std::string& val) : value(val) {}
    };

    TreeNode* root = nullptr;

    // Methods
    void buildTreeFromFile(const std::string& filename);
    std::string classify(int monsterRoom, bool canSee, bool hasSeen, int characterRoom, const std::string& distanceCategory);
    void doWander();
    void doSeek(int targetRoom);

    float distance(const sf::Vector2f& a, const sf::Vector2f& b) const;
};

#endif // LEARNED_MONSTER_H
