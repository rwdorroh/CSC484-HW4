#ifndef ACTION_NODE_H
#define ACTION_NODE_H

#include "DecisionTreeNode.h"
#include <functional>

class ActionNode : public DecisionTreeNode {
public:

    using ActionFunc = std::function<void()>;

    ActionNode(ActionFunc action) : action(action) {}

    void evaluate() override;

private:
    ActionFunc action;
};

#endif // ACTION_NODE_H