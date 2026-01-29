#ifndef SEQUENCE_NODE_H
#define SEQUENCE_NODE_H

#include "BehaviorTreeNode.h"
#include <vector>
#include <memory>

class SequenceNode : public BehaviorTreeNode {
private:
    std::vector<std::shared_ptr<BehaviorTreeNode>> children;
    size_t current = 0;

public:
    void addChild(std::shared_ptr<BehaviorTreeNode> node);
    BTStatus tick() override;
};

#endif
