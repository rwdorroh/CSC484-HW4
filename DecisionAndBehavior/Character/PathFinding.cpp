#include "PathFinding.h"
#include <cmath>
#include <set>
#include <algorithm>

float heuristic(const sf::Vector2f& a, const sf::Vector2f& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

std::vector<int> aStarPath(const IndoorGraph& graph, int startId, int goalId) {
    const auto& nodes = graph.getNodes();
    const auto& edges = graph.getEdges();

    std::unordered_map<int, float> gScore;
    std::unordered_map<int, float> fScore;
    std::unordered_map<int, int> cameFrom;

    auto cmp = [&](int left, int right) {
        return fScore[left] > fScore[right];
    };

    std::priority_queue<int, std::vector<int>, decltype(cmp)> openSet(cmp);
    std::set<int> openSetContents;

    gScore[startId] = 0.0f;
    fScore[startId] = heuristic(nodes[startId].position, nodes[goalId].position);

    openSet.push(startId);
    openSetContents.insert(startId);

    while (!openSet.empty()) {
        int current = openSet.top();
        openSet.pop();
        openSetContents.erase(current);

        if (current == goalId) {
            // Reconstruct path
            std::vector<int> path;
            for (int at = goalId; at != startId; at = cameFrom[at]) {
                path.push_back(at);
            }
            path.push_back(startId);
            std::reverse(path.begin(), path.end());
            return path;
        }

        for (const auto& edge : edges) {
            if (edge.fromId != current) continue;

            int neighbor = edge.toId;
            float tentative_gScore = gScore[current] + 
                heuristic(nodes[current].position, nodes[neighbor].position);

            if (!gScore.count(neighbor) || tentative_gScore < gScore[neighbor]) {
                cameFrom[neighbor] = current;
                gScore[neighbor] = tentative_gScore;
                fScore[neighbor] = tentative_gScore + 
                    heuristic(nodes[neighbor].position, nodes[goalId].position);

                if (!openSetContents.count(neighbor)) {
                    openSet.push(neighbor);
                    openSetContents.insert(neighbor);
                }
            }
        }
    }

    return {}; // No path found
}
