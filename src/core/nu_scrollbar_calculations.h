#pragma once

static inline StylesheetScrollThumbStyle* SCROLLBAR_ACTIVE_THUMB_STYLE(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node, bool verticalScrollbar)
{
    bool pressed = verticalScrollbar ? GUI.vScrollbarPressed && node == GUI.scroll_mouse_down_node : GUI.hScrollbarPressed && node == GUI.scroll_mouse_down_node;
    bool hovered = verticalScrollbar ? GUI.vScrollbarHovered && node == GUI.scroll_hovered_node : GUI.hScrollbarHovered && node == GUI.scroll_hovered_node;
    if (pressed) return &scrollbarStyle->pressThumb;
    if (hovered) return &scrollbarStyle->hoverThumb;
    return &scrollbarStyle->baseThumb;
}

static inline float32 SCROLLBAR_TRACK_BORDER_TOP(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node)
{
    float32 h = (float32)!!(scrollbarStyle->trackBorderHairlineFlags & BORDER_TOP_HAIRLINE);
    return (float32)scrollbarStyle->trackBorderTop * (1.0f + h * node->inverseDpiScaleMinusOne);
}

static inline float32 SCROLLBAR_TRACK_BORDER_BOTTOM(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node)
{
    float32 h = (float32)!!(scrollbarStyle->trackBorderHairlineFlags & BORDER_BOTTOM_HAIRLINE);
    return (float32)scrollbarStyle->trackBorderBottom * (1.0f + h * node->inverseDpiScaleMinusOne);
}

static inline float32 SCROLLBAR_TRACK_BORDER_LEFT(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node)
{
    float32 h = (float32)!!(scrollbarStyle->trackBorderHairlineFlags & BORDER_LEFT_HAIRLINE);
    return (float32)scrollbarStyle->trackBorderLeft * (1.0f + h * node->inverseDpiScaleMinusOne);
}

static inline float32 SCROLLBAR_TRACK_BORDER_RIGHT(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node)
{
    float32 h = (float32)!!(scrollbarStyle->trackBorderHairlineFlags & BORDER_RIGHT_HAIRLINE);
    return (float32)scrollbarStyle->trackBorderRight * (1.0f + h * node->inverseDpiScaleMinusOne);
}

static inline float32 SCROLLBAR_THUMB_BORDER_TOP(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node, bool verticalScrollbar)
{
    StylesheetScrollThumbStyle* thumbStyle = SCROLLBAR_ACTIVE_THUMB_STYLE(scrollbarStyle, node, verticalScrollbar);
    float32 h = (float32)!!(thumbStyle->thumbBorderHairlineFlags & BORDER_TOP_HAIRLINE);
    return (float32)thumbStyle->thumbBorderTop * (1.0f + h * node->inverseDpiScaleMinusOne);
}

static inline float32 SCROLLBAR_THUMB_BORDER_BOTTOM(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node, bool verticalScrollbar)
{
    StylesheetScrollThumbStyle* thumbStyle = SCROLLBAR_ACTIVE_THUMB_STYLE(scrollbarStyle, node, verticalScrollbar);
    float32 h = (float32)!!(thumbStyle->thumbBorderHairlineFlags & BORDER_BOTTOM_HAIRLINE);
    return (float32)thumbStyle->thumbBorderBottom * (1.0f + h * node->inverseDpiScaleMinusOne);
}

static inline float32 SCROLLBAR_THUMB_BORDER_LEFT(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node, bool verticalScrollbar)
{
    StylesheetScrollThumbStyle* thumbStyle = SCROLLBAR_ACTIVE_THUMB_STYLE(scrollbarStyle, node, verticalScrollbar);
    float32 h = (float32)!!(thumbStyle->thumbBorderHairlineFlags & BORDER_LEFT_HAIRLINE);
    return (float32)thumbStyle->thumbBorderLeft * (1.0f + h * node->inverseDpiScaleMinusOne);
}

static inline float32 SCROLLBAR_THUMB_BORDER_RIGHT(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node, bool verticalScrollbar)
{
    StylesheetScrollThumbStyle* thumbStyle = SCROLLBAR_ACTIVE_THUMB_STYLE(scrollbarStyle, node, verticalScrollbar);
    float32 h = (float32)!!(thumbStyle->thumbBorderHairlineFlags & BORDER_RIGHT_HAIRLINE);
    return (float32)thumbStyle->thumbBorderRight * (1.0f + h * node->inverseDpiScaleMinusOne);
}

static inline float32 V_SCROLLBAR_THUMB_WIDTH(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node)
{
    float32 thumbWidth = (float)SCROLLBAR_ACTIVE_THUMB_STYLE(scrollbarStyle, node, true)->thumbThickness;
    float32 thumbBorderLeftRight = SCROLLBAR_THUMB_BORDER_LEFT(scrollbarStyle, node, true) + SCROLLBAR_THUMB_BORDER_RIGHT(scrollbarStyle, node, true);
    if (thumbWidth < thumbBorderLeftRight) thumbWidth = thumbBorderLeftRight;
    if (thumbWidth < 2) thumbWidth = 2;
    return thumbWidth;
}

