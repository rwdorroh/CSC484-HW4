#ifndef BEHAVIOR_TREE_BT_ACTION_NODE_H
#define BEHAVIOR_TREE_BT_ACTION_NODE_H

#include "BehaviorTreeNode.h"
#include <functional>

class BTActionNode : public BehaviorTreeNode {
private:
    std::function<BTStatus()> action;

public:
    BTActionNode(std::function<BTStatus()> func) : action(func) {}

    BTStatus tick() override {
        return action();
    }
};

#endif
