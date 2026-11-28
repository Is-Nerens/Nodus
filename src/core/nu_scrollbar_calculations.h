#pragma once

static inline float V_SCROLLBAR_TRACK_WIDTH(Stylesheet_Scrollbar_Style* scrollbarStyle)
{
    float thumbWidth = (float)scrollbarStyle->thumbThickness;
    if (thumbWidth < 2) thumbWidth = 2;
    return thumbWidth + scrollbarStyle->trackPadLeft + scrollbarStyle->trackPadRight;
}

static inline float H_SCROLLBAR_TRACK_HEIGHT(Stylesheet_Scrollbar_Style* scrollbarStyle)
{
    float thumbHeight = (float)scrollbarStyle->thumbThickness;
    if (thumbHeight < 2) thumbHeight = 2;
    return thumbHeight + scrollbarStyle->trackPadTop + scrollbarStyle->trackPadBottom;
}

// Width reserved at the right edge by the vertical scrollbar (0 if inactive)
static inline float COMPUTE_V_SCROLLBAR_RESERVE_WIDTH(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node)
{
    bool vScrollbarActive = (node->layoutFlags & (OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_SCROLL_OVERLAY)) && NODE_CONTENTS_OVERFLOW_V(node);
    return vScrollbarActive ? V_SCROLLBAR_TRACK_WIDTH(scrollbarStyle) : 0.0f;
}

typedef struct ComputedScrollbarInfo {
    float32 thumbX, thumbY;
    float32 thumbW, thumbH;
    float32 trackX, trackY;
    float32 trackW, trackH;
    float32 thumbRadiusTL, thumbRadiusTR;
    float32 thumbRadiusBL, thumbRadiusBR;
    float32 trackRadiusTL, trackRadiusTR;
    float32 trackRadiusBL, trackRadiusBR;
} ComputedScrollbarInfo;

void COMPUTE_V_SCROLLBAR_INFO(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node, ComputedScrollbarInfo* infoOut)
{
    const NodePublicBase* n = &node->base;

    infoOut->thumbW = (float)scrollbarStyle->thumbThickness;
    if (infoOut->thumbW < 2) infoOut->thumbW = 2;

    // Compute thumb-constrained track width
    infoOut->trackW = infoOut->thumbW + (float)scrollbarStyle->trackPadLeft + (float)scrollbarStyle->trackPadRight;

    // Compute track height
    infoOut->trackH = n->height - NODE_BORDER_TOP_BOTTOM(node);
    float usableTrackHeight = infoOut->trackH - scrollbarStyle->trackPadTop - scrollbarStyle->trackPadBottom;

    // Compute track pos
    infoOut->trackX = n->x + n->width - NODE_BORDER_RIGHT(node) - infoOut->trackW;
    infoOut->trackY = n->y + NODE_BORDER_TOP(node);

    // Compute scroll transform values
    float scrollContentHeight = n->contentHeight;
    float scrollViewHeight = usableTrackHeight - n->padTop - n->padBottom;
    float scrollScaleFactor = scrollViewHeight / scrollContentHeight;

    // Compute thumb pos and constrained height
    infoOut->thumbH = fmaxf(scrollViewHeight / n->contentHeight * usableTrackHeight, scrollbarStyle->thumbMinLength);
    float scrollTravel = usableTrackHeight - infoOut->thumbH;
    infoOut->thumbY = infoOut->trackY + scrollbarStyle->trackPadTop + n->scrollV * scrollTravel;
    infoOut->thumbX = infoOut->trackX + scrollbarStyle->trackPadLeft;

    // Track radii
    infoOut->trackRadiusTL = scrollbarStyle->trackBorderRadiusTl;
    infoOut->trackRadiusTR = scrollbarStyle->trackBorderRadiusTr;
    infoOut->trackRadiusBL = scrollbarStyle->trackBorderRadiusBl;
    infoOut->trackRadiusBR = scrollbarStyle->trackBorderRadiusBr;
    float trackLeftRadiiSum   = infoOut->trackRadiusTL + infoOut->trackRadiusBL;
    float trackRightRadiiSum  = infoOut->trackRadiusTR + infoOut->trackRadiusBR;
    float trackTopRadiiSum    = infoOut->trackRadiusTL + infoOut->trackRadiusTR;
    float trackBottomRadiiSum = infoOut->trackRadiusBL + infoOut->trackRadiusBR;
    if (trackLeftRadiiSum   > infoOut->trackH) { float scale = infoOut->trackH / trackLeftRadiiSum;   infoOut->trackRadiusTL *= scale; infoOut->trackRadiusBL *= scale; }
    if (trackRightRadiiSum  > infoOut->trackH) { float scale = infoOut->trackH / trackRightRadiiSum;  infoOut->trackRadiusTR *= scale; infoOut->trackRadiusBR *= scale; }
    if (trackTopRadiiSum    > infoOut->trackW) { float scale = infoOut->trackW / trackTopRadiiSum;    infoOut->trackRadiusTL *= scale; infoOut->trackRadiusTR *= scale; }
    if (trackBottomRadiiSum > infoOut->trackW) { float scale = infoOut->trackW / trackBottomRadiiSum; infoOut->trackRadiusBL *= scale; infoOut->trackRadiusBR *= scale; }

    // Thumb radii
    infoOut->thumbRadiusTL = scrollbarStyle->thumbBorderRadiusTl;
    infoOut->thumbRadiusTR = scrollbarStyle->thumbBorderRadiusTr;
    infoOut->thumbRadiusBL = scrollbarStyle->thumbBorderRadiusBl;
    infoOut->thumbRadiusBR = scrollbarStyle->thumbBorderRadiusBr;
    float thumbLeftRadiiSum   = infoOut->thumbRadiusTL + infoOut->thumbRadiusBL;
    float thumbRightRadiiSum  = infoOut->thumbRadiusTR + infoOut->thumbRadiusBR;
    float thumbTopRadiiSum    = infoOut->thumbRadiusTL + infoOut->thumbRadiusTR;
    float thumbBottomRadiiSum = infoOut->thumbRadiusBL + infoOut->thumbRadiusBR;
    if (thumbLeftRadiiSum   > infoOut->thumbH) { float scale = infoOut->thumbH / thumbLeftRadiiSum;   infoOut->thumbRadiusTL *= scale; infoOut->thumbRadiusBL *= scale; }
    if (thumbRightRadiiSum  > infoOut->thumbH) { float scale = infoOut->thumbH / thumbRightRadiiSum;  infoOut->thumbRadiusTR *= scale; infoOut->thumbRadiusBR *= scale; }
    if (thumbTopRadiiSum    > infoOut->thumbW) { float scale = infoOut->thumbW / thumbTopRadiiSum;    infoOut->thumbRadiusTL *= scale; infoOut->thumbRadiusTR *= scale; }
    if (thumbBottomRadiiSum > infoOut->thumbW) { float scale = infoOut->thumbW / thumbBottomRadiiSum; infoOut->thumbRadiusBL *= scale; infoOut->thumbRadiusBR *= scale; }
}

