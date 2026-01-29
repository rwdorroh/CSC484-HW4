#include "IndoorGraph.h"
#include <SFML/Graphics.hpp>
#include <cmath>
#include <set>
#include <algorithm>

IndoorGraph::IndoorGraph() {
    const float spacing = 80.0f;  // No gaps — rooms touch
    int id = 0;

    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            nodes.push_back({ id++, sf::Vector2f(col * spacing + 100, row * spacing + 100) });
        }
    }

    auto addEdge = [&](int from, int to) {
        edges.push_back({ from, to });
        edges.push_back({ to, from });
    };

    // Room layout:
    // [0][1][2]
    // [3][4][5]
    // [6][7][8]

    // Horizontal
    addEdge(0, 1);
    addEdge(1, 2);
    // skip 3-4
    addEdge(4, 5);
    addEdge(6, 7);
    addEdge(7, 8); 

    // Vertical
    addEdge(0, 3);
    addEdge(1, 4);
    addEdge(2, 5);
    addEdge(3, 6);
    addEdge(4, 7);
    // skip 5-8
}

void IndoorGraph::draw(sf::RenderWindow& window) {
    const float roomSize = 80.f;
    const float wallThickness = 6.f;
    const float doorWidth = 20.f;
    const sf::Color roomColor = sf::Color(230, 230, 230);
    const sf::Color wallColor = sf::Color::Black;
    const sf::Color doorColor = sf::Color(230, 230, 230);

    std::set<std::pair<int, int>> connectionSet;
    for (const auto& edge : edges) {
        connectionSet.insert({ std::min(edge.fromId, edge.toId), std::max(edge.fromId, edge.toId) });
    }

    for (const auto& node : nodes) {
        sf::Vector2f pos = node.position;

        // Draw room fill
        sf::RectangleShape room(sf::Vector2f(roomSize, roomSize));
        room.setOrigin(roomSize / 2, roomSize / 2);
        room.setPosition(pos);
        room.setFillColor(roomColor);
        window.draw(room);

        int id = node.id;
        int row = id / 3;
        int col = id % 3;

        sf::Vector2f topLeft = pos + sf::Vector2f(-roomSize / 2, -roomSize / 2);
        sf::Vector2f topRight = pos + sf::Vector2f(roomSize / 2, -roomSize / 2);
        sf::Vector2f bottomLeft = pos + sf::Vector2f(-roomSize / 2, roomSize / 2);
        sf::Vector2f bottomRight = pos + sf::Vector2f(roomSize / 2, roomSize / 2);

        // Helper to draw full wall
        auto drawWall = [&](sf::Vector2f start, sf::Vector2f end) {
            sf::Vector2f diff = end - start;
            float length = std::sqrt(diff.x * diff.x + diff.y * diff.y);
            sf::RectangleShape wall(sf::Vector2f(length, wallThickness));
            wall.setOrigin(0, wallThickness / 2);
            wall.setPosition(start);
            wall.setRotation(std::atan2(diff.y, diff.x) * 180.f / 3.14159f);
            wall.setFillColor(wallColor);
            window.draw(wall);
        };

        // Helper to draw a door in the wall
        auto drawDoor = [&](sf::Vector2f start, sf::Vector2f end) {
            sf::Vector2f mid = (start + end) / 2.f;
            sf::Vector2f diff = end - start;
            float angle = std::atan2(diff.y, diff.x) * 180.f / 3.14159f;

            sf::RectangleShape door(sf::Vector2f(doorWidth, wallThickness));
            door.setOrigin(doorWidth / 2.f, wallThickness / 2.f);
            door.setPosition(mid);
            door.setRotation(angle);
            door.setFillColor(doorColor);
            window.draw(door);
        };

        // Top wall
        drawWall(topLeft, topRight);
        if (row > 0 && connectionSet.count({id - 3, id})) {
            drawDoor(topLeft, topRight);
        }

        // Bottom wall
        drawWall(bottomLeft, bottomRight);
        if (row < 2 && connectionSet.count({id, id + 3})) {
            drawDoor(bottomLeft, bottomRight);
        }

        // Left wall
        drawWall(topLeft, bottomLeft);
        if (col > 0 && connectionSet.count({id - 1, id})) {
            drawDoor(topLeft, bottomLeft);
        }

        // Right wall
        drawWall(topRight, bottomRight);
        if (col < 2 && connectionSet.count({id, id + 1})) {
            drawDoor(topRight, bottomRight);
        }
    }
}
