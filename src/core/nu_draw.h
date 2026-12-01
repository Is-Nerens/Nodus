#pragma once

#include "nu_scrollbar_calculations.h"
#include "vulkan/vulkan_core.h"
#define ABSOLUTE_Z_LAYER 8192
#define SCROLL_OVERLAY_Z_LAYER 4096

static NodeOverlap NodeVerticalOverlapState(Node* node, float y, float h)
{
    float top = node->base.y;
    float bottom = top + node->base.height;
    float bounds_top = y;
    float bounds_bottom = y + h;
    int overlap = (bottom > bounds_top) & (top < bounds_bottom);
    int inside = (top >= bounds_top) & (bottom <= bounds_bottom);
    return (NodeOverlap)(overlap + inside);
}

static NodeOverlap NodeHorizontalOverlapState(Node* node, float x, float w)
{
    float left = node->base.x;
    float right = left + node->base.width;
    float bounds_left = x;
    float bounds_right = x + w;
    int overlap = (right > bounds_left) & (left < bounds_right);
    int inside = (left >= bounds_left) & (right <= bounds_right);
    return (NodeOverlap)(overlap + inside);
}

inline int NodeOutsideBounds(Node* node, float left, float right, float top, float bottom)
{
    return (node->base.y + node->base.height < top) |
           (node->base.y > bottom) |
           (node->base.x + node->base.width < left) |
           (node->base.x > right);
}

static inline float ComputeZ(uint32 layer, uint8 sublayer)
{
    uint32 p = layer * 8u + (uint32)(sublayer & 7u);   // ∈ [0, 2048)
    uint32 bits = (126u << 23) | p;                 // exponent 126 => 2^-1, mantissa = p
    float z;
    memcpy(&z, &bits, sizeof z);
    return z;
}

void NU_AddNodeTextToRenderDataArray(Node* node, ClipBounds* clip, float z, float dpiScale, Array* textRenderData)
{
    // Compute node inner dimensions
    float innerW = NODE_INNER_WIDTH(node);
    float innerH = NODE_INNER_HEIGHT(node);
    float remainingW  = innerW - node->base.contentWidth;
    float remainingH  = innerH - node->base.contentHeight;

    // Compute text position
    float xAlignOffset = remainingW * 0.5f * (float)node->horizontalTextAlignment;
    float yAlignOffset = remainingH * 0.5f * (float)node->verticalTextAlignment;
    float textPosX = node->base.x + NODE_BORDER_LEFT(node) + node->base.padLeft + xAlignOffset;
    float textPosY = node->base.y + NODE_BORDER_TOP(node) + node->base.padTop + yAlignOffset;

    // Add glyph render data
    Font* node_font = Stylesheet_Get_Font(&GUI.stylesheet, node->fontIdx);
    NuColor color = {
        node->textR,
        node->textG,
        node->textB,
        255
    };
    NU_Generate_Text_Renderdata(
        textRenderData,
        node_font,
        clip,
        node->special.text.textContent,
        textPosX,
        textPosY,
        z,
        color,
        floorf(innerW * dpiScale)
    );
}

void AddTextInputRenderData(Node* node, ClipBounds* clip, float dpiScale, Array* textRenderData, Array* borderRectRenderData)
{
    // Get font and textinput datastructure
    Font* font = Stylesheet_Get_Font(&GUI.stylesheet, node->fontIdx);
    TextInput* textInput = Container_Get(&GUI.textInputs, node->special.input.textInputHandle);

    // Recompute text offset
    if (textInput->updateOffsetsPostLayout) {
        textInput->updateOffsetsPostLayout = false;
        InputText_ComputeCursorTextOffset_PlaceEnd(textInput, node, font);
    }

    // Add text render data
    float textPosX = node->base.x + NODE_BORDER_LEFT(node) + node->base.padLeft + textInput->textOffset;
    float textPosY = node->base.y + NODE_BORDER_TOP(node) + node->base.padTop;
    NuColor textColor = {
        node->textR,
        node->textG,
        node->textB,
        255
    };
    NU_Generate_Text_Renderdata(
        textRenderData,
        font,
        clip,
        textInput->buffer,
        textPosX,
        textPosY,
        ComputeZ(node->layer + ABSOLUTE_Z_LAYER * NodeStatePosAbsolute(node), 2),
        textColor,
        -1.0f
    );

    // Text highlight rect
    if (node == GUI.focused_node && InputText_IsHighlighting(textInput))
    {
        NodePublicBase* n = &node->base;
        float cursorX = n->x + n->borderLeft + n->padLeft + textInput->cursorOffset;
        float highlightX = n->x + n->borderLeft + n->padLeft + textInput->highlightOffset;
        float x = highlightX; if (cursorX < x) x = cursorX;
        float y = n->y + n->borderTop + n->padTop;
        float width = fabs(cursorX - highlightX);
        float height = n->height - n->borderTop - n->borderBottom - n->padTop - n->padBottom;

        NuColor highlightColor = { 66, 137, 244, 255 };
        uint32 packedColor = PackColorIntoUint32(highlightColor);

        BorderRectRenderData* renderData = Array_PushEmpty(borderRectRenderData);
        renderData->x = x;
        renderData->y = y;
        renderData->z = ComputeZ(node->layer + ABSOLUTE_Z_LAYER * NodeStatePosAbsolute(node), 1);
        renderData->w = width;
        renderData->h = height;
        renderData->backgroundRGBA = packedColor;
        renderData->borderRGBA = packedColor;
        renderData->radiusTl = 2;
        renderData->radiusTr = 2;
        renderData->radiusBl = 2;
        renderData->radiusBr = 2;
        renderData->borderTop = 0;
        renderData->borderBottom = 0;
        renderData->borderLeft = 0;
        renderData->borderRight = 0;
        renderData->clipTop = clip->top;
        renderData->clipBottom = clip->bottom;
        renderData->clipLeft = clip->left;
        renderData->clipRight = clip->right;
        renderData->clipRadiusTopLeft = 0;
        renderData->clipRadiusTopRight = 0;
        renderData->clipRadiusBottomLeft = 0;
        renderData->clipRadiusBottomRight = 0;
        renderData->clipRadiusRectTop = 0;
        renderData->clipRadiusRectBottom = 0;
        renderData->clipRadiusRectLeft = 0;
        renderData->clipRadiusRectRight = 0;
    }

    // Add cursor rect
    if (node == GUI.focused_node && !InputText_IsHighlighting(textInput))
    {
        NodePublicBase* n = &node->base;
        float x = n->x + n->borderLeft + n->padLeft + textInput->cursorOffset;
        float y = n->y + n->borderTop + n->padTop;
        float innerHeight = n->height - n->borderTop - n->borderBottom - n->padTop - n->padBottom;

        NuColor cursorColor = { 255, 255, 255, 255 };
        Uint32 packedColor = PackColorIntoUint32(cursorColor);

        BorderRectRenderData* renderData = Array_PushEmpty(borderRectRenderData);
        renderData->x = x;
        renderData->y = y;
        renderData->z = ComputeZ(node->layer + ABSOLUTE_Z_LAYER * NodeStatePosAbsolute(node), 3);
        renderData->w = 2;
        renderData->h = innerHeight;
        renderData->backgroundRGBA = packedColor;
        renderData->borderRGBA = packedColor;
        renderData->radiusTl = 0;
        renderData->radiusTr = 0;
        renderData->radiusBl = 0;
        renderData->radiusBr = 0;
        renderData->borderTop = 0;
        renderData->borderBottom = 0;
        renderData->borderLeft = 0;
        renderData->borderRight = 0;
        renderData->clipTop = clip->top;
        renderData->clipBottom = clip->bottom;
        renderData->clipLeft = clip->left;
        renderData->clipRight = clip->right;
        renderData->clipRadiusTopLeft = 0;
        renderData->clipRadiusTopRight = 0;
        renderData->clipRadiusBottomLeft = 0;
        renderData->clipRadiusBottomRight = 0;
        renderData->clipRadiusRectTop = 0;
        renderData->clipRadiusRectBottom = 0;
        renderData->clipRadiusRectLeft = 0;
        renderData->clipRadiusRectRight = 0;
    }
}

