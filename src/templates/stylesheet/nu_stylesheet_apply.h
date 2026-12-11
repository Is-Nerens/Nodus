#pragma once

// ---------------------------------------
// --- Macros to reduce code verbosity ---
// ---------------------------------------
#include "nu_stylesheet_structs.h"
#include "nu_stylesheet_tokens.h"
#define STYLE_APPLY_LAYOUT_FLAG(prop, layout_mask) if (propertiesToApplyFlags & (prop)) node->layoutFlags = (node->layoutFlags & ~(layout_mask)) | (item->layoutFlags & (layout_mask))
#define STYLE_SHOULD_APPLY_TO_NODE(mask) (propertiesToApplyFlags & (mask))

StylePseudoClass NODE_PSEUDO(Node* node)
{
    StylePseudoClass pseudo = PSEUDO_NONE;
    if (node == GUI.hovered_node && node != GUI.mouse_down_node && node != GUI.focused_node) pseudo = PSEUDO_HOVER;
    else if (node == GUI.mouse_down_node && node != GUI.focused_node) pseudo = PSEUDO_PRESS;
    else if (node == GUI.focused_node) pseudo = PSEUDO_FOCUS;
    return pseudo;
}

// This should be optimised (branchless)
static void Stylesheet_ApplyStyleItemToNode(StyleItem* item, Node* node)
{
    // Bitflags of properties that should apply
    uint64_t propertiesToApplyFlags = item->propertyFlags & ~node->overrideStyleFlags;

    STYLE_APPLY_LAYOUT_FLAG(PROPERTY_FLAG_LAYOUT_DIR, LAYOUT_VERTICAL);
    STYLE_APPLY_LAYOUT_FLAG(PROPERTY_FLAG_GROW, GROW_HORIZONTAL);
    STYLE_APPLY_LAYOUT_FLAG(PROPERTY_FLAG_GROW, GROW_VERTICAL);
    STYLE_APPLY_LAYOUT_FLAG(PROPERTY_FLAG_POSITION_ABSOLUTE, POSITION_ABSOLUTE);          // Absolute positioning (or not)
    STYLE_APPLY_LAYOUT_FLAG(PROPERTY_FLAG_HIDDEN, HIDDEN);                                // Hidden or not
    STYLE_APPLY_LAYOUT_FLAG(PROPERTY_FLAG_IGNORE_MOUSE, IGNORE_MOUSE);                    // Ignore mouse or not
    STYLE_APPLY_LAYOUT_FLAG(PROPERTY_FLAG_HIDE_BACKGROUND, HIDE_BACKGROUND);
    STYLE_APPLY_LAYOUT_FLAG(PROPERTY_FLAG_TEXT_OVERFLOW, TEXT_OVERFLOW_ELLIPSES);
    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_GAP)) node->base.gap = item->gap;

    // Overflow vertical (scroll / overlay / hidden / visible) — multi-bit group, apply together
    if (propertiesToApplyFlags & PROPERTY_FLAG_VERTICAL_SCROLL) {
        node->layoutFlags = (node->layoutFlags & ~(OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_SCROLL_OVERLAY | OVERFLOW_VERTICAL_HIDDEN))
                          | (item->layoutFlags & (OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_SCROLL_OVERLAY | OVERFLOW_VERTICAL_HIDDEN));
    }

    // Overflow horizontal (scroll / overlay / hidden / visible) — multi-bit group, apply together
    if (propertiesToApplyFlags & PROPERTY_FLAG_HORIZONTAL_SCROLL) {
        node->layoutFlags = (node->layoutFlags & ~(OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_SCROLL_OVERLAY | OVERFLOW_HORIZONTAL_HIDDEN))
                          | (item->layoutFlags & (OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_SCROLL_OVERLAY | OVERFLOW_HORIZONTAL_HIDDEN));
    }

    // Optimisation -> properties are usually set together (ACCELERATE THE "FALSE" CASE)
    if ((propertiesToApplyFlags & PROPERTY_FLAG_PREFERRED_WIDTH) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_PREFERRED_HEIGHT)
    ) {
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_PREFERRED_WIDTH)) node->base.preferredWidth = item->preferredWidth;
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_PREFERRED_HEIGHT)) node->base.preferredHeight = item->preferredHeight;
    }

    // Optimisation -> properties are usually set together (ACCELERATE THE "FALSE" CASE)
    if ((propertiesToApplyFlags & PROPERTY_FLAG_MIN_GROW_WIDTH) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_MAX_GROW_WIDTH) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_MIN_GROW_HEIGHT) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_MAX_GROW_HEIGHT)
    ) {
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_MIN_GROW_WIDTH)) node->base.minGrowWidth = item->minGrowWidth;
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_MAX_GROW_WIDTH)) node->base.maxGrowWidth = item->maxGrowWidth;
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_MIN_GROW_HEIGHT)) node->base.minGrowHeight = item->minGrowHeight;
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_MAX_GROW_HEIGHT)) node->base.maxGrowHeight = item->maxGrowHeight;
    }

    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_ALIGN_H)) node->horizontalAlignment = item->horizontalAlignment;
    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_ALIGN_V)) node->verticalAlignment = item->verticalAlignment;
    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_TEXT_ALIGN_H)) node->horizontalTextAlignment = item->horizontalTextAlignment;
    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_TEXT_ALIGN_V)) node->verticalTextAlignment = item->verticalTextAlignment;

    // Optimisation -> properties are usually set together (ACCELERATE THE "FALSE" CASE)
    if ((propertiesToApplyFlags & PROPERTY_FLAG_LEFT) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_RIGHT) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_TOP) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_BOTTOM)
    ) {
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_LEFT)) node->base.left = item->left;
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_RIGHT)) node->base.right = item->right;
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_TOP)) node->base.top = item->top;
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_BOTTOM)) node->base.bottom = item->bottom;
    }

    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_BACKGROUND)) {
        node->base.backgroundR = item->backgroundR;
        node->base.backgroundG = item->backgroundG;
        node->base.backgroundB = item->backgroundB;
        node->layoutFlags &= ~(HIDE_BACKGROUND * (!(node->overrideStyleFlags & PROPERTY_FLAG_HIDE_BACKGROUND) && !(item->propertyFlags & PROPERTY_FLAG_HIDE_BACKGROUND)));
    }
    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_BORDER_COLOUR)) {
        node->base.borderR = item->borderR;
        node->base.borderG = item->borderG;
        node->base.borderB = item->borderB;
    }
    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_TEXT_COLOUR) && NODE_CAN_HAVE_TEXT_CONTENT(node)) {
        node->textR = item->textR;
        node->textG = item->textG;
        node->textB = item->textB;
    }

    // Optimisation -> properties are usually set together (ACCELERATE THE "FALSE" CASE)
    if ((propertiesToApplyFlags & PROPERTY_FLAG_BORDER_TOP) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_BORDER_BOTTOM) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_BORDER_LEFT) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_BORDER_RIGHT)
    ) {
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_BORDER_TOP)) {
            node->base.borderTop = item->borderTop;
            node->base.borderHairlineFlags = (node->base.borderHairlineFlags & ~BORDER_TOP_HAIRLINE) | (item->borderHairlineFlags & BORDER_TOP_HAIRLINE);
        }
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_BORDER_BOTTOM)) {
            node->base.borderBottom = item->borderBottom;
            node->base.borderHairlineFlags = (node->base.borderHairlineFlags & ~BORDER_BOTTOM_HAIRLINE) | (item->borderHairlineFlags & BORDER_BOTTOM_HAIRLINE);
        }
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_BORDER_LEFT)) {
            node->base.borderLeft = item->borderLeft;
            node->base.borderHairlineFlags = (node->base.borderHairlineFlags & ~BORDER_LEFT_HAIRLINE) | (item->borderHairlineFlags & BORDER_LEFT_HAIRLINE);
        }
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_BORDER_RIGHT)) {
            node->base.borderRight = item->borderRight;
            node->base.borderHairlineFlags = (node->base.borderHairlineFlags & ~BORDER_RIGHT_HAIRLINE) | (item->borderHairlineFlags & BORDER_RIGHT_HAIRLINE);
        }
    }

    // Optimisation -> properties are usually set together (ACCELERATE THE "FALSE" CASE)
    if ((propertiesToApplyFlags & PROPERTY_FLAG_BORDER_RADIUS_TL) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_BORDER_RADIUS_TR) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_BORDER_RADIUS_BL) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_BORDER_RADIUS_BR)
    ) {
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_BORDER_RADIUS_TL)) node->base.borderRadiusTl = item->borderRadiusTl;
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_BORDER_RADIUS_TR)) node->base.borderRadiusTr = item->borderRadiusTr;
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_BORDER_RADIUS_BL)) node->base.borderRadiusBl = item->borderRadiusBl;
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_BORDER_RADIUS_BR)) node->base.borderRadiusBr = item->borderRadiusBr;
    }

    // Optimisation -> properties are usually set together (ACCELERATE THE "FALSE" CASE)
    if ((propertiesToApplyFlags & PROPERTY_FLAG_PAD_TOP) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_PAD_BOTTOM) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_PAD_LEFT) ||
        (propertiesToApplyFlags & PROPERTY_FLAG_PAD_RIGHT)
    ) {
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_PAD_TOP)) node->base.padTop = item->padTop;
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_PAD_BOTTOM)) node->base.padBottom = item->padBottom;
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_PAD_LEFT)) node->base.padLeft = item->padLeft;
        if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_PAD_RIGHT)) node->base.padRight = item->padRight;
    }

    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_BOX_SHADOW)) {
        if ((item->layoutFlags & BOX_SHADOW)) {
            node->base.boxShadowOffsetX = item->boxShadowOffsetX;
            node->base.boxShadowOffsetY = item->boxShadowOffsetY;
            node->base.boxShadowBlur = item->boxShadowBlur;
            node->base.boxShadowSpread = item->boxShadowSpread;
            node->base.boxShadowR = item->boxShadowR;
            node->base.boxShadowG = item->boxShadowG;
            node->base.boxShadowB = item->boxShadowB;
            node->base.boxShadowA = item->boxShadowA;
        }
        node->layoutFlags = (node->layoutFlags & ~BOX_SHADOW) | (item->layoutFlags & BOX_SHADOW);
    }

    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_IMAGE) && node->type == NU_TYPE_IMAGE) {
        node->special.image.imageHandle = item->imageHandle;
    }
    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_IMAGE_WIDTH_DIM) && node->type == NU_TYPE_IMAGE) {
        node->special.image.widthDimType = item->imageWidthDimType;
    }
    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_IMAGE_HEIGHT_DIM) && node->type == NU_TYPE_IMAGE) {
        node->special.image.heightDimType = item->imageHeightDimType;
    }
    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_AUTHORED_SCALE) && node->type == NU_TYPE_IMAGE) {
        node->special.image.inverseAuthoredScale = item->imageInverseAuthoredScale;
    }
    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_IMAGE_FILTER) && node->type == NU_TYPE_IMAGE) {
        node->special.image.filter = item->imageFilter;
    }
    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_IMAGE_REPEAT) && node->type == NU_TYPE_IMAGE) {
        node->special.image.repeat = item->imageRepeat;
    }
    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_INPUT_TYPE) && node->type == NU_TYPE_INPUT) {
        TextInput* textInput = Container_Get(&GUI.textInputs, node->special.input.textInputHandle);
        textInput->type = item->inputType;
    }
    if (STYLE_SHOULD_APPLY_TO_NODE(PROPERTY_FLAG_FONT)) {
        node->fontIdx = item->fontIdx;
    }
}

