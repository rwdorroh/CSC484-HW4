#include "ActionNode.h"

void ActionNode::evaluate() {
    if (action) action();
}