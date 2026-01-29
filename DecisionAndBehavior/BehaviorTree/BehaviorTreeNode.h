#ifndef BEHAVIOR_TREE_NODE_H
#define BEHAVIOR_TREE_NODE_H

enum class BTStatus {
    SUCCESS,
    FAILURE,
    RUNNING
};

class BehaviorTreeNode {
public:
    virtual ~BehaviorTreeNode() = default;
    virtual BTStatus tick() = 0;
};

#endif
