#include "Monster.h"
#include "../BehaviorTree/BTActionNode.h"
#include "../BehaviorTree/SequenceNode.h"
#include "../BehaviorTree/SelectorNode.h"
#include "../BehaviorTree/RandomSelectorNode.h"
#include "../BehaviorTree/BTConditionNode.h"
#include <cmath>
#include <iostream>
#include <memory>
#include <cstdlib>
#include <random>
#include <fstream>
#include <unordered_set>
#include "../SteeringBehaviors.h"
#include "../Character/PathFinding.h"

Monster::Monster(const sf::Texture& texture, const IndoorGraph& g, const sf::Vector2f& initialCharacterPos)
    : graph(g), characterLastSeen(initialCharacterPos), hasSeenCharacter(false) {

    position = graph.getNodes()[4].position;

    triangle.setPointCount(3);
    triangle.setPoint(0, sf::Vector2f(0.f, -10.f));
    triangle.setPoint(1, sf::Vector2f(20.f, 0.f));
    triangle.setPoint(2, sf::Vector2f(0.f, 10.f));
    triangle.setFillColor(sf::Color::Red);
    triangle.setOrigin(10.f, 0.f);

    currentAction = "IDLE";

    // Clear or create CSV file and write header
    std::ofstream logFile("monster_log.csv", std::ios::out);
    logFile << "monsterRoom,canSee,hasSeen,characterRoom,distance,action" << std::endl;

}

void Monster::buildBehaviorTree() {
    auto idle = std::make_shared<BTActionNode>([this]() -> BTStatus {
        currentAction = "IDLE";
        return this->idleScan();
    });

    auto wanderNode = std::make_shared<BTActionNode>([this]() -> BTStatus {
        currentAction = "WANDER";
        return this->wander();
    });

    auto seekNode = std::make_shared<BTActionNode>([this]() -> BTStatus {
        currentAction = "SEEK";
        return this->seek();
    });

    // Check for *current* visibility of character
    auto canSee = std::make_shared<BTConditionNode>([this]() {
        bool seeing = this->canSeeCharacter();
        return seeing;
    });

    // Update memory of last seen location when monster sees the character
    auto updateMemoryNode = std::make_shared<BTActionNode>([this]() -> BTStatus {
        int characterId = getClosestNodeId(characterLastSeen, graph);
        lastSeenNodeId = characterId;
        hasSeenCharacter = true;
        hasPath = false;  // Reset to force new path
        return BTStatus::SUCCESS;
    });

    // Full sequence: can see → update memory → seek
    auto memoryAndSeek = std::make_shared<SequenceNode>();
    memoryAndSeek->addChild(canSee);
    memoryAndSeek->addChild(updateMemoryNode);
    memoryAndSeek->addChild(seekNode);

    // Fallback: seek based on remembered location if not currently visible
    auto chaseSelector = std::make_shared<SelectorNode>();
    chaseSelector->addChild(memoryAndSeek);
    chaseSelector->addChild(seekNode);

    // If not chasing, either idle scan or wander randomly
    auto idleOrWander = std::make_shared<RandomSelectorNode>();
    idleOrWander->addChild(idle);
    idleOrWander->addChild(wanderNode);

    // Top-level behavior: try to chase, otherwise idle/wander
    auto rootSelector = std::make_shared<SelectorNode>();
    rootSelector->addChild(chaseSelector);
    rootSelector->addChild(idleOrWander);

    behaviorRoot = rootSelector;
}

void Monster::update(float dt, const sf::Vector2f& characterPos) {
    characterLastSeen = characterPos;

    bool canSeeNow = canSeeCharacter();
    int currentSeenId = getClosestNodeId(characterLastSeen, graph);

    // Only update memory if line of sight is present and target is new
    if (canSeeNow && (!hasSeenCharacter || currentSeenId != lastSeenNodeId)) {
        lastSeenNodeId = currentSeenId;
        hasSeenCharacter = true;
        hasPath = false;
    }

    if (hasSeenCharacter) {
        int currentNode = getClosestNodeId(position, graph);
        if (currentNode == lastSeenNodeId && !canSeeNow) {
            hasSeenCharacter = false;
            hasPath = false;
        }
    }

    if (behaviorRoot) {
        BTStatus status = behaviorRoot->tick();
        // Freeze if BT finishes or fails
        if (status == BTStatus::FAILURE || status == BTStatus::SUCCESS || isScanning) {
            velocity = sf::Vector2f(0.f, 0.f);
        }
    }

    // Apply movement
    position += velocity * dt;

    // Clamp to screen/world boundaries (optional, but helps debug)
    clampToBounds(position);

    // Rotate if moving
    if (std::hypot(velocity.x, velocity.y) > 0.1f) {
        float angle = std::atan2(velocity.y, velocity.x) * 180.f / 3.14159f;
        triangle.setRotation(angle);
    }

    triangle.setPosition(position);

    // Logging
    int monsterRoom = getClosestNodeId(position, graph);
    int characterRoom = getClosestNodeId(characterPos, graph);
    float distToChar = distance(position, characterPos);
    std::ofstream logFile("monster_log.csv", std::ios::app);
    logFile << monsterRoom << "," << canSeeNow << "," << hasSeenCharacter << ","
            << characterRoom << "," << distToChar << "," << currentAction << "\n";
}



void Monster::draw(sf::RenderWindow& window) {
    window.draw(triangle);
}

void Monster::reset() {
    position = graph.getNodes()[4].position;
    velocity = sf::Vector2f(0.f, 0.f);

    wanderTargetId = -1;
    isScanning = false;
    scanTime = 0.f;
    scanTimer = 0.f;
    scanDirectionIndex = 0;

    path.clear();
    pathIndex = 0;
    hasPath = false;

    hasSeenCharacter = false;
    lastSeenNodeId = -1;

    currentAction = "IDLE";
}