static void Stylesheet_ApplyStyleItemAttributeToNode(StyleItem* item, Node* node, uint64 propertyFlag)
{
    // If item does not have the property -> return
    if (!(item->propertyFlags & propertyFlag)) return;

    switch(propertyFlag) {
        case PROPERTY_FLAG_LAYOUT_DIR:
            node->layoutFlags = (node->layoutFlags & ~LAYOUT_VERTICAL) | (item->layoutFlags & LAYOUT_VERTICAL);
            break;

        case PROPERTY_FLAG_GROW:
            node->layoutFlags = (node->layoutFlags & ~(GROW_HORIZONTAL | GROW_VERTICAL)) | (item->layoutFlags & (GROW_HORIZONTAL | GROW_VERTICAL));
            break;

        case PROPERTY_FLAG_VERTICAL_SCROLL:
            node->layoutFlags = (node->layoutFlags & ~(OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_SCROLL_OVERLAY | OVERFLOW_VERTICAL_HIDDEN)) | (item->layoutFlags & (OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_SCROLL_OVERLAY | OVERFLOW_VERTICAL_HIDDEN));
            break;

        case PROPERTY_FLAG_HORIZONTAL_SCROLL:
            node->layoutFlags = (node->layoutFlags & ~(OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_SCROLL_OVERLAY | OVERFLOW_HORIZONTAL_HIDDEN)) | (item->layoutFlags & (OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_SCROLL_OVERLAY | OVERFLOW_HORIZONTAL_HIDDEN));
            break;

        case PROPERTY_FLAG_POSITION_ABSOLUTE:
            node->layoutFlags = (node->layoutFlags & ~POSITION_ABSOLUTE) | (item->layoutFlags & POSITION_ABSOLUTE);
            break;

        case PROPERTY_FLAG_HIDDEN:
            node->layoutFlags = (node->layoutFlags & ~HIDDEN) | (item->layoutFlags & HIDDEN);
            break;

        case PROPERTY_FLAG_IGNORE_MOUSE:
            node->layoutFlags = (node->layoutFlags & ~IGNORE_MOUSE) | (item->layoutFlags & IGNORE_MOUSE);
            break;

        case PROPERTY_FLAG_HIDE_BACKGROUND:
            node->layoutFlags = (node->layoutFlags & ~HIDE_BACKGROUND) | (item->layoutFlags & HIDE_BACKGROUND);
            break;
        case PROPERTY_FLAG_GAP:
            node->base.gap = item->gap;
            break;
        case PROPERTY_FLAG_PREFERRED_WIDTH:
            node->base.preferredWidth = item->preferredWidth;
            break;
        case PROPERTY_FLAG_MIN_GROW_WIDTH:
            node->base.minGrowWidth = item->minGrowWidth;
            break;
        case PROPERTY_FLAG_MAX_GROW_WIDTH:
            node->base.maxGrowWidth = item->maxGrowWidth;
            break;
        case PROPERTY_FLAG_PREFERRED_HEIGHT:
            node->base.preferredHeight = item->preferredHeight;
            break;
        case PROPERTY_FLAG_MIN_GROW_HEIGHT:
            node->base.minGrowHeight = item->minGrowHeight;
            break;
        case PROPERTY_FLAG_MAX_GROW_HEIGHT:
            node->base.maxGrowHeight = item->maxGrowHeight;
            break;
        case PROPERTY_FLAG_ALIGN_H:
            node->horizontalAlignment = item->horizontalAlignment;
            break;
        case PROPERTY_FLAG_ALIGN_V:
            node->verticalAlignment = item->verticalAlignment;
            break;
        case PROPERTY_FLAG_TEXT_ALIGN_H:
            node->horizontalTextAlignment = item->horizontalTextAlignment;
            break;
        case PROPERTY_FLAG_TEXT_ALIGN_V:
            node->verticalTextAlignment = item->verticalTextAlignment;
            break;
        case PROPERTY_FLAG_LEFT:
            node->base.left = item->left;
            break;
        case PROPERTY_FLAG_RIGHT:
            node->base.right = item->right;
            break;
        case PROPERTY_FLAG_TOP:
            node->base.top = item->top;
            break;
        case PROPERTY_FLAG_BOTTOM:
            node->base.bottom = item->bottom;
            break;
        case PROPERTY_FLAG_BACKGROUND:
            node->base.backgroundR = item->backgroundR;
            node->base.backgroundG = item->backgroundG;
            node->base.backgroundB = item->backgroundB;
            node->layoutFlags &= ~(HIDE_BACKGROUND * (!(node->overrideStyleFlags & PROPERTY_FLAG_HIDE_BACKGROUND) && !(item->propertyFlags & PROPERTY_FLAG_HIDE_BACKGROUND)));
            break;
        case PROPERTY_FLAG_BORDER_COLOUR:
            node->base.borderR = item->borderR;
            node->base.borderG = item->borderG;
            node->base.borderB = item->borderB;
            break;
        case PROPERTY_FLAG_TEXT_COLOUR:
            if (NODE_CAN_HAVE_TEXT_CONTENT(node)) {
                node->textR = item->textR;
                node->textG = item->textG;
                node->textB = item->textB;
            }
            break;
        case PROPERTY_FLAG_BORDER_TOP:
            node->base.borderTop = item->borderTop;
            node->base.borderHairlineFlags = (node->base.borderHairlineFlags & ~BORDER_TOP_HAIRLINE) | (item->borderHairlineFlags & BORDER_TOP_HAIRLINE);
            break;

        case PROPERTY_FLAG_BORDER_BOTTOM:
            node->base.borderBottom = item->borderBottom;
            node->base.borderHairlineFlags = (node->base.borderHairlineFlags & ~BORDER_BOTTOM_HAIRLINE) | (item->borderHairlineFlags & BORDER_BOTTOM_HAIRLINE);
            break;
        case PROPERTY_FLAG_BORDER_LEFT:
            node->base.borderLeft = item->borderLeft;
            node->base.borderHairlineFlags = (node->base.borderHairlineFlags & ~BORDER_LEFT_HAIRLINE) | (item->borderHairlineFlags & BORDER_LEFT_HAIRLINE);
            break;
        case PROPERTY_FLAG_BORDER_RIGHT:
            node->base.borderRight = item->borderRight;
            node->base.borderHairlineFlags = (node->base.borderHairlineFlags & ~BORDER_RIGHT_HAIRLINE) | (item->borderHairlineFlags & BORDER_RIGHT_HAIRLINE);
            break;
        case PROPERTY_FLAG_BORDER_RADIUS_TL:
            node->base.borderRadiusTl = item->borderRadiusTl;
            break;
        case PROPERTY_FLAG_BORDER_RADIUS_TR:
            node->base.borderRadiusTr = item->borderRadiusTr;
            break;
        case PROPERTY_FLAG_BORDER_RADIUS_BL:
            node->base.borderRadiusBl = item->borderRadiusBl;
            break;
        case PROPERTY_FLAG_BORDER_RADIUS_BR:
            node->base.borderRadiusBr = item->borderRadiusBr;
            break;
        case PROPERTY_FLAG_PAD_TOP:
            node->base.padTop = item->padTop;
            break;
        case PROPERTY_FLAG_PAD_BOTTOM:
            node->base.padBottom = item->padBottom;
            break;
        case PROPERTY_FLAG_PAD_LEFT:
            node->base.padLeft = item->padLeft;
            break;
        case PROPERTY_FLAG_PAD_RIGHT:
            node->base.padRight = item->padRight;
            break;
        case PROPERTY_FLAG_BOX_SHADOW:
            if (item->layoutFlags & BOX_SHADOW) {
                node->base.boxShadowOffsetX = item->boxShadowOffsetX;
                node->base.boxShadowOffsetY = item->boxShadowOffsetY;
                node->base.boxShadowBlur = item->boxShadowBlur;
                node->base.boxShadowSpread = item->boxShadowSpread;
                node->base.boxShadowR = item->boxShadowR;
                node->base.boxShadowG = item->boxShadowG;
                node->base.boxShadowB = item->boxShadowB;
                node->base.boxShadowA = item->boxShadowA;
            }
            node->layoutFlags = (node->layoutFlags & ~BOX_SHADOW) | (item->layoutFlags & BOX_SHADOW);
            break;
        case PROPERTY_FLAG_IMAGE:
            if (node->type == NU_TYPE_IMAGE) node->special.image.imageHandle = item->imageHandle;
            break;
        case PROPERTY_FLAG_IMAGE_WIDTH_DIM:
            if (node->type == NU_TYPE_IMAGE) node->special.image.widthDimType = item->imageWidthDimType;
            break;
        case PROPERTY_FLAG_IMAGE_HEIGHT_DIM:
            if (node->type == NU_TYPE_IMAGE) node->special.image.heightDimType = item->imageHeightDimType;
            break;
        case PROPERTY_FLAG_AUTHORED_SCALE:
            if (node->type == NU_TYPE_IMAGE) node->special.image.inverseAuthoredScale = item->imageInverseAuthoredScale;
            break;
        case PROPERTY_FLAG_IMAGE_FILTER:
            if (node->type == NU_TYPE_IMAGE) node->special.image.filter = item->imageFilter;
            break;
        case PROPERTY_FLAG_IMAGE_REPEAT:
            if (node->type == NU_TYPE_IMAGE) node->special.image.repeat = item->imageRepeat;
            break;
        case PROPERTY_FLAG_INPUT_TYPE:
            if (node->type == NU_TYPE_INPUT) {
                TextInput* textInput = Container_Get(&GUI.textInputs, node->special.input.textInputHandle);
                textInput->type = item->inputType;
            }
            break;
        case PROPERTY_FLAG_FONT:
            node->fontIdx = item->fontIdx;
            break;
    }
}

