#pragma once

static bool PointInRoundedRect(
    float px, float py,
    float x, float y, float w, float h,
    float rTL, float rTR, float rBL, float rBR)
{
    // Bounding box
    if (px < x || px > x + w || py < y || py > y + h) return false;

    // Corner anchors (floored to match the shader's pixel snapping)
    float tlx = floorf(x + rTL),     tly = floorf(y + rTL);
    float trx = floorf(x + w - rTR), try_ = floorf(y + rTR);
    float blx = floorf(x + rBL),     bly = floorf(y + h - rBL);
    float brx = floorf(x + w - rBR), bry = floorf(y + h - rBR);

    if (px < tlx && py < tly) {
        float dx = px - tlx, dy = py - tly;
        if (dx*dx + dy*dy > rTL*rTL) return false;
    }
    if (px > trx && py < try_) {
        float dx = px - trx, dy = py - try_;
        if (dx*dx + dy*dy > rTR*rTR) return false;
    }
    if (px < blx && py > bly) {
        float dx = px - blx, dy = py - bly;
        if (dx*dx + dy*dy > rBL*rBL) return false;
    }
    if (px > brx && py > bry) {
        float dx = px - brx, dy = py - bry;
        if (dx*dx + dy*dy > rBR*rBR) return false;
    }
    return true;
}

static bool MouseIsOverNode(Node* node, float mouseX, float mouseY)
{
    // get clipping info
    float left_wall = node->base.x;
    float right_wall = node->base.x + node->base.width;
    float top_wall = node->base.y;
    float bottom_wall = node->base.y + node->base.height;
    if (node->clipIndex != -1) {
        ClipBounds* clip = Array_Get(&GUI.displayManager.clipArray, node->clipIndex);
        left_wall = max(clip->left, node->base.x);
        right_wall = min(clip->right, node->base.x + node->base.width);
        top_wall = max(clip->top, node->base.y);
        bottom_wall = min(clip->bottom, node->base.y + node->base.height);
    }

    // check if mouse is within clipped bounding box
    bool within_x_bound = mouseX >= left_wall && mouseX <= right_wall;
    bool within_y_bound = mouseY >= top_wall && mouseY <= bottom_wall;
    if (!(within_x_bound && within_y_bound)) return false; // Not in bounding rect

    // constrain border radii
    float borderRadiusBl = node->base.borderRadiusBl;
    float borderRadiusBr = node->base.borderRadiusBr;
    float borderRadiusTl = node->base.borderRadiusTl;
    float borderRadiusTr = node->base.borderRadiusTr;
    float left_radii_sum   = borderRadiusTl + borderRadiusBl;
    float right_radii_sum  = borderRadiusTr + borderRadiusBr;
    float top_radii_sum    = borderRadiusTl + borderRadiusTr;
    float bottom_radii_sum = borderRadiusBl + borderRadiusBr;
    if (left_radii_sum   > node->base.height)  { float scale = node->base.height / left_radii_sum;   borderRadiusTl *= scale; borderRadiusBl *= scale; }
    if (right_radii_sum  > node->base.height)  { float scale = node->base.height / right_radii_sum;  borderRadiusTr *= scale; borderRadiusBr *= scale; }
    if (top_radii_sum    > node->base.width )  { float scale = node->base.width  / top_radii_sum;    borderRadiusTl *= scale; borderRadiusTr *= scale; }
    if (bottom_radii_sum > node->base.width )  { float scale = node->base.width  / bottom_radii_sum; borderRadiusBl *= scale; borderRadiusBr *= scale; }

    // rounded corner test on the unclipped rect
    return PointInRoundedRect(
        mouseX, mouseY,
        node->base.x, node->base.y, node->base.width, node->base.height,
        borderRadiusTl, borderRadiusTr, borderRadiusBl, borderRadiusBr);
}

static bool NU_Mouse_Over_Node_V_Scrollbar(
    Node* node, Stylesheet_Scrollbar_Style* scrollbarStyle,
    float mouseX, float mouseY, float* grabOffsetOut)
{
    ComputedScrollbarInfo info;
    COMPUTE_V_SCROLLBAR_INFO(scrollbarStyle, node, &info);

    bool hit = PointInRoundedRect(
        mouseX, mouseY,
        info.thumbX, info.thumbY, info.thumbW, info.thumbH,
        info.thumbRadiusTL, info.thumbRadiusTR, info.thumbRadiusBL, info.thumbRadiusBR);

    if (hit && grabOffsetOut) *grabOffsetOut = mouseY - info.thumbY;
    return hit;
}