static inline float32 H_SCROLLBAR_THUMB_HEIGHT(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node)
{
    float thumbHeight = (float)SCROLLBAR_ACTIVE_THUMB_STYLE(scrollbarStyle, node, false)->thumbThickness;
    float thumbBorderTopBottom = SCROLLBAR_THUMB_BORDER_TOP(scrollbarStyle, node, false) + SCROLLBAR_THUMB_BORDER_BOTTOM(scrollbarStyle, node, false);
    if (thumbHeight < thumbBorderTopBottom) thumbHeight = thumbBorderTopBottom;
    if (thumbHeight < 2) thumbHeight = 2;
    return thumbHeight;
}

static inline float32 V_SCROLLBAR_TRACK_WIDTH(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node)
{
    float32 thumbWidth = V_SCROLLBAR_THUMB_WIDTH(scrollbarStyle, node);
    return thumbWidth + scrollbarStyle->trackPadLeft + scrollbarStyle->trackPadRight + SCROLLBAR_TRACK_BORDER_LEFT(scrollbarStyle, node) + SCROLLBAR_TRACK_BORDER_RIGHT(scrollbarStyle, node);
}

static inline float H_SCROLLBAR_TRACK_HEIGHT(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node)
{
    float thumbHeight = H_SCROLLBAR_THUMB_HEIGHT(scrollbarStyle, node);
    return thumbHeight + scrollbarStyle->trackPadTop + scrollbarStyle->trackPadBottom + SCROLLBAR_TRACK_BORDER_TOP(scrollbarStyle, node) + SCROLLBAR_TRACK_BORDER_BOTTOM(scrollbarStyle, node);
}

// Width reserved at the right edge by the vertical scrollbar (0 if inactive)
static inline float V_SCROLLBAR_RESERVE_WIDTH(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node)
{
    bool vScrollbarActive = (node->layoutFlags & (OVERFLOW_VERTICAL_SCROLL)) && node->base.contentHeight > 0;
    return vScrollbarActive ? V_SCROLLBAR_TRACK_WIDTH(scrollbarStyle, node) : 0.0f;
}