void Stylesheet_ApplyStyleToNode(Stylesheet* ss, Node* node, StylePseudoClass pseudo)
{
    // Get containing screen width
    Window* win = DisplayManager_GetNodeWindow(&GUI.displayManager, node);
    int displayWidthPx = win->displayWidthPx;
    float dpiScale = win->renderScale;

    uint8 initialFontIdx = node->fontIdx;

    // Get the style items
    StyleItem* defaultItem = Array_Get(&ss->items, 0);
    StyleItem* tagItem = NULL;
    StyleItem* classItem = NULL;
    StyleItem* tagPseudoItem = NULL;
    StyleItem* classPseudoItem = NULL;

    // Get tag style items
    int tagItemIndex = Stylesheet_TagStyleItemIndex(node->type, PSEUDO_NONE);
    tagItem = Array_Get(&ss->items, tagItemIndex);
    if (pseudo != PSEUDO_NONE) {
        int itemIndex = Stylesheet_TagStyleItemIndex(node->type, pseudo);
        tagPseudoItem = Array_Get(&ss->items, itemIndex);
    }

    // Get class style items
    if (node->classStyleIndex != -1) {
        classItem = Array_Get(&ss->items, node->classStyleIndex);
        int classPseudoIndex = -1;
        switch (pseudo) {
            case PSEUDO_HOVER: classPseudoIndex = classItem->hoverPseudoItemIndex; break;
            case PSEUDO_PRESS: classPseudoIndex = classItem->pressPseudoItemIndex; break;
            case PSEUDO_FOCUS: classPseudoIndex = classItem->focusPseudoItemIndex; break;
            default: break;
        }
        if (classPseudoIndex != -1) classPseudoItem = Array_Get(&ss->items, classPseudoIndex);
    }

    // Apply style items in order
    Stylesheet_ApplyStyleItemToNode(defaultItem, node);
    if (tagItem) Stylesheet_ApplyStyleItemToNode(tagItem, node);
    if (classItem) Stylesheet_ApplyStyleItemToNode(classItem, node);
    if (tagPseudoItem) Stylesheet_ApplyStyleItemToNode(tagPseudoItem, node);
    if (classPseudoItem) Stylesheet_ApplyStyleItemToNode(classPseudoItem, node);

    // Ensure node font exists and is created
    if (NODE_CAN_HAVE_TEXT_CONTENT(node))
    {
        Font* font = Array_Get(&ss->fonts, node->fontIdx);

        // If the font is uncreated -> add a job with the window's dpiScale
        if (!font->queuedOrCreated) {
            Stylesheet_FontLoadJob* fontJob = Array_PushEmpty(&ss->fontJobs);
            fontJob->dpiScale = dpiScale;
            fontJob->fontIdx = node->fontIdx;
            fontJob->stylesheet = ss;
            font->dpiScale = dpiScale;
            font->queuedOrCreated = true;
        }
        // Font is created but has the wrong dpiScale -> find or create a variation
        else if (font->dpiScale != dpiScale) {
            uint8 baseFontIdx = node->fontIdx;
            int fontIdx = font->nextDpiVariationFontIdx;

            // Search for correct variation
            while (fontIdx != -1) {
                font = Array_Get(&ss->fonts, fontIdx);
                if (font->dpiScale == dpiScale) break;
                fontIdx = font->nextDpiVariationFontIdx;
            }

            // No matching variation found -> create one
            if (fontIdx == -1) {
                Font* baseFont = Array_Get(&ss->fonts, baseFontIdx);
                Font* newFont = Array_PushEmpty(&ss->fonts);
                uint8 newFontIndex = Array_Length(&ss->fonts) - 1;
                Font_Init(newFont, StringCstr(baseFont->filepath), baseFont->height, baseFont->fontWeight);
                newFont->dpiScale = dpiScale;
                newFont->nextDpiVariationFontIdx = -1;
                newFont->queuedOrCreated = true;

                // Reacquire due to potential realloc
                baseFont = Array_Get(&ss->fonts, baseFontIdx);

                // Add to base font chain
                Font* lastFont = baseFont;
                while (lastFont->nextDpiVariationFontIdx != -1) {
                    lastFont = Array_Get(&ss->fonts, lastFont->nextDpiVariationFontIdx);
                }
                lastFont->nextDpiVariationFontIdx = newFontIndex;

                // Add job
                Stylesheet_FontLoadJob* fontJob = Array_PushEmpty(&ss->fontJobs);
                fontJob->dpiScale = dpiScale;
                fontJob->fontIdx = newFontIndex;
                fontJob->stylesheet = ss;

                // Point node to new font
                node->fontIdx = newFontIndex;
            }
            // Point node to existing variation
            else {
                node->fontIdx = fontIdx;
            }
        }
    }
}