void Add_NodeRectRenderData(
    Node* node, float z, float dpiScale,
    ClipBounds* clip,
    Array* borderRects
)
{
    NodePublicBase* n = &node->base;

    uint8 alpha = 255;
    if (node->layoutFlags & HIDE_BACKGROUND) alpha = 0;

    BorderRectRenderData* renderData = Array_PushEmpty(borderRects);
    renderData->x = n->x;
    renderData->y = n->y;
    renderData->z = z;
    renderData->w = n->width;
    renderData->h = n->height;

    // Constrain border radii against floored dimensions
    float borderRadiusTl = n->borderRadiusTl;
    float borderRadiusTr = n->borderRadiusTr;
    float borderRadiusBl = n->borderRadiusBl;
    float borderRadiusBr = n->borderRadiusBr;
    float topRadiiSum    = borderRadiusTl + borderRadiusTr;
    float bottomRadiiSum = borderRadiusBl + borderRadiusBr;
    float leftRadiiSum   = borderRadiusTl + borderRadiusBl;
    float rightRadiiSum  = borderRadiusTr + borderRadiusBr;
    if (topRadiiSum    > renderData->w) { float scale = renderData->w / topRadiiSum;    borderRadiusTl *= scale; borderRadiusTr *= scale; }
    if (bottomRadiiSum > renderData->w) { float scale = renderData->w / bottomRadiiSum; borderRadiusBl *= scale; borderRadiusBr *= scale; }
    if (leftRadiiSum   > renderData->h) { float scale = renderData->h / leftRadiiSum;   borderRadiusTl *= scale; borderRadiusBl *= scale; }
    if (rightRadiiSum  > renderData->h) { float scale = renderData->h / rightRadiiSum;  borderRadiusTr *= scale; borderRadiusBr *= scale; }

    NuColor backgroundColor = {
        n->backgroundR,
        n->backgroundG,
        n->backgroundB,
        alpha
    };
    NuColor borderColor = {
        n->borderR,
        n->borderG,
        n->borderB,
        alpha
    };
    renderData->backgroundRGBA = PackColorIntoUint32(backgroundColor);
    renderData->borderRGBA = PackColorIntoUint32(borderColor);
    renderData->radiusTl = borderRadiusTl;
    renderData->radiusTr = borderRadiusTr;
    renderData->radiusBl = borderRadiusBl;
    renderData->radiusBr = borderRadiusBr;
    renderData->borderTop = NODE_BORDER_TOP(node);
    renderData->borderBottom = NODE_BORDER_BOTTOM(node);
    renderData->borderLeft = NODE_BORDER_LEFT(node);
    renderData->borderRight = NODE_BORDER_RIGHT(node);

    if (clip) {
        renderData->clipTop = clip->top;
        renderData->clipBottom = clip->bottom;
        renderData->clipLeft = clip->left;
        renderData->clipRight = clip->right;
        renderData->clipRadiusTopLeft = clip->radiusTL;
        renderData->clipRadiusTopRight = clip->radiusTR;
        renderData->clipRadiusBottomLeft = clip->radiusBL;
        renderData->clipRadiusBottomRight = clip->radiusBR;
        renderData->clipRadiusRectTop = clip->radiusRectTop;
        renderData->clipRadiusRectBottom = clip->radiusRectBottom;
        renderData->clipRadiusRectLeft = clip->radiusRectLeft;
        renderData->clipRadiusRectRight = clip->radiusRectRight;
        renderData->clipRadiusRectBorderTop = clip->radiusRectBorderTop;
        renderData->clipRadiusRectBorderBottom = clip->radiusRectBorderBottom;
        renderData->clipRadiusRectBorderLeft = clip->radiusRectBorderLeft;
        renderData->clipRadiusRectBorderRight = clip->radiusRectBorderRight;
    }
    else {
        renderData->clipTop = 0;
        renderData->clipBottom = 16000;
        renderData->clipLeft = 0;
        renderData->clipRight = 16000;
        renderData->clipRadiusTopLeft = 0;
        renderData->clipRadiusTopRight = 0;
        renderData->clipRadiusBottomLeft = 0;
        renderData->clipRadiusBottomRight = 0;
        renderData->clipRadiusRectTop = 0;
        renderData->clipRadiusRectBottom = 0;
        renderData->clipRadiusRectLeft = 0;
        renderData->clipRadiusRectRight = 0;
        renderData->clipRadiusRectBorderTop = 0;
        renderData->clipRadiusRectBorderBottom = 0;
        renderData->clipRadiusRectBorderLeft = 0;
        renderData->clipRadiusRectBorderRight = 0;
    }
}