static bool NU_Mouse_Over_Node_H_Scrollbar(
    Node* node, Stylesheet_Scrollbar_Style* scrollbarStyle,
    float mouseX, float mouseY, float* grabOffsetOut)
{
    ComputedScrollbarInfo info;
    COMPUTE_H_SCROLLBAR_INFO(scrollbarStyle, node, &info);

    bool hit = PointInRoundedRect(
        mouseX, mouseY,
        info.thumbX, info.thumbY, info.thumbW, info.thumbH,
        info.thumbRadiusTL, info.thumbRadiusTR, info.thumbRadiusBL, info.thumbRadiusBR);

    if (hit && grabOffsetOut) *grabOffsetOut = mouseX - info.thumbX;
    return hit;
}

void NU_Mouse_Hover()
{
    GUI.prev_hovered_node = GUI.hovered_node;
    GUI.hovered_node = NULL;
    GUI.scroll_hovered_node = NULL;
    if (!GUI.displayManager.hoveredWindowNode) return;

    // Get local mouse coords
    float mouseX, mouseY;
    DisplayManager_GetLocalMouseCoords(&GUI.displayManager, &mouseX, &mouseY);

    // Create a traversal stack
    struct Array stack;
    Array_Init(&stack, sizeof(Node*), 32);

    // Add absolute root nodes to stack
    for (uint32 i=0; i<GUI.displayManager.absoluteRootNodes.size; i++) {
        Node* absolute_node = *(Node**)Array_Get(&GUI.displayManager.absoluteRootNodes, i);
        if (absolute_node->windowID == GUI.displayManager.hoveredWindowNode->windowID && MouseIsOverNode(absolute_node, mouseX, mouseY)) {
            Array_Push(&stack, &absolute_node);
        }
    }

    // Add hovered window node to stack
    Array_Push(&stack, &GUI.displayManager.hoveredWindowNode);

    // traverse the tree
    bool break_loop = false;
    while (stack.size > 0 && !break_loop)
    {
        // Pop the stack
        Node* current_node = *(Node**)Array_Get(&stack, stack.size - 1);
        if (!(current_node->layoutFlags & IGNORE_MOUSE)) {
            GUI.hovered_node = current_node;
        }
        stack.size -= 1;

        // Check for scroll hover on the node itself (covers window node)
        if (((NODE_CONTENTS_OVERFLOW_V(current_node) && (current_node->layoutFlags & (OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_SCROLL_OVERLAY))) ||
             (NODE_CONTENTS_OVERFLOW_H(current_node) && (current_node->layoutFlags & (OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_SCROLL_OVERLAY)))))
        {
            GUI.scroll_hovered_node = current_node;
        }

        // Skip children
        if (current_node->type == NU_TYPE_BUTTON) continue;

        // Iterate over children
        Node* child = current_node->firstChild;
        while(child) {

            if (NodeStateHidden(child) ||
                child->layoutFlags & POSITION_ABSOLUTE ||
                child->type == NU_TYPE_WINDOW ||
                !MouseIsOverNode(child, mouseX, mouseY))
            {
                child = child->nextSibling; continue;
            }

            Array_Push(&stack, &child);

            // Move to the next child
            child = child->nextSibling;
        }
    }
    Array_Free(&stack);

    // On mouse in event triggered
    if (GUI.hovered_node != NULL &&
        GUI.prev_hovered_node != GUI.hovered_node &&
        GUI.hovered_node->eventFlags & NU_EVENT_FLAG_ON_MOUSE_IN)
    {
        TriggerOnMouseInEvent(GUI.hovered_node, mouseX, mouseY);
    }

    // On mouse out event triggered
    if (GUI.prev_hovered_node != NULL &&
        GUI.prev_hovered_node != GUI.hovered_node &&
        GUI.prev_hovered_node->eventFlags & NU_EVENT_FLAG_ON_MOUSE_OUT)
    {
        TriggerOnMouseOutEvent(GUI.prev_hovered_node, mouseX, mouseY);
    }

    // Apply hover pseudo style
    if (GUI.hovered_node != GUI.prev_hovered_node) {
        if (GUI.prev_hovered_node != NULL && GUI.prev_hovered_node != GUI.mouse_down_node && GUI.prev_hovered_node != GUI.focused_node) Stylesheet_ApplyStyleToNode(&GUI.stylesheet, GUI.prev_hovered_node, PSEUDO_NONE);
        if (GUI.hovered_node != GUI.mouse_down_node && GUI.hovered_node != GUI.focused_node) {
            Stylesheet_ApplyStyleToNode(&GUI.stylesheet, GUI.hovered_node, PSEUDO_HOVER);
        }
        if (GUI.prev_hovered_node) SetNodeWindowRepaint(GUI.prev_hovered_node);
        SetNodeWindowRepaint(GUI.hovered_node);
    }
}
