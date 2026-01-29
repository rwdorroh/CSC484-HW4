#ifndef INDOORGRAPH_H
#define INDOORGRAPH_H
#include <SFML/Graphics.hpp>

struct Node {
    int id;
    sf::Vector2f position;
};

struct Edge {
    int fromId;
    int toId;
};

class IndoorGraph {
public:
    IndoorGraph();

    void draw(sf::RenderWindow& window);
    const std::vector<Node>& getNodes() const { return nodes; }
    const std::vector<Edge>& getEdges() const { return edges; }

private:
    std::vector<Node> nodes;
    std::vector<Edge> edges;
};

#endif // INDOORGRAPH_H