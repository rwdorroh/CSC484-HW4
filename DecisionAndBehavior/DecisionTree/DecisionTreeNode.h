#ifndef DECISION_TREE_NODE_H
#define DECISION_TREE_NODE_H

class DecisionTreeNode {
public:
    virtual void evaluate() = 0;
    virtual ~DecisionTreeNode() = default;
};

#endif // DECISION_TREE_NODE_H