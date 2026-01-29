#include "SequenceNode.h"
#include <iostream>

void SequenceNode::addChild(std::shared_ptr<BehaviorTreeNode> node) {
    children.push_back(node);
}

BTStatus SequenceNode::tick() {

    while (current < children.size()) {

        if (!children[current]) {
            current = 0;
            return BTStatus::FAILURE;
        }

        BTStatus status = children[current]->tick();

        if (status == BTStatus::RUNNING) {
            return BTStatus::RUNNING;
        }

        if (status == BTStatus::FAILURE) {
            current = 0;
            return BTStatus::FAILURE;
        }

        current++;
    }

    current = 0;
    return BTStatus::SUCCESS;
}
