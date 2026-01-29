// BehaviorTree/BTConditionNode.h
#ifndef BEHAVIOR_TREE_BT_CONDITION_NODE_H
#define BEHAVIOR_TREE_BT_CONDITION_NODE_H

#include "BehaviorTreeNode.h"
#include <functional>
#include <iostream>

class BTConditionNode : public BehaviorTreeNode {
private:
    std::function<bool()> condition;

public:
    BTConditionNode(std::function<bool()> func) : condition(func) {}

    BTStatus tick() override {
        if (!condition) {
            return BTStatus::FAILURE;
        }
        bool result = condition();
        return result ? BTStatus::SUCCESS : BTStatus::FAILURE;
    }
};

#endif