void Add_VScrollbarRenderData(
    Node* node, float z, float dpiScale, ClipBounds* clip,
    Stylesheet_Scrollbar_Style* scrollbarStyle,
    Array* borderRects
)
{
    ComputedScrollbarInfo info;
    COMPUTE_V_SCROLLBAR_INFO(scrollbarStyle, node, &info);

    // Track
    BorderRectRenderData* trackRData = Array_PushEmpty(borderRects);
    trackRData->x = info.trackX;
    trackRData->y = info.trackY;
    trackRData->z = z;
    trackRData->w = info.trackW;
    trackRData->h = info.trackH;
    trackRData->radiusTl = info.trackRadiusTL;
    trackRData->radiusTr = info.trackRadiusTR;
    trackRData->radiusBl = info.trackRadiusBL;
    trackRData->radiusBr = info.trackRadiusBR;
    NuColor trackCol = {
        scrollbarStyle->trackBackgroundR,
        scrollbarStyle->trackBackgroundG,
        scrollbarStyle->trackBackgroundB,
        scrollbarStyle->trackBackgroundA
    };
    NuColor borderCol = {
        scrollbarStyle->trackBorderR,
        scrollbarStyle->trackBorderG,
        scrollbarStyle->trackBorderB,
        scrollbarStyle->trackBorderA
    };
    trackRData->backgroundRGBA = PackColorIntoUint32(trackCol);
    trackRData->borderRGBA = PackColorIntoUint32(borderCol);
    trackRData->borderTop = SCROLLBAR_TRACK_BORDER_TOP(scrollbarStyle, node);
    trackRData->borderBottom = SCROLLBAR_TRACK_BORDER_BOTTOM(scrollbarStyle, node);
    trackRData->borderLeft = SCROLLBAR_TRACK_BORDER_LEFT(scrollbarStyle, node);
    trackRData->borderRight = SCROLLBAR_TRACK_BORDER_RIGHT(scrollbarStyle, node);
    if (clip) {
        trackRData->clipTop = clip->top;
        trackRData->clipBottom = clip->bottom;
        trackRData->clipLeft = clip->left;
        trackRData->clipRight = clip->right;
    }
    else {
        trackRData->clipTop = 0;
        trackRData->clipBottom = 16000;
        trackRData->clipLeft = 0;
        trackRData->clipRight = 16000;
    }

    // Thumb
    BorderRectRenderData* thumbRData = Array_PushEmpty(borderRects);
    thumbRData->x = info.thumbX;
    thumbRData->y = info.thumbY;
    thumbRData->z = z;
    thumbRData->w = info.thumbW;
    thumbRData->h = info.thumbH;
    thumbRData->radiusTl = info.thumbRadiusTL;
    thumbRData->radiusTr = info.thumbRadiusTR;
    thumbRData->radiusBl = info.thumbRadiusBL;
    thumbRData->radiusBr = info.thumbRadiusBR;
    NuColor thumbBgCol = {
        scrollbarStyle->thumbBackgroundR,
        scrollbarStyle->thumbBackgroundG,
        scrollbarStyle->thumbBackgroundB,
        scrollbarStyle->thumbBackgroundA
    };
    NuColor thumbBorderCol = {
        scrollbarStyle->thumbBorderR,
        scrollbarStyle->thumbBorderG,
        scrollbarStyle->thumbBorderB,
        scrollbarStyle->thumbBorderA
    };
    thumbRData->backgroundRGBA = PackColorIntoUint32(thumbBgCol);
    thumbRData->borderRGBA = PackColorIntoUint32(thumbBorderCol);
    thumbRData->borderTop = SCROLLBAR_THUMB_BORDER_TOP(scrollbarStyle, node);
    thumbRData->borderBottom = SCROLLBAR_THUMB_BORDER_BOTTOM(scrollbarStyle, node);
    thumbRData->borderLeft = SCROLLBAR_THUMB_BORDER_LEFT(scrollbarStyle, node);
    thumbRData->borderRight = SCROLLBAR_THUMB_BORDER_RIGHT(scrollbarStyle, node);
    if (clip) {
        thumbRData->clipTop = clip->top;
        thumbRData->clipBottom = clip->bottom;
        thumbRData->clipLeft = clip->left;
        thumbRData->clipRight = clip->right;
    }
    else {
        thumbRData->clipTop = 0;
        thumbRData->clipBottom = 16000;
        thumbRData->clipLeft = 0;
        thumbRData->clipRight = 16000;
    }
}

void Add_HScrollbarRenderData(
    Node* node, float z, float dpiScale, ClipBounds* clip,
    Stylesheet_Scrollbar_Style* scrollbarStyle,
    Array* borderRects
)
{
    ComputedScrollbarInfo info;
    COMPUTE_H_SCROLLBAR_INFO(scrollbarStyle, node, &info);

    // Track
    BorderRectRenderData* trackRData = Array_PushEmpty(borderRects);
    trackRData->x = info.trackX;
    trackRData->y = info.trackY;
    trackRData->z = z;
    trackRData->w = info.trackW;
    trackRData->h = info.trackH;
    trackRData->radiusTl = info.trackRadiusTL;
    trackRData->radiusTr = info.trackRadiusTR;
    trackRData->radiusBl = info.trackRadiusBL;
    trackRData->radiusBr = info.trackRadiusBR;
    NuColor trackCol = {
        scrollbarStyle->trackBackgroundR,
        scrollbarStyle->trackBackgroundG,
        scrollbarStyle->trackBackgroundB,
        scrollbarStyle->trackBackgroundA
    };
    NuColor borderCol = {
        scrollbarStyle->trackBorderR,
        scrollbarStyle->trackBorderG,
        scrollbarStyle->trackBorderB,
        scrollbarStyle->trackBorderA
    };
    trackRData->backgroundRGBA = PackColorIntoUint32(trackCol);
    trackRData->borderRGBA = PackColorIntoUint32(borderCol);
    trackRData->borderTop = SCROLLBAR_TRACK_BORDER_TOP(scrollbarStyle, node);
    trackRData->borderBottom = SCROLLBAR_TRACK_BORDER_BOTTOM(scrollbarStyle, node);
    trackRData->borderLeft = SCROLLBAR_TRACK_BORDER_LEFT(scrollbarStyle, node);
    trackRData->borderRight = SCROLLBAR_TRACK_BORDER_RIGHT(scrollbarStyle, node);
    if (clip) {
        trackRData->clipTop = clip->top;
        trackRData->clipBottom = clip->bottom;
        trackRData->clipLeft = clip->left;
        trackRData->clipRight = clip->right;
    }
    else {
        trackRData->clipTop = 0;
        trackRData->clipBottom = 16000;
        trackRData->clipLeft = 0;
        trackRData->clipRight = 16000;
    }

    // Thumb
    BorderRectRenderData* thumbRData = Array_PushEmpty(borderRects);
    thumbRData->x = info.thumbX;
    thumbRData->y = info.thumbY;
    thumbRData->z = z;
    thumbRData->w = info.thumbW;
    thumbRData->h = info.thumbH;
    thumbRData->radiusTl = info.thumbRadiusTL;
    thumbRData->radiusTr = info.thumbRadiusTR;
    thumbRData->radiusBl = info.thumbRadiusBL;
    thumbRData->radiusBr = info.thumbRadiusBR;
    NuColor thumbBgCol = {
        scrollbarStyle->thumbBackgroundR,
        scrollbarStyle->thumbBackgroundG,
        scrollbarStyle->thumbBackgroundB,
        scrollbarStyle->thumbBackgroundA
    };
    NuColor thumbBorderCol = {
        scrollbarStyle->thumbBorderR,
        scrollbarStyle->thumbBorderG,
        scrollbarStyle->thumbBorderB,
        scrollbarStyle->thumbBorderA
    };
    thumbRData->backgroundRGBA = PackColorIntoUint32(thumbBgCol);
    thumbRData->borderRGBA = PackColorIntoUint32(thumbBorderCol);
    thumbRData->borderTop = SCROLLBAR_THUMB_BORDER_TOP(scrollbarStyle, node);
    thumbRData->borderBottom = SCROLLBAR_THUMB_BORDER_BOTTOM(scrollbarStyle, node);
    thumbRData->borderLeft = SCROLLBAR_THUMB_BORDER_LEFT(scrollbarStyle, node);
    thumbRData->borderRight = SCROLLBAR_THUMB_BORDER_RIGHT(scrollbarStyle, node);
    if (clip) {
        thumbRData->clipTop = clip->top;
        thumbRData->clipBottom = clip->bottom;
        thumbRData->clipLeft = clip->left;
        thumbRData->clipRight = clip->right;
    }
    else {
        thumbRData->clipTop = 0;
        thumbRData->clipBottom = 16000;
        thumbRData->clipLeft = 0;
        thumbRData->clipRight = 16000;
    }
}

