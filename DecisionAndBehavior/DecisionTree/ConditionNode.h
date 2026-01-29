#ifndef CONDITION_NODE_H
#define CONDITION_NODE_H

#include "DecisionTreeNode.h"
#include <functional>
#include <memory>

class ConditionNode : public DecisionTreeNode {
public:
    using ConditionFunc = std::function<bool()>;

    ConditionNode(ConditionFunc condition,
                  std::shared_ptr<DecisionTreeNode> trueBranch,
                  std::shared_ptr<DecisionTreeNode> falseBranch);

    void evaluate() override;

private:
    ConditionFunc condition;
    std::shared_ptr<DecisionTreeNode> trueBranch;
    std::shared_ptr<DecisionTreeNode> falseBranch;
};

#endif // CONDITION_NODE_H
