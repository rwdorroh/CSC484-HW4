#include "LearnedMonster.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <stack>
#include <cmath>
#include <random>
#include "../SteeringBehaviors.h"
#include "../Character/PathFinding.h"

// Optional if not included from a shared header
int getClosestNodeId(const sf::Vector2f& pos, const IndoorGraph& graph);

// Simple Tree Node structure
struct TreeNode {
    std::string value;
    TreeNode* left = nullptr;
    TreeNode* right = nullptr;

    TreeNode(const std::string& val) : value(val) {}
};

LearnedMonster::LearnedMonster(const IndoorGraph& g)
    : graph(g) {
    position = graph.getNodes()[4].position;
    velocity = sf::Vector2f(0.f, 0.f);
    buildTreeFromFile("learned_monster_tree.txt");
}

void LearnedMonster::buildTreeFromFile(const std::string& filename) {
    std::ifstream infile(filename);
    if (!infile.is_open()) {
        std::cerr << "[LearnedMonster] Failed to open tree file\n";
        return;
    }

    std::string line;
    std::stack<std::pair<TreeNode*, int>> stack;

    while (std::getline(infile, line)) {
        if (line.empty()) continue;

        // Count depth by number of leading spaces (each level indented by 2 spaces or tabs)
        int depth = 0;
        while (depth < line.size() && (line[depth] == ' ' || line[depth] == '\t')) depth++;

        std::string content = line.substr(depth);
        TreeNode* node = new TreeNode(content);

        // First line is root
        if (stack.empty()) {
            root = node;
            stack.push({ node, depth });
        } else {
            // Pop until we find a parent at a lower depth
            while (!stack.empty() && stack.top().second >= depth)
                stack.pop();

            if (!stack.empty()) {
                TreeNode* parent = stack.top().first;
                if (!parent->left)
                    parent->left = node;
                else if (!parent->right)
                    parent->right = node;
                else
                    std::cerr << "[TreeBuilder] Warning: extra child for node: " << parent->value << "\n";
            }
            stack.push({ node, depth });
        }
    }
}


std::string LearnedMonster::classify(int monsterRoom, bool canSee, bool hasSeen, int characterRoom, const std::string& distanceCategory) {
    if (!root) {
        std::cerr << "[LearnedMonster] ERROR: Decision tree root is null!\n";
        return "IDLE";
    }

    TreeNode* current = root;

    while (current) {
        std::string val = current->value;
        std::cout << "[Trace] Node: " << val << "\n";

        // Trim leading "IF " if present
        if (val.rfind("IF ", 0) == 0)
            val = val.substr(3);

        // Leaf node
        if (val == "IDLE" || val == "WANDER" || val == "SEEK")
            return val;

        // Split key and value
        auto pos = val.find("==");
        if (pos == std::string::npos) pos = val.find("="); // just in case

        if (pos != std::string::npos) {
            std::string key = val.substr(0, pos);
            std::string value = val.substr(pos + ((val[pos + 1] == '=') ? 2 : 1));
            key.erase(std::remove_if(key.begin(), key.end(), ::isspace), key.end());
            value.erase(std::remove_if(value.begin(), value.end(), ::isspace), value.end());

            // Match conditions
            if (key == "canSee") {
                current = (canSee == (value == "1" || value == "true")) ? current->left : current->right;
            } else if (key == "hasSeen") {
                current = (hasSeen == (value == "1" || value == "true")) ? current->left : current->right;
            } else if (key == "distance_binned") {
                current = (distanceCategory == value) ? current->left : current->right;
            } else if (key == "monsterRoom") {
                current = (monsterRoom == std::stoi(value)) ? current->left : current->right;
            } else {
                current = current->right; // Fallback
            }
        } else {
            current = current->right; // malformed condition?
        }
    }

    return "IDLE"; // fallback
}



void LearnedMonster::update(float dt, const sf::Vector2f& characterPos, bool canSee, bool hasSeen, int monsterRoom, int characterRoom, float dist) {
    position += velocity * dt;

    std::string distCat = "far";
    if (dist < 60) distCat = "close";
    else if (dist < 150) distCat = "medium";

    std::string action = classify(monsterRoom, canSee, hasSeen, characterRoom, distCat);
    currentAction = action;

    std::cout << "[LearnedMonster] Action: " << action << ", Pos: (" << position.x << ", " << position.y << ")\n";

    if (action == "WANDER") {
        doWander();
    } else if (action == "SEEK") {
        doSeek(characterRoom);
    } else {
        velocity = sf::Vector2f(0.f, 0.f);
    }
}

void LearnedMonster::doWander() {
    int currentId = getClosestNodeId(position, graph);
    if (wanderTargetId != -1 && distance(position, graph.getNodes()[wanderTargetId].position) < 5.f) {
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
            static std::mt19937 rng(std::random_device{}());
            std::uniform_int_distribution<int> dist(0, neighbors.size() - 1);
            wanderTargetId = neighbors[dist(rng)];
        } else {
            velocity = sf::Vector2f(0.f, 0.f);
            return;
        }
    }

    sf::Vector2f target = graph.getNodes()[wanderTargetId].position;
    velocity = SteeringBehaviors::seek(position, target);
}

void LearnedMonster::doSeek(int targetId) {
    sf::Vector2f target = graph.getNodes()[targetId].position;
    if (distance(position, target) < 5.f) {
        position = target;
        velocity = sf::Vector2f(0.f, 0.f);
    } else {
        velocity = SteeringBehaviors::seek(position, target);
    }
}

void LearnedMonster::draw(sf::RenderWindow& window) {
    sf::ConvexShape triangle;
    triangle.setPointCount(3);
    triangle.setPoint(0, sf::Vector2f(0.f, -10.f));
    triangle.setPoint(1, sf::Vector2f(20.f, 0.f));
    triangle.setPoint(2, sf::Vector2f(0.f, 10.f));
    triangle.setFillColor(sf::Color::Blue); // Learned monster = blue
    triangle.setOrigin(10.f, 0.f);
    triangle.setPosition(position);

    if (std::hypot(velocity.x, velocity.y) > 0.1f) {
        float angle = std::atan2(velocity.y, velocity.x) * 180.f / 3.14159f;
        triangle.setRotation(angle);
    }

    window.draw(triangle);
}

void LearnedMonster::reset() {
    position = graph.getNodes()[4].position;
    velocity = sf::Vector2f(0.f, 0.f);
    wanderTargetId = -1;
    currentAction = "IDLE";
}

float LearnedMonster::distance(const sf::Vector2f& a, const sf::Vector2f& b) const {
    return std::sqrt((b.x - a.x)*(b.x - a.x) + (b.y - a.y)*(b.y - a.y));
}