void NU_GenerateDrawlists()
{
    // Clear drawlists
    for (int i=0; i<Windows_Count(&GUI.displayManager.windows); i++) {
        Window* win = Windows_WindowAt(&GUI.displayManager.windows, i);
        Array_Clear(&win->drawlist.drawNodes);
        Array_Clear(&win->drawlist.clippedDrawNodes);
        Array_Clear(&win->drawlist.canvasNodes);
    }

    // Clear datastructures
    Array_Clear(&GUI.displayManager.clipArray);
    Array_Clear(&GUI.displayManager.absoluteRootNodes);

    // Add root to drawlist
    Node* root = GUI.tree.root;
    SetNodeDrawlist_Draw(&GUI.displayManager, root);

    // Traverse the tree
    BreadthFirstSearch* bfs = &GUI.bfs;
    BreadthFirstSearch_Reset(bfs, root);
    Node* node;
    while(BreadthFirstSearch_Next(bfs, &node)) {

        const bool clipEnabledV = NODE_V_OVERFLOW_CLIPPING_ENABLED(node);
        const bool clipEnabledH = NODE_H_OVERFLOW_CLIPPING_ENABLED(node);

        // Precompute node inner rect
        float nodeInnerX, nodeInnerY, nodeInnerWidth, nodeInnerHeight = 0;
        if (clipEnabledV) {
            nodeInnerY = node->base.y + NODE_BORDER_TOP(node) + node->base.padTop;
            nodeInnerHeight = NODE_INNER_HEIGHT(node);

            // Handle case where node is a table with a thead
            if (node->type == NU_TYPE_TABLE && node->childCount > 0) {
                if (node->firstChild->type == NU_TYPE_THEAD) {
                    nodeInnerY += node->firstChild->base.height;
                    nodeInnerHeight -= node->firstChild->base.height;
                }
            }
        }
        if (clipEnabledH) {
            nodeInnerX = node->base.x + NODE_BORDER_LEFT(node) + node->base.padLeft;
            nodeInnerWidth = NODE_INNER_WIDTH(node);
        }

        // Iterate over children
        Node* child = node->firstChild;
        while(child)
        {
            // Hide child if inherits parent's visibility OR should hide
            bool inheritHiddenness = child->type != NU_TYPE_WINDOW && NodeStateHidden(node);
            bool makeHidden = NodeStateHidden(child);
            if (inheritHiddenness || makeHidden) {
                child->stateFlags |= STATE_FLAG_HIDDEN;
                child = child->nextSibling; continue;
            }

            // Add child to list of root absolute nodes
            if (child->layoutFlags & POSITION_ABSOLUTE) {
                Array_Push(&GUI.displayManager.absoluteRootNodes, &child);
            }

            // If overlap clipping is enabled on parent
            if (child->type != NU_TYPE_WINDOW && (clipEnabledV || clipEnabledH))
            {
                NodeOverlap verticalOverlap = clipEnabledV ? NodeVerticalOverlapState(child, nodeInnerY, nodeInnerHeight) : NODE_OVERLAP_INSIDE;
                NodeOverlap horizontalOverlap = clipEnabledH ? NodeHorizontalOverlapState(child, nodeInnerX, nodeInnerWidth) : NODE_OVERLAP_INSIDE;

                // child not inside parent -> hide in this draw pass
                if (verticalOverlap == NODE_OVERLAP_OUTSIDE || horizontalOverlap == NODE_OVERLAP_OUTSIDE) {
                    child->stateFlags |= STATE_FLAG_HIDDEN;
                }

                // child overlaps parent boundary
                else if (verticalOverlap == NODE_OVERLAP_PARTIAL || horizontalOverlap == NODE_OVERLAP_PARTIAL) {

                    // Add clip bounds
                    ClipBounds* clip = Array_PushEmptyZero(&GUI.displayManager.clipArray);
                    clip->right = 16000;
                    clip->bottom = 16000;
                    clip->parentClipIndex = -1;
                    child->clipIndex = Array_Length(&GUI.displayManager.clipArray) - 1;

                    // Set child clip (top, bottom, left, right) to parent (top, bottom, left, right)
                    if (clipEnabledV) {
                        clip->top    = max(child->base.y, nodeInnerY);
                        clip->bottom = min(child->base.y + child->base.height, nodeInnerY + nodeInnerHeight - H_SCROLLBAR_RESERVE_HEIGHT(&GUI.stylesheet.scrollbarStyle, node));
                    }
                    if (clipEnabledH) {
                        clip->left   = max(child->base.x, nodeInnerX);
                        clip->right  = min(child->base.x + child->base.width, nodeInnerX + nodeInnerWidth - V_SCROLLBAR_RESERVE_WIDTH(&GUI.stylesheet.scrollbarStyle, node));
                    }
                    if (clipEnabledV || clipEnabledH)
                    {
                        clip->radiusRectTop    = node->base.y;
                        clip->radiusRectBottom = node->base.y + node->base.height;
                        clip->radiusRectLeft   = node->base.x;
                        clip->radiusRectRight  = node->base.x + node->base.width;
                        clip->radiusTL = node->base.borderRadiusTl;
                        clip->radiusTR = node->base.borderRadiusTr;
                        clip->radiusBL = node->base.borderRadiusBl;
                        clip->radiusBR = node->base.borderRadiusBr;
                    }

                    // If parent is also clipped -> merge clips (stack clipping behaviour)
                    if (node->clipIndex != -1) {
                        ClipBounds* parentClip = Array_Get(&GUI.displayManager.clipArray, node->clipIndex);
                        clip->top    = max(clip->top,    parentClip->top);
                        clip->bottom = min(clip->bottom, parentClip->bottom);
                        clip->left   = max(clip->left,   parentClip->left);
                        clip->right  = min(clip->right,  parentClip->right);
                        clip->parentClipIndex = node->clipIndex;
                    }

                    // Append node to correct window clipped node list
                    SetNodeDrawlist_Clipped(&GUI.displayManager, child);
                    if (child->type == NU_TYPE_CANVAS) SetNodeDrawlist_Canvas(&GUI.displayManager, child);
                }
                // child is contained squarely within parent
                else {
                    // If parent has clipping
                    if (node->clipIndex != -1) {
                        ClipBounds* clip = Array_Get(&GUI.displayManager.clipArray, node->clipIndex);

                        // Totally ignore children outside of inherited clip bounds
                        if (NodeOutsideBounds(child, clip->left, clip->right, clip->top, clip->bottom)) {
                            child->stateFlags |= STATE_FLAG_HIDDEN;
                        }
                        else {
                            child->clipIndex = node->clipIndex;
                            SetNodeDrawlist_Clipped(&GUI.displayManager, child);
                            if (child->type == NU_TYPE_CANVAS) SetNodeDrawlist_Canvas(&GUI.displayManager, child);
                        }
                    }
                    // Else neither parent nor child are clipped
                    else {
                        SetNodeDrawlist_Draw(&GUI.displayManager, child);
                        if (child->type == NU_TYPE_CANVAS) SetNodeDrawlist_Canvas(&GUI.displayManager, child);
                    }
                }
            }

            // Otherwise if only the parent is clipped -> child inherits clip from parent
            else if (node->clipIndex != -1) {
                ClipBounds* clip = Array_Get(&GUI.displayManager.clipArray, node->clipIndex);

                // Totally ignore children outside of inherited clip bounds
                if (NodeOutsideBounds(child, clip->left, clip->right, clip->top, clip->bottom)) {
                    child->stateFlags |= STATE_FLAG_HIDDEN;
                }
                else {
                    child->clipIndex = node->clipIndex;
                    SetNodeDrawlist_Clipped(&GUI.displayManager, child);
                    if (child->type == NU_TYPE_CANVAS) SetNodeDrawlist_Canvas(&GUI.displayManager, child);
                }
            }
            // Else neither parent nor child are clipped
            else {
                SetNodeDrawlist_Draw(&GUI.displayManager, child);
                if (child->type == NU_TYPE_CANVAS) SetNodeDrawlist_Canvas(&GUI.displayManager, child);
            }

            // move to the next child
            child = child->nextSibling;
        }
    }
}

