#include "SelectorNode.h"
#include <iostream>

void SelectorNode::addChild(std::shared_ptr<BehaviorTreeNode> node) {
    if (!node) {
    }
    children.push_back(node);
}

BTStatus SelectorNode::tick() {

    while (current < children.size()) {
        auto& child = children[current];
        if (!child) {
            current++;
            continue;
        }

        BTStatus status = child->tick();

        if (status == BTStatus::RUNNING) return BTStatus::RUNNING;
        if (status == BTStatus::SUCCESS) {
            current = 0;
            return BTStatus::SUCCESS;
        }

        current++;
    }

    current = 0;
    return BTStatus::FAILURE;
}