void Stylesheet_ApplyStyleAttributeToNode(Stylesheet* ss, Node* node, StylePseudoClass pseudo, uint64 propertyFlag)
{
    // Get the style items
    StyleItem* defaultItem = Array_Get(&ss->items, 0);
    StyleItem* tagItem = NULL;
    StyleItem* classItem = NULL;
    StyleItem* tagPseudoItem = NULL;
    StyleItem* classPseudoItem = NULL;

    // Get tag style items
    int tagItemIndex = Stylesheet_TagStyleItemIndex(node->type, PSEUDO_NONE);
    tagItem = Array_Get(&ss->items, tagItemIndex);
    if (pseudo != PSEUDO_NONE) {
        int itemIndex = Stylesheet_TagStyleItemIndex(node->type, pseudo);
        tagPseudoItem = Array_Get(&ss->items, itemIndex);
    }

    // Get class style items
    if (node->classStyleIndex != -1) {
        classItem = Array_Get(&ss->items, node->classStyleIndex);
        int classPseudoIndex = -1;
        switch (pseudo) {
            case PSEUDO_HOVER: classPseudoIndex = classItem->hoverPseudoItemIndex; break;
            case PSEUDO_PRESS: classPseudoIndex = classItem->pressPseudoItemIndex; break;
            case PSEUDO_FOCUS: classPseudoIndex = classItem->focusPseudoItemIndex; break;
            default: break;
        }
        if (classPseudoIndex != -1) classPseudoItem = Array_Get(&ss->items, classPseudoIndex);
    }

    // Apply style item attibutes in order
    Stylesheet_ApplyStyleItemAttributeToNode(defaultItem, node, propertyFlag);
    if (tagItem) Stylesheet_ApplyStyleItemAttributeToNode(tagItem, node, propertyFlag);
    if (classItem) Stylesheet_ApplyStyleItemAttributeToNode(classItem, node, propertyFlag);
    if (tagPseudoItem) Stylesheet_ApplyStyleItemAttributeToNode(tagPseudoItem, node, propertyFlag);
    if (classPseudoItem) Stylesheet_ApplyStyleItemAttributeToNode(classPseudoItem, node, propertyFlag);

}

