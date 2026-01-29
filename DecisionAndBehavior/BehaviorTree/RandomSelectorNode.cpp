#include "RandomSelectorNode.h"
#include <algorithm>
#include <random>

void RandomSelectorNode::addChild(std::shared_ptr<BehaviorTreeNode> node) {
    children.push_back(node);
}

void RandomSelectorNode::shuffleOrder() {
    indices.clear();
    for (int i = 0; i < static_cast<int>(children.size()); ++i) {
        indices.push_back(i);
    }
    std::shuffle(indices.begin(), indices.end(), std::mt19937{ std::random_device{}() });
    current = 0;
}

BTStatus RandomSelectorNode::tick() {
    if (!initialized) {
        shuffleOrder();
        initialized = true;
    }

    while (current < indices.size()) {
        BTStatus status = children[indices[current]]->tick();
        if (status == BTStatus::RUNNING) return BTStatus::RUNNING;
        if (status == BTStatus::SUCCESS) {
            initialized = false;
            return BTStatus::SUCCESS;
        }
        current++;
    }

    initialized = false; // <--- Important: reset even on full FAILURE
    return BTStatus::FAILURE;
}


