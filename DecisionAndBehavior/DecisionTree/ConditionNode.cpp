#include "ConditionNode.h"

ConditionNode::ConditionNode(ConditionFunc condition,
                             std::shared_ptr<DecisionTreeNode> trueBranch,
                             std::shared_ptr<DecisionTreeNode> falseBranch)
    : condition(condition), trueBranch(trueBranch), falseBranch(falseBranch) {}

void ConditionNode::evaluate() {
    if (condition()) {
        if (trueBranch) {
            trueBranch->evaluate();
        }
    } else {
        if (falseBranch) {
            falseBranch->evaluate();
        }
    }
}