int Stylesheet_FontLoaderThread(void* data)
{
    Stylesheet_FontLoadJob* job = (Stylesheet_FontLoadJob*)data;
    Font* font = Array_Get(&job->stylesheet->fonts, job->fontIdx);
    Font_Create(font, job->dpiScale, false);
    return 0;
}

int Stylesheet_CreateUncreatedFonts(Stylesheet* ss)
{
    // Load fonts in parallel
    for (uint32 i=0; i<Array_Length(&ss->fontJobs); i++) {
        Stylesheet_FontLoadJob* job = Array_Get(&ss->fontJobs, i);
        if (!ThreadPool_Submit(&GUI.threadPool, Stylesheet_FontLoaderThread, job)) return 0;
    }
    ThreadPool_Wait(&GUI.threadPool);

    // Clear font jobs array
    Array_Clear(&ss->fontJobs);

    // No fonts loaded -> default load embedded font
    if (Array_Length(&ss->fonts) == 0) {
        Font* font = Array_PushEmpty(&ss->fonts); // FontID will be 0
        if (Font_CreateDefault(font, 14, 400, 1.0f, false)) {
            return 1;
        }
    }

    // Success
    return 1;
}

int NU_Internal_Apply_Stylesheet(Stylesheet* stylesheet, Node* root)
{
    // Traverse tree using DFS and apply styles
    BreadthFirstSearch_Reset(&GUI.bfs, root);
    Node* node;
    while (BreadthFirstSearch_Next(&GUI.bfs, &node)) {
        Stylesheet_ApplyStyleToNode(stylesheet, node, PSEUDO_NONE);
    }

    // Create uncreated fonts
    Stylesheet_CreateUncreatedFonts(stylesheet);
    return 1; // success
}