int getClosestNodeId(const sf::Vector2f& pos, const IndoorGraph& graph) {
    int closestId = -1;
    float minDist = std::numeric_limits<float>::max();
    for (const auto& node : graph.getNodes()) {
        float d = distance(pos, node.position);
        if (d < minDist) {
            minDist = d;
            closestId = node.id;
        }
    }
    return closestId;
}

bool Monster::canSeeCharacter() const {
    int monsterId = getClosestNodeId(position, graph);
    int characterId = getClosestNodeId(characterLastSeen, graph);

    const std::vector<int> directions = { -3, +3, -1, +1 }; // up, down, left, right

    for (int dir : directions) {
        int current = monsterId;
        for (int i = 0; i < 2; ++i) {
            int next = current + dir;
            bool doorExists = false;

            for (const auto& edge : graph.getEdges()) {
                if ((edge.fromId == current && edge.toId == next) ||
                    (edge.toId == current && edge.fromId == next)) {
                    doorExists = true;
                    break;
                }
            }

            if (!doorExists) break;

            if (next == characterId) {
                return true;
            }

            current = next;
        }
    }

    return false;
}

BTStatus Monster::idleScan() {
    int nodeId = getClosestNodeId(position, graph);
    sf::Vector2f nodePos = graph.getNodes()[nodeId].position;

    // Prevent back-to-back idle scans
    if (lastActionWasIdle) {
        return BTStatus::FAILURE;
    }

    // Only scan when centered at a node
    if (distance(position, nodePos) > 3.f) {
        return BTStatus::FAILURE;
    }

    if (!isScanning) {
        isScanning = true;
        scanTime = 2.5f;           // Total scan duration
        scanInterval = 0.5f;       // Turn every 0.5s
        scanTimer = 0.f;
        scanDirectionIndex = 0;

        // Lock to center and freeze movement
        position = nodePos;
        velocity = sf::Vector2f(0.f, 0.f);
    }

    velocity = sf::Vector2f(0.f, 0.f); // Remain frozen

    scanTimer += 0.1f;
    if (scanTimer >= scanInterval) {
        float angles[] = { 0.f, 90.f, 180.f, 270.f };
        if (scanDirectionIndex < 4) {
            triangle.setRotation(angles[scanDirectionIndex]);
            scanDirectionIndex++;
        }
        scanTimer = 0.f;
    }

    scanTime -= 0.1f;
    if (scanTime <= 0.f) {
        isScanning = false;
        lastActionWasIdle = true;
        return BTStatus::SUCCESS;
    }

    return BTStatus::RUNNING;
}


BTStatus Monster::wander() {
    int currentId = getClosestNodeId(position, graph);
    lastActionWasIdle = false;

    if (wanderTargetId != -1 && distance(position, graph.getNodes()[wanderTargetId].position) < 5.f) {
        position = graph.getNodes()[wanderTargetId].position;
        wanderTargetId = -1;
        isWandering = false;
        velocity = sf::Vector2f(0.f, 0.f);
        return BTStatus::SUCCESS;
    }

    if (!isWandering) {
        std::vector<int> neighbors;
        for (const auto& edge : graph.getEdges()) {
            if (edge.fromId == currentId)
                neighbors.push_back(edge.toId);
        }

        if (!neighbors.empty()) {
            static std::mt19937 rng(std::random_device{}());
            std::uniform_int_distribution<int> dist(0, neighbors.size() - 1);
            wanderTargetId = neighbors[dist(rng)];
            isWandering = true;
        } else {
            velocity = sf::Vector2f(0.f, 0.f);
            return BTStatus::FAILURE;
        }
    }

    if (wanderTargetId != -1) {
        sf::Vector2f target = graph.getNodes()[wanderTargetId].position;
        velocity = SteeringBehaviors::seek(position, target);
    }

    return BTStatus::RUNNING;
}



BTStatus Monster::seek() {
    currentAction = "SEEK";
    lastActionWasIdle = false;

    if (!hasSeenCharacter || lastSeenNodeId < 0) {
        return BTStatus::FAILURE;
    }

    int currentNode = getClosestNodeId(position, graph);

    if (!hasPath || path.empty() || path.back() != lastSeenNodeId) {
        path = aStarPath(graph, currentNode, lastSeenNodeId);
        pathIndex = 0;
        hasPath = !path.empty();
        if (!hasPath) return BTStatus::FAILURE;
    }

    if (pathIndex < path.size()) {
        int targetNodeId = path[pathIndex];
        if (targetNodeId < 0 || targetNodeId >= graph.getNodes().size()) return BTStatus::FAILURE;

        sf::Vector2f target = graph.getNodes()[targetNodeId].position;

        if (distance(position, target) < 4.f) {
            position = target;
            ++pathIndex;
            velocity = sf::Vector2f(0.f, 0.f);
        } else {
            velocity = SteeringBehaviors::seek(position, target);
        }

        return BTStatus::RUNNING;
    }

    velocity = sf::Vector2f(0.f, 0.f);
    position = graph.getNodes()[lastSeenNodeId].position;
    hasPath = false;
    return BTStatus::SUCCESS;
}

void Monster::clampToBounds(sf::Vector2f& pos) {
    float maxX = 800.f; // window or map width
    float maxY = 600.f; // window or map height
    pos.x = std::max(0.f, std::min(pos.x, maxX));
    pos.y = std::max(0.f, std::min(pos.y, maxY));
}