void NU_BeginCanvasRenderTargetPass(NU_Canvas_Context* ctx, Window* window)
{
    CanvasRenderTarget* rt = &ctx->renderTarget;
    Node* node = ctx->node;
    bool MSAA_4X = Canvas_IS_MSAA_4X(ctx);

    // Clear values
    VkClearValue clearValues[3] = {0}; uint32 clearValueCount = 0;
    float r = (float)(node->base.backgroundR) / 255.0f;
    float g = (float)(node->base.backgroundG) / 255.0f;
    float b = (float)(node->base.backgroundB) / 255.0f;
    if (MSAA_4X) {
        clearValues[0].color        = (VkClearColorValue){{r, g, b, 1.0f}};
        clearValues[1].depthStencil = (VkClearDepthStencilValue){0.0f, 0};
        clearValues[2].color        = (VkClearColorValue){{r, g, b, 1.0f}};
        clearValueCount = 3;
    }
    else {
        clearValues[0].color = (VkClearColorValue){{r, g, b, 1.0f}};
        clearValues[1].depthStencil = (VkClearDepthStencilValue){0.0f, 0};
        clearValueCount = 2;
    }

    // Begin render pass
    VkRenderPass renderPass = GUI.displayManager.sharedRenderPass;
    if (MSAA_4X) renderPass = GUI.displayManager.sharedRenderPassMSAA4X;
    VkRenderPassBeginInfo renderInfo = {0};
    renderInfo.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderInfo.renderPass      = renderPass;
    renderInfo.framebuffer     = rt->framebuffer;
    renderInfo.renderArea      = (VkRect2D){ {0,0}, { rt->width, rt->height } };
    renderInfo.clearValueCount = clearValueCount;
    renderInfo.pClearValues    = clearValues;
    VkCommandBuffer cmd = Window_CurrentCommandBuffer(window);
    vkCmdBeginRenderPass(cmd, &renderInfo, VK_SUBPASS_CONTENTS_INLINE);
}

inline void NU_EndCanvasRenderTargetPass(NU_Canvas_Context* ctx, Window* window)
{
    VkCommandBuffer cmd = Window_CurrentCommandBuffer(window);

    vkCmdEndRenderPass(cmd);

    CanvasRenderTarget* renderTarget = &ctx->renderTarget;

    // MSAA resolve attachment already finishes in its final layout.
    if (renderTarget->msaaEnabled)
    {
        renderTarget->currentLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        return;
    }

    // Non-MSAA transition
    VkImageMemoryBarrier barrier = {
        .sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .srcAccessMask       = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
        .dstAccessMask       = VK_ACCESS_SHADER_READ_BIT,
        .oldLayout           = renderTarget->currentLayout,
        .newLayout           = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image               = renderTarget->image,
        .subresourceRange    = {
            .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel   = 0,
            .levelCount     = 1,
            .baseArrayLayer = 0,
            .layerCount     = 1
        }
    };

    vkCmdPipelineBarrier(
        cmd,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
        0, 0, NULL, 0, NULL, 1, &barrier
    );

    renderTarget->currentLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
}

void NU_CanvasDraw(NU_Canvas_Context* ctx, Window* window)
{
    Node* node = ctx->node;
    CanvasRenderTarget* rt = &ctx->renderTarget;
    ClipBounds* clip = Array_Get(&GUI.displayManager.clipArray, node->clipIndex);

    // Compute offsets and clipping bounds
    float offsetX = roundf(node->base.x + NODE_BORDER_LEFT(node) + node->base.padLeft);
    float offsetY = roundf(node->base.y + NODE_BORDER_TOP(node) + node->base.padTop);
    float top    = node->base.y + NODE_BORDER_TOP(node) + node->base.padTop;
    float bottom = node->base.y + node->base.height - NODE_BORDER_BOTTOM(node) - node->base.padBottom;
    float left   = node->base.x + NODE_BORDER_LEFT(node) + node->base.padLeft;
    float right  = node->base.x + node->base.width - NODE_BORDER_RIGHT(node) - node->base.padRight;
    if (clip)
    {
        top    = max(top, clip->top);
        bottom = max(bottom, clip->bottom);
        left   = max(left, clip->left);
        right  = max(right, clip->right);
    }
    ctx->canvasWidth  = node->base.width;
    ctx->canvasHeight = node->base.height;

    // Retarget z values of unseen vertices
    uint32 retargetedCount = 0;
    for (uint32 v = ctx->meshLayer.zValuesRetargeted; v < VertexSDFList_VertexCount(&ctx->meshLayer.vertexList); v++) {
        vertexSDF* vert = &ctx->meshLayer.vertexList.vertices[v];
        vert->z = ComputeZ((uint32)(vert->z), 0);
        retargetedCount++;
    }
    ctx->meshLayer.zValuesRetargeted += retargetedCount;

    // Retarget z values of unseen glyph render instances
    for (uint32 l=0; l<Array_Length(&ctx->textLayers); l++) {
        CanvasTextLayer* layer = Array_Get(&ctx->textLayers, l);
        retargetedCount = 0;
        for (uint32 g = layer->zValuesRetargeted; g < Array_Length(&layer->textRenderData); g++) {
            GlyphRenderData* renderData = Array_Get(&layer->textRenderData, g);
            renderData->z = ComputeZ((uint32)(renderData->z), 0);
            retargetedCount++;
        }
        layer->zValuesRetargeted += retargetedCount;
    }

    // Draw mesh layer
    NU_DrawVertexSDFList(
        window,
        &GUI.displayManager,
        &ctx->meshLayer.vertexList,
        0, 0,
        top, bottom, left, right,
        Canvas_IS_MSAA_4X(ctx)
    );

    // Draw text layers
    for (int l=0; l<Array_Length(&ctx->textLayers); l++) {
        CanvasTextLayer* layer = Array_Get(&ctx->textLayers, l);
        if (Array_Length(&layer->textRenderData) == 0) continue;
        Font* font = Stylesheet_Get_Font(&GUI.stylesheet, layer->fontIdx);
        NU_DrawText(
            window,
            &GUI.displayManager,
            font,
            &layer->textRenderData,
            0, 0,
            Canvas_IS_MSAA_4X(ctx)
        );
    }

    ctx->renderTargetUpToDate = true;
}

