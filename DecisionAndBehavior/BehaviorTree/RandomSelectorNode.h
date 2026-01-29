#ifndef RANDOM_SELECTOR_NODE_H
#define RANDOM_SELECTOR_NODE_H

#include "BehaviorTreeNode.h"
#include <vector>
#include <memory>

class RandomSelectorNode : public BehaviorTreeNode {
private:
    std::vector<std::shared_ptr<BehaviorTreeNode>> children;
    std::vector<int> indices;
    size_t current = 0;
    bool initialized = false;

    void shuffleOrder();

public:
    void addChild(std::shared_ptr<BehaviorTreeNode> node);
    BTStatus tick() override;
};

#endif