// ------------------------------------------------
// --- Parellelised Stylesheet Apply (NOT USED) ---
// ------------------------------------------------
// struct StylesheetPartitionApplyJob {
//     Stylesheet* ss;
//     Node* node;
// };

// static void ApplyStylesDFS(Stylesheet* stylesheet, Node* node)
// {
//     Stylesheet_ApplyStyleToNode(stylesheet, node, PSEUDO_NONE);
//     Node* child = node->firstChild;
//     while (child) {
//         Node* next = child->nextSibling;
//         if (child->isPartitionRoot) { child = next; continue; } // Subtree belongs to another partition
//         ApplyStylesDFS(stylesheet, child);
//         child = next;
//     }
// }

// static int Stylesheet_ApplyToPartition(void* args) {
//     struct StylesheetPartitionApplyJob* data = args;
//     ApplyStylesDFS(data->ss, data->node);
//     return 1;
// }

// int NU_Internal_Apply_Stylesheet_Parallel(Stylesheet* stylesheet, ThreadPool* threadpool)
// {
//     TreePartitioner part;
//     TreePartitioner_Partition(&part, GUI.tree.root, TREE_PARTITION_MAX);
//     struct StylesheetPartitionApplyJob jobs[TREE_PARTITION_MAX];
//     int jobCount = 0;
//     Node* node;
//     while ((node = TreePartitioner_GetNextPartition(&part, TREE_PARTITION_TRAVERSE_DIRECTION_NONE)) != NULL) {
//         jobs[jobCount].ss = stylesheet;
//         jobs[jobCount].node = node;
//         ThreadPool_Submit(threadpool, Stylesheet_ApplyToPartition, &jobs[jobCount]);
//         jobCount++;
//     }
//     ThreadPool_Wait(threadpool);

//     // Create fonts as needed
//     Stylesheet_CreateUncreatedFonts(stylesheet);

//     return 1;
// }