void COMPUTE_H_SCROLLBAR_INFO(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node, ComputedScrollbarInfo* infoOut)
{
    const NodePublicBase* n = &node->base;

    // Thumb thickness is the cross-axis size, which is the height here
    infoOut->thumbH = (float)scrollbarStyle->thumbThickness;
    if (infoOut->thumbH < 2) infoOut->thumbH = 2;

    // Thumb-constrained track height (thickness of the gutter)
    infoOut->trackH = infoOut->thumbH + (float)scrollbarStyle->trackPadTop + (float)scrollbarStyle->trackPadBottom;

    // Space taken by the vertical scrollbar (if present) at the right edge
    float vScrollbarReserveWidth = COMPUTE_V_SCROLLBAR_RESERVE_WIDTH(scrollbarStyle, node);

    // Track length along the scroll axis
    infoOut->trackW = n->width - NODE_BORDER_LEFT_RIGHT(node) - vScrollbarReserveWidth;
    float usableTrackWidth = infoOut->trackW - (float)scrollbarStyle->trackPadLeft - (float)scrollbarStyle->trackPadRight;

    // Track pos (docked to the bottom edge, inside the node's border)
    infoOut->trackX = n->x + NODE_BORDER_LEFT(node);
    infoOut->trackY = n->y + n->height - NODE_BORDER_BOTTOM(node) - infoOut->trackH;

    // Scroll transform values
    float scrollViewWidth = usableTrackWidth - n->padLeft - n->padRight;

    // Thumb length and position
    infoOut->thumbW = fmaxf(scrollViewWidth / n->contentWidth * usableTrackWidth, (float)scrollbarStyle->thumbMinLength);
    float scrollTravel = usableTrackWidth - infoOut->thumbW;
    infoOut->thumbX = infoOut->trackX + (float)scrollbarStyle->trackPadLeft + n->scrollX * scrollTravel;
    infoOut->thumbY = infoOut->trackY + (float)scrollbarStyle->trackPadTop;

    // Track radii
    infoOut->trackRadiusTL = scrollbarStyle->trackBorderRadiusTl;
    infoOut->trackRadiusTR = scrollbarStyle->trackBorderRadiusTr;
    infoOut->trackRadiusBL = scrollbarStyle->trackBorderRadiusBl;
    infoOut->trackRadiusBR = scrollbarStyle->trackBorderRadiusBr;
    float trackLeftRadiiSum   = infoOut->trackRadiusTL + infoOut->trackRadiusBL;
    float trackRightRadiiSum  = infoOut->trackRadiusTR + infoOut->trackRadiusBR;
    float trackTopRadiiSum    = infoOut->trackRadiusTL + infoOut->trackRadiusTR;
    float trackBottomRadiiSum = infoOut->trackRadiusBL + infoOut->trackRadiusBR;
    if (trackLeftRadiiSum   > infoOut->trackH) { float scale = infoOut->trackH / trackLeftRadiiSum;   infoOut->trackRadiusTL *= scale; infoOut->trackRadiusBL *= scale; }
    if (trackRightRadiiSum  > infoOut->trackH) { float scale = infoOut->trackH / trackRightRadiiSum;  infoOut->trackRadiusTR *= scale; infoOut->trackRadiusBR *= scale; }
    if (trackTopRadiiSum    > infoOut->trackW) { float scale = infoOut->trackW / trackTopRadiiSum;    infoOut->trackRadiusTL *= scale; infoOut->trackRadiusTR *= scale; }
    if (trackBottomRadiiSum > infoOut->trackW) { float scale = infoOut->trackW / trackBottomRadiiSum; infoOut->trackRadiusBL *= scale; infoOut->trackRadiusBR *= scale; }

    // Thumb radii
    infoOut->thumbRadiusTL = scrollbarStyle->thumbBorderRadiusTl;
    infoOut->thumbRadiusTR = scrollbarStyle->thumbBorderRadiusTr;
    infoOut->thumbRadiusBL = scrollbarStyle->thumbBorderRadiusBl;
    infoOut->thumbRadiusBR = scrollbarStyle->thumbBorderRadiusBr;
    float thumbLeftRadiiSum   = infoOut->thumbRadiusTL + infoOut->thumbRadiusBL;
    float thumbRightRadiiSum  = infoOut->thumbRadiusTR + infoOut->thumbRadiusBR;
    float thumbTopRadiiSum    = infoOut->thumbRadiusTL + infoOut->thumbRadiusTR;
    float thumbBottomRadiiSum = infoOut->thumbRadiusBL + infoOut->thumbRadiusBR;
    if (thumbLeftRadiiSum   > infoOut->thumbH) { float scale = infoOut->thumbH / thumbLeftRadiiSum;   infoOut->thumbRadiusTL *= scale; infoOut->thumbRadiusBL *= scale; }
    if (thumbRightRadiiSum  > infoOut->thumbH) { float scale = infoOut->thumbH / thumbRightRadiiSum;  infoOut->thumbRadiusTR *= scale; infoOut->thumbRadiusBR *= scale; }
    if (thumbTopRadiiSum    > infoOut->thumbW) { float scale = infoOut->thumbW / thumbTopRadiiSum;    infoOut->thumbRadiusTL *= scale; infoOut->thumbRadiusTR *= scale; }
    if (thumbBottomRadiiSum > infoOut->thumbW) { float scale = infoOut->thumbW / thumbBottomRadiiSum; infoOut->thumbRadiusBL *= scale; infoOut->thumbRadiusBR *= scale; }
}

float32 COMPUTE_SCROLL_X_OFFSET(const Node* node)
{
    float viewW = node->base.width - NODE_BORDER_LEFT_RIGHT(node) - node->base.padLeft - node->base.padRight;
    float contentScrollRange = fmaxf(node->base.contentWidth - viewW, 0.0f);
    return -node->base.scrollX * contentScrollRange;
}

float32 COMPUTE_SCROLL_Y_OFFSET(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node)
{
    float viewH = node->base.height - NODE_BORDER_TOP_BOTTOM(node) - node->base.padTop - node->base.padBottom;
    float horizontalScrollbarExtraHeight = 0.0f;
    if (NODE_CONTENTS_OVERFLOW_H(node) && (node->layoutFlags & (OVERFLOW_HORIZONTAL_SCROLL))) {
        horizontalScrollbarExtraHeight = H_SCROLLBAR_TRACK_HEIGHT(scrollbarStyle);
    }
    float contentScrollRange = fmaxf(node->base.contentHeight + horizontalScrollbarExtraHeight - viewH, 0.0f);
    return -node->base.scrollV * contentScrollRange;
}