// Height reserved at the bottom edge by the horizontal scrollbar (0 if inactive)
static inline float H_SCROLLBAR_RESERVE_HEIGHT(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node)
{
    bool hScrollbarActive = (node->layoutFlags & (OVERFLOW_HORIZONTAL_SCROLL)) && node->base.contentWidth > 0;
    return hScrollbarActive ? H_SCROLLBAR_TRACK_HEIGHT(scrollbarStyle, node) : 0.0f;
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
    StylesheetScrollThumbStyle* thumbStyle = SCROLLBAR_ACTIVE_THUMB_STYLE(scrollbarStyle, node, true);

    infoOut->thumbW = V_SCROLLBAR_THUMB_WIDTH(scrollbarStyle, node);
    if (infoOut->thumbW < 2) infoOut->thumbW = 2;

    // Compute thumb-constrained track width
    infoOut->trackW = infoOut->thumbW + (float)scrollbarStyle->trackPadLeft + (float)scrollbarStyle->trackPadRight;

    // Space taken by the horizontal scrollbar (if present) at the bottom edge
    float hScrollbarReserveHeight = 0.0f;
    if (NODE_CONTENTS_OVERFLOW_H(node) && (node->layoutFlags & (OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_SCROLL_OVERLAY))) {
        hScrollbarReserveHeight = H_SCROLLBAR_TRACK_HEIGHT(scrollbarStyle, node);
    }

    // Compute track height
    infoOut->trackH = n->height - NODE_BORDER_TOP_BOTTOM(node) - hScrollbarReserveHeight;
    float usableTrackHeight = infoOut->trackH - scrollbarStyle->trackPadTop - scrollbarStyle->trackPadBottom;

    // Compute track pos
    infoOut->trackX = n->x + n->width - NODE_BORDER_RIGHT(node) - infoOut->trackW;
    infoOut->trackY = n->y + NODE_BORDER_TOP(node);

    // Compute scroll transform values
    float scrollContentHeight = n->contentHeight;
    float scrollViewHeight = usableTrackHeight - n->padTop - n->padBottom;
    float scrollScaleFactor = scrollViewHeight / scrollContentHeight;

    // Compute thumb pos and constrained height
    infoOut->thumbH = fmaxf(scrollViewHeight / n->contentHeight * usableTrackHeight, thumbStyle->thumbMinLength);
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
    infoOut->thumbRadiusTL = thumbStyle->thumbBorderRadiusTl;
    infoOut->thumbRadiusTR = thumbStyle->thumbBorderRadiusTr;
    infoOut->thumbRadiusBL = thumbStyle->thumbBorderRadiusBl;
    infoOut->thumbRadiusBR = thumbStyle->thumbBorderRadiusBr;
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
    StylesheetScrollThumbStyle* thumbStyle = SCROLLBAR_ACTIVE_THUMB_STYLE(scrollbarStyle, node, false);

    // Thumb thickness is the cross-axis size, which is the height here
    infoOut->thumbH = H_SCROLLBAR_THUMB_HEIGHT(scrollbarStyle, node);

    // Thumb-constrained track height (thickness of the gutter)
    infoOut->trackH = infoOut->thumbH + (float)scrollbarStyle->trackPadTop + (float)scrollbarStyle->trackPadBottom;

    // Space taken by the vertical scrollbar (if present) at the right edge
    float vScrollbarReserveWidth = 0.0f;
    if (NODE_CONTENTS_OVERFLOW_V(node) && (node->layoutFlags & (OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_SCROLL_OVERLAY))) {
        vScrollbarReserveWidth = V_SCROLLBAR_TRACK_WIDTH(scrollbarStyle, node);
    }

    // Track length along the scroll axis
    infoOut->trackW = n->width - NODE_BORDER_LEFT_RIGHT(node) - vScrollbarReserveWidth;
    float usableTrackWidth = infoOut->trackW - (float)scrollbarStyle->trackPadLeft - (float)scrollbarStyle->trackPadRight;

    // Track pos (docked to the bottom edge, inside the node's border)
    infoOut->trackX = n->x + NODE_BORDER_LEFT(node);
    infoOut->trackY = n->y + n->height - NODE_BORDER_BOTTOM(node) - infoOut->trackH;

    // Scroll transform values
    float scrollViewWidth = usableTrackWidth - n->padLeft - n->padRight;

    // Thumb length and position
    infoOut->thumbW = fmaxf(scrollViewWidth / n->contentWidth * usableTrackWidth, (float)thumbStyle->thumbMinLength);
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
    infoOut->thumbRadiusTL = thumbStyle->thumbBorderRadiusTl;
    infoOut->thumbRadiusTR = thumbStyle->thumbBorderRadiusTr;
    infoOut->thumbRadiusBL = thumbStyle->thumbBorderRadiusBl;
    infoOut->thumbRadiusBR = thumbStyle->thumbBorderRadiusBr;
    float thumbLeftRadiiSum   = infoOut->thumbRadiusTL + infoOut->thumbRadiusBL;
    float thumbRightRadiiSum  = infoOut->thumbRadiusTR + infoOut->thumbRadiusBR;
    float thumbTopRadiiSum    = infoOut->thumbRadiusTL + infoOut->thumbRadiusTR;
    float thumbBottomRadiiSum = infoOut->thumbRadiusBL + infoOut->thumbRadiusBR;
    if (thumbLeftRadiiSum   > infoOut->thumbH) { float scale = infoOut->thumbH / thumbLeftRadiiSum;   infoOut->thumbRadiusTL *= scale; infoOut->thumbRadiusBL *= scale; }
    if (thumbRightRadiiSum  > infoOut->thumbH) { float scale = infoOut->thumbH / thumbRightRadiiSum;  infoOut->thumbRadiusTR *= scale; infoOut->thumbRadiusBR *= scale; }
    if (thumbTopRadiiSum    > infoOut->thumbW) { float scale = infoOut->thumbW / thumbTopRadiiSum;    infoOut->thumbRadiusTL *= scale; infoOut->thumbRadiusTR *= scale; }
    if (thumbBottomRadiiSum > infoOut->thumbW) { float scale = infoOut->thumbW / thumbBottomRadiiSum; infoOut->thumbRadiusBL *= scale; infoOut->thumbRadiusBR *= scale; }
}

float32 COMPUTE_SCROLL_X_OFFSET(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node)
{
    float viewW = node->base.width - NODE_BORDER_LEFT_RIGHT(node) - node->base.padLeft - node->base.padRight;
    float contentScrollRange = fmaxf(node->base.contentWidth + V_SCROLLBAR_RESERVE_WIDTH(scrollbarStyle, node) - viewW, 0.0f);
    return -node->base.scrollX * contentScrollRange;
}

float32 COMPUTE_SCROLL_Y_OFFSET(Stylesheet_Scrollbar_Style* scrollbarStyle, const Node* node)
{
    float viewH = node->base.height - NODE_BORDER_TOP_BOTTOM(node) - node->base.padTop - node->base.padBottom;
    float contentScrollRange = fmaxf(node->base.contentHeight + H_SCROLLBAR_RESERVE_HEIGHT(scrollbarStyle, node) - viewH, 0.0f);
    return -node->base.scrollV * contentScrollRange;
}
