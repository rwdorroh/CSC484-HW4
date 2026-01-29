#ifndef PATHFINDING_H
#define PATHFINDING_H

#include <vector>
#include <unordered_map>
#include <queue>
#include <limits>
#include "../environment/IndoorGraph.h"
#include <SFML/Graphics.hpp>

std::vector<int> aStarPath(const IndoorGraph& graph, int startId, int goalId);

#endif // PATHFINDING_H
