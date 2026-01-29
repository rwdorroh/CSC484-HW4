#include <SFML/Graphics.hpp>
#include "environment/IndoorGraph.h"
#include "Character/Character.h"
#include "Monster/Monster.h"
#include "Learned/LearnedMonster.h"
#include <iostream>
#include <ctime>
#include <cstdlib>

float distance(const sf::Vector2f& a, const sf::Vector2f& b) {
    return std::sqrt((b.x - a.x)*(b.x - a.x) + (b.y - a.y)*(b.y - a.y));
}

int main(int argc, char* argv[]) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    std::string mode = "Behavior"; // Default
    if (argc > 1) {
        mode = argv[1];
    }

    sf::RenderWindow window(sf::VideoMode(800, 600), "Decision + Behavior Environment");
    window.setFramerateLimit(60);

    sf::Texture boidTexture;
    if (!boidTexture.loadFromFile("boid-sm.png")) {
        std::cerr << "Failed to load texture.\n";
        return -1;
    }

    IndoorGraph graph;
    Character character(boidTexture, graph);

    Monster* behaviorMonster = nullptr;
    LearnedMonster* learnedMonster = nullptr;

    if (mode == "Learned") {
        learnedMonster = new LearnedMonster(graph);
    } else {
        behaviorMonster = new Monster(boidTexture, graph, sf::Vector2f(0.f, 0.f));
        behaviorMonster->buildBehaviorTree();
    }

    character.buildDecisionTree(behaviorMonster ? *behaviorMonster : *(Monster*)nullptr);

    sf::CircleShape goalShape(12);
    goalShape.setFillColor(sf::Color::Green);
    goalShape.setOrigin(12, 12);
    goalShape.setPosition(graph.getNodes()[2].position); // goal = node 2

    sf::Clock clock;
    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();
        }

        float dt = clock.restart().asSeconds();

        character.update(dt);

        if (character.hasReachedGoal()) {
            std::cout << "[Game] Character reached the goal! Simulation complete.\n";
            window.close();
        }

        sf::Vector2f charPos = character.getPosition();
        sf::Vector2f monPos;

        if (behaviorMonster) {
            monPos = behaviorMonster->getPosition();

            if (distance(charPos, monPos) < 15.f) {
                std::cout << "[Game] Monster caught the character! Resetting...\n";
                character.reset();
                behaviorMonster->reset();
                character.buildDecisionTree(*behaviorMonster);
            }

            behaviorMonster->update(dt, charPos);
        }

        if (learnedMonster) {
            monPos = learnedMonster->getPosition();

            if (distance(charPos, monPos) < 15.f) {
                std::cout << "[Game] Learned monster caught the character! Resetting...\n";
                character.reset();
                learnedMonster->reset();
                character.buildDecisionTree(*(Monster*)nullptr); // behavior tree not used
            }

            int mRoom = getClosestNodeId(learnedMonster->getPosition(), graph);
            int cRoom = getClosestNodeId(charPos, graph);
            float dist = distance(learnedMonster->getPosition(), charPos);
            bool canSee = (mRoom == cRoom) || (abs(mRoom - cRoom) <= 2);
            bool hasSeen = true; // simplified for testing

            learnedMonster->update(dt, charPos, canSee, hasSeen, mRoom, cRoom, dist);
        }

        window.clear(sf::Color::White);
        graph.draw(window);
        window.draw(goalShape);
        character.draw(window);
        if (behaviorMonster) behaviorMonster->draw(window);
        if (learnedMonster) learnedMonster->draw(window);
        window.display();
    }

    delete behaviorMonster;
    delete learnedMonster;
    return 0;
}