void NU_Draw()
{
    NU_GenerateDrawlists();

    // Clear GPU arena allocator
    ArenaAllocatorGPU_Clear(&GUI.displayManager.gpuArenaAlloc);

    // Re-upload font atlases as needed
    for (uint32 t=0; t<Array_Length(&GUI.stylesheet.fonts); t++) {
        Font* font = Stylesheet_Get_Font(&GUI.stylesheet, t);
        Font_UpdateGPU(
            font,
            GUI.displayManager.device,
            GUI.displayManager.physicalDevice,
            GUI.displayManager.commandPool,
            GUI.displayManager.graphicsQueue,
            GUI.displayManager.fontPool,
            GUI.displayManager.fontSetLayout
        );
    }

    Node* focusedInputNode = NULL;

    // For each window
    for (uint32 i=0; i<Windows_Count(&GUI.displayManager.windows); i++)
    {
        // Get the window
        Window* win = Windows_WindowAt(&GUI.displayManager.windows, i);
        int windowID = Windows_IDAt(&GUI.displayManager.windows, i);
        if (!win->repaint || win->waitingToPresent) continue;

        // Get window dimensions and drawlist
        NuWindowDrawlist* drawList = &win->drawlist;
        int winW_int, winH_int;
        SDL_GetWindowSizeInPixels(win->sdlWin, &winW_int, &winH_int);
        float winW = (float)winW_int;
        float winH = (float)winH_int;
        float dpiScale = win->renderScale;

        // For each canvas in window
        // Perform an off screen render
        // to canvas render target if necessary
        for (uint32 n=0; n<Array_Length(&drawList->canvasNodes); n++)
        {
            Node* node = *(Node**)Array_Get(&drawList->canvasNodes, n);
            NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, node->special.canvas.ctxHandle);
            if (ctx)
            {
                // Update / destroy render target if settings changed -> returns true if changed
                bool changed = Canvas_CommitDesiredRenderType(ctx, &GUI.displayManager, &GUI.imageResourceManager);

                // If there is a render target and the render target changed -> redraw
                if (ctx->currentRenderType != NU_CANVAS_TYPE_UNBUFFERED && (changed || !ctx->renderTargetUpToDate)) {
                     NU_BeginCanvasRenderTargetPass(ctx, win);
                     NU_CanvasDraw(ctx, win);
                     NU_EndCanvasRenderTargetPass(ctx, win);
                 }
            }
        }

        // Start frame -> start recording commands for the window framebuffer
        if (!Window_StartFrame(win, &GUI.displayManager)) continue;

        // Clear border rect renderdata array
        Array_Clear(&GUI.borderRectsRenderData);

        // Clear per-font text renderdata arrays
        for (int j=0; j<Array_Length(&GUI.perFontTextRenderData); j++) {
            Array* textRenderData = Array_Get(&GUI.perFontTextRenderData, j);
            Array_Clear(textRenderData);
            Array* clippedTextRenderData = Array_Get(&GUI.perFontClippedTextRenderData, j);
            Array_Clear(clippedTextRenderData);
        }

        // Lazily create image render groups
        int renderGroupImageCapacity = Array_Length(&GUI.imageRenderGroups) * 8;
        int numGroupsToAdd = 0;
        if (renderGroupImageCapacity < Array_Length(&GUI.imageResourceManager.imageResources)) {
            int imageCapacityShortfall = Array_Length(&GUI.imageResourceManager.imageResources) - renderGroupImageCapacity;
            numGroupsToAdd = (imageCapacityShortfall + 7) / 8;
            for (int j=0; j<numGroupsToAdd; j++) {
                ImageRenderGroup* newGroup = Array_PushEmpty(&GUI.imageRenderGroups);
                Array_Init(&newGroup->imagesRenderData, sizeof(ImageRenderData), 16);
            }
        }

        // Clear image group renderdata arrays (excluding groups that were just added)
        for (int j=0; j<Array_Length(&GUI.imageRenderGroups) - numGroupsToAdd; j++) {
            ImageRenderGroup* imageRenderGroup = Array_Get(&GUI.imageRenderGroups, j);
            Array_Clear(&imageRenderGroup->imagesRenderData);
        }

        // Construct renderdata for non-clipped nodes
        for (uint32 n=0; n<drawList->drawNodes.size; n++)
        {
            Node* node = *(Node**)Array_Get(&drawList->drawNodes, n);

            // Border rect render data
            Add_NodeRectRenderData(node, ComputeZ(node->layer + ABSOLUTE_Z_LAYER * NodeStatePosAbsolute(node), 0), dpiScale, NULL, &GUI.borderRectsRenderData);
            if (NODE_CONTENTS_OVERFLOW_V(node) && (node->layoutFlags & (OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_SCROLL_OVERLAY))) {
                Add_VScrollbarRenderData(
                    node,
                    ComputeZ(node->layer + SCROLL_OVERLAY_Z_LAYER + ABSOLUTE_Z_LAYER * NodeStatePosAbsolute(node), 1),
                    dpiScale,
                    NULL,
                    &GUI.stylesheet.scrollbarStyle,
                    &GUI.borderRectsRenderData
                );
            }
            if (NODE_CONTENTS_OVERFLOW_H(node) && (node->layoutFlags & (OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_SCROLL_OVERLAY))) {
                Add_HScrollbarRenderData(
                    node,
                    ComputeZ(node->layer + SCROLL_OVERLAY_Z_LAYER + ABSOLUTE_Z_LAYER * NodeStatePosAbsolute(node), 1),
                    dpiScale,
                    NULL,
                    &GUI.stylesheet.scrollbarStyle,
                    &GUI.borderRectsRenderData
                );
            }

            // Text content render data
            if (NODE_HAS_TEXT_CONTENT(node)) {
                Array* textRenderData = Array_Get(&GUI.perFontTextRenderData, node->fontIdx);
                NU_AddNodeTextToRenderDataArray(node, NULL, ComputeZ(node->layer + ABSOLUTE_Z_LAYER * NodeStatePosAbsolute(node), 1), dpiScale, textRenderData);
            }

            // Text input render data
            else if (node->type == NU_TYPE_INPUT) {
                ClipBounds clip = {0};
                clip.top = node->base.y + NODE_BORDER_TOP(node) + node->base.padTop;
                clip.left = node->base.x + NODE_BORDER_LEFT(node) + node->base.padLeft;
                clip.right = node->base.x + node->base.width - NODE_BORDER_RIGHT(node) - node->base.padRight;
                clip.bottom = node->base.y + node->base.height - NODE_BORDER_BOTTOM(node) - node->base.padBottom;
                clip.radiusTL = 0;
                clip.radiusTR = 0;
                clip.radiusBL = 0;
                clip.radiusBR = 0;
                Array* clippedTextRenderData = Array_Get(&GUI.perFontClippedTextRenderData, node->fontIdx);
                AddTextInputRenderData(node, &clip, dpiScale, clippedTextRenderData, &GUI.borderRectsRenderData);
            }

            // Image render data
            if (node->special.image.imageHandle != 0 && node->type == NU_TYPE_IMAGE)
            {
                // Get image render group
                int imageHandle = node->special.image.imageHandle;
                ImageView* imageView = ImageResourceManager_GetImageView(&GUI.imageResourceManager, imageHandle);
                int groupIndex = imageView->imageResourceIndex / 8;
                uint8 groupImageIndex = imageView->imageResourceIndex % 8;
                ImageRenderGroup* imageRenderGroup = Array_Get(&GUI.imageRenderGroups, groupIndex);

                // Create image render data in group
                ImageRenderData* renderData = Array_PushEmpty(&imageRenderGroup->imagesRenderData);
                renderData->x = node->base.x + NODE_BORDER_LEFT(node) + node->base.padLeft;
                renderData->y = node->base.y + NODE_BORDER_TOP(node) + node->base.padTop;
                renderData->z = ComputeZ(node->layer + ABSOLUTE_Z_LAYER * NodeStatePosAbsolute(node), 2);
                renderData->w = node->base.width - NODE_BORDER_PAD_WIDTH(node);
                renderData->h = node->base.height - NODE_BORDER_PAD_HEIGHT(node);
                renderData->u0 = imageView->u0;
                renderData->v0 = imageView->v0;
                renderData->u1 = imageView->u1;
                renderData->v1 = imageView->v1;
                renderData->clipTop = node->base.y + NODE_BORDER_TOP(node) + node->base.padTop;
                renderData->clipBottom = node->base.y + node->base.height - NODE_BORDER_BOTTOM(node) - node->base.padBottom;
                renderData->clipLeft = node->base.x + NODE_BORDER_LEFT(node) + node->base.padLeft;
                renderData->clipRight = node->base.x + node->base.width - NODE_BORDER_RIGHT(node) - node->base.padRight;
                renderData->clipRadiusTopLeft = node->base.borderRadiusTl;
                renderData->clipRadiusTopRight = node->base.borderRadiusTr;
                renderData->clipRadiusBottomLeft = node->base.borderRadiusBl;
                renderData->clipRadiusBottomRight = node->base.borderRadiusBr;
                renderData->clipRadiusRectTop = node->base.y;
                renderData->clipRadiusRectBottom = node->base.y + node->base.height;
                renderData->clipRadiusRectLeft = node->base.x;
                renderData->clipRadiusRectRight = node->base.x + node->base.width;
                renderData->clipRadiusRectBorderTop = NODE_BORDER_TOP(node);
                renderData->clipRadiusRectBorderBottom = NODE_BORDER_BOTTOM(node);
                renderData->clipRadiusRectBorderLeft = NODE_BORDER_LEFT(node);
                renderData->clipRadiusRectBorderRight = NODE_BORDER_RIGHT(node);
                renderData->textureIndex = groupImageIndex;
                renderData->filter = node->special.image.filter;
                renderData->repeat = node->special.image.repeat;
            }
        }

        // Construct render data for clipped nodes
        for (uint32 n=0; n<drawList->clippedDrawNodes.size; n++) {
            Node* node = *(Node**)Array_Get(&drawList->clippedDrawNodes, n);

            // Border rect render data
            ClipBounds* clip = Array_Get(&GUI.displayManager.clipArray, node->clipIndex);
            Add_NodeRectRenderData(node, ComputeZ(node->layer + ABSOLUTE_Z_LAYER * NodeStatePosAbsolute(node), 0), dpiScale, clip, &GUI.borderRectsRenderData);
            if (NODE_CONTENTS_OVERFLOW_V(node) && (node->layoutFlags & (OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_SCROLL_OVERLAY))) {
                Add_VScrollbarRenderData(
                    node,
                    ComputeZ(node->layer + SCROLL_OVERLAY_Z_LAYER + ABSOLUTE_Z_LAYER * NodeStatePosAbsolute(node), 1),
                    dpiScale,
                    clip,
                    &GUI.stylesheet.scrollbarStyle,
                    &GUI.borderRectsRenderData
                );
            }
            if (NODE_CONTENTS_OVERFLOW_H(node) && (node->layoutFlags & (OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_SCROLL_OVERLAY))) {
                Add_HScrollbarRenderData(
                    node,
                    ComputeZ(node->layer + SCROLL_OVERLAY_Z_LAYER + ABSOLUTE_Z_LAYER * NodeStatePosAbsolute(node), 1),
                    dpiScale,
                    clip,
                    &GUI.stylesheet.scrollbarStyle,
                    &GUI.borderRectsRenderData
                );
            }

            // Text content render data
            if (NODE_HAS_TEXT_CONTENT(node)) {
                Font* font = Stylesheet_Get_Font(&GUI.stylesheet, node->fontIdx);
                Array* textRenderData = Array_Get(&GUI.perFontClippedTextRenderData, node->fontIdx);
                NU_AddNodeTextToRenderDataArray(node, clip, ComputeZ(node->layer + ABSOLUTE_Z_LAYER * NodeStatePosAbsolute(node), 1), dpiScale, textRenderData);
            }

            // Text input render data
            else if (node->type == NU_TYPE_INPUT) {
                TextInput* textInput = Container_Get(&GUI.textInputs, node->special.input.textInputHandle);
                ClipBounds innerClip;
                innerClip.top = node->base.y + NODE_BORDER_TOP(node) + node->base.padTop;
                innerClip.left = node->base.x + NODE_BORDER_LEFT(node) + node->base.padLeft;
                innerClip.right = node->base.x + node->base.width - NODE_BORDER_RIGHT(node) - node->base.padRight;
                innerClip.bottom = node->base.y + node->base.height - NODE_BORDER_BOTTOM(node) - node->base.padBottom;
                innerClip.top = fmax(innerClip.top, clip->top);
                innerClip.bottom = fmin(innerClip.bottom, clip->bottom);
                innerClip.left = fmax(innerClip.left, clip->left);
                innerClip.right = fmin(innerClip.right, clip->right);
                innerClip.radiusTL = 0;
                innerClip.radiusTR = 0;
                innerClip.radiusBL = 0;
                innerClip.radiusBR = 0;
                innerClip.radiusRectTop = 0;
                innerClip.radiusRectBottom = 0;
                innerClip.radiusRectLeft = 0;
                innerClip.radiusRectRight = 0;
                Array* clippedTextRenderData = Array_Get(&GUI.perFontClippedTextRenderData, node->fontIdx);
                AddTextInputRenderData(node, &innerClip, dpiScale, clippedTextRenderData, &GUI.borderRectsRenderData);
            }

            // Image render data
            if (node->special.image.imageHandle != 0 && node->type == NU_TYPE_IMAGE)
            {
                // Get image render group
                int imageHandle = node->special.image.imageHandle;
                ImageView* imageView = ImageResourceManager_GetImageView(&GUI.imageResourceManager, imageHandle);
                int groupIndex = imageView->imageResourceIndex / 8;
                uint8 groupImageIndex = imageView->imageResourceIndex % 8;
                ImageRenderGroup* imageRenderGroup = Array_Get(&GUI.imageRenderGroups, groupIndex);

                // Create image render data in group
                ImageRenderData* renderData = Array_PushEmpty(&imageRenderGroup->imagesRenderData);
                renderData->x = node->base.x + NODE_BORDER_LEFT(node) + node->base.padLeft;
                renderData->y = node->base.y + NODE_BORDER_TOP(node) + node->base.padTop;
                renderData->z = ComputeZ(node->layer + ABSOLUTE_Z_LAYER * NodeStatePosAbsolute(node), 2);
                renderData->w = node->base.width - NODE_BORDER_PAD_WIDTH(node);
                renderData->h = node->base.height - NODE_BORDER_PAD_HEIGHT(node);
                renderData->u0 = imageView->u0;
                renderData->v0 = imageView->v0;
                renderData->u1 = imageView->u1;
                renderData->v1 = imageView->v1;
                renderData->clipTop = clip->top;
                renderData->clipBottom = clip->bottom;
                renderData->clipLeft = clip->left;
                renderData->clipRight = clip->right;
                renderData->clipTop = node->base.y + NODE_BORDER_TOP(node) + node->base.padTop;
                renderData->clipBottom = node->base.y + node->base.height - NODE_BORDER_BOTTOM(node) - node->base.padBottom;
                renderData->clipLeft = node->base.x + NODE_BORDER_LEFT(node) + node->base.padLeft;
                renderData->clipRight = node->base.x + node->base.width - NODE_BORDER_RIGHT(node) - node->base.padRight;
                renderData->textureIndex = groupImageIndex;
                renderData->filter = node->special.image.filter;
                renderData->repeat = node->special.image.repeat;
            }
        }

        // Draw unclipped border rects (1 draw call)
        NU_DrawBorderRects(win, &GUI.displayManager, &GUI.borderRectsRenderData, false);

        // Draw unclipped text (1 draw call per font)
        for (uint32 t=0; t<Array_Length(&GUI.stylesheet.fonts); t++) {
            Font* font = Stylesheet_Get_Font(&GUI.stylesheet, t);
            Array* textRenderData = Array_Get(&GUI.perFontTextRenderData, t);
            NU_DrawText(win, &GUI.displayManager, font, textRenderData, 0, 0, false);
        }

        // Draw clipped text (1 draw call per font)
        for (uint32 t=0; t<Array_Length(&GUI.stylesheet.fonts); t++) {
            Font* font = Stylesheet_Get_Font(&GUI.stylesheet, t);
            Array* clippedTextRenderData = Array_Get(&GUI.perFontClippedTextRenderData, t);
            NU_DrawClippedText(win, &GUI.displayManager, font, clippedTextRenderData, 0, 0, false);
        }

        // Render unbuffered canvases + composite buffered canvas render targets
        for (uint32 n=0; n<Array_Length(&drawList->canvasNodes); n++) {
            Node* node = *(Node**)Array_Get(&drawList->canvasNodes, n);
            NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, node->special.canvas.ctxHandle);
            if (ctx == NULL) continue;

            // Draw to window frame buffer
            if (ctx->currentRenderType == NU_CANVAS_TYPE_UNBUFFERED) {
                NU_CanvasDraw(ctx, win);
            }
            // Composite already drawn canvas
            else {
                ImageRenderData renderData;
                renderData.x = node->base.x + NODE_BORDER_LEFT(node) + node->base.padLeft;
                renderData.y = node->base.y + NODE_BORDER_TOP(node) + node->base.padTop;
                renderData.z = ComputeZ(node->layer + ABSOLUTE_Z_LAYER * NodeStatePosAbsolute(node), 1);
                renderData.w = floorf(NODE_INNER_WIDTH(node) * dpiScale);
                renderData.h = floorf(NODE_INNER_HEIGHT(node) * dpiScale);
                renderData.u0 = 0.0f;
                renderData.v0 = 0.0f;
                renderData.u1 = 1.0f;
                renderData.v1 = 1.0f;
                renderData.clipTop = 0;
                renderData.clipBottom = 16000;
                renderData.clipLeft = 0;
                renderData.clipRight = 16000;
                renderData.clipRadiusTopLeft = 0;
                renderData.clipRadiusTopRight = 0;
                renderData.clipRadiusBottomLeft = 0;
                renderData.clipRadiusBottomRight = 0;
                renderData.textureIndex = 0;
                renderData.filter = IMAGE_FILTER_NEAREST;
                renderData.repeat = IMAGE_REPEAT_NONE;
                NU_DrawCanvasRenderTarget(win, &GUI.displayManager, &renderData, ctx->renderTarget.descriptorSet, false);
            }
        }

        // Draw images (1 draw call per image render group)
        for (int i=0; i<Array_Length(&GUI.imageRenderGroups); i++) {
            ImageRenderGroup* imageRenderGroup = Array_Get(&GUI.imageRenderGroups, i);
            NU_DrawImages(win, &GUI.displayManager, &GUI.imageResourceManager, imageRenderGroup, false);
        }

        // End frame -> stop recording commands for the window frame buffer
        Window_EndFrame(win, &GUI.displayManager);
        win->repaint = false;

        // Present
        Window_Present(win, &GUI.displayManager);
        GUI.displayManager.numWindowsWaitingToPresent++;
        win->waitingToPresent = true;
    }
}
