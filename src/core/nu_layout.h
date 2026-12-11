#pragma once

#include "nu_scrollbar_calculations.h"

static inline void ApplyGrowMinMaxWidth(Node* node)
{
    if (node->base.width < node->base.minGrowWidth) node->base.width = node->base.minGrowWidth;
    else if (node->base.width > node->base.maxGrowWidth) node->base.width = node->base.maxGrowWidth;
}

static inline void ApplyGrowMinMaxHeight(Node* node)
{
    if (node->base.height < node->base.minGrowHeight) node->base.height = node->base.minGrowHeight;
    else if (node->base.height > node->base.maxGrowHeight) node->base.height = node->base.maxGrowHeight;
}

// 0.0f if the node grows horizontally
static inline float32 NODE_EFFECTIVE_PREFERRED_WIDTH(Node* node)
{
    if (node->layoutFlags & GROW_HORIZONTAL) return 0;
    return node->base.preferredWidth;
}

// 0.0f if the node grows vertically
static inline float32 NODE_EFFECTIVE_PREFERRED_HEIGHT(Node* node)
{
    if (node->layoutFlags & GROW_VERTICAL) return 0;
    return node->base.preferredHeight;
}


static void NU_InitDpiScales()
{
    BreadthFirstSearch* bfs = &GUI.bfs;
    BreadthFirstSearch_Reset(bfs, GUI.tree.root);

    Node* node;
    while (BreadthFirstSearch_Next(bfs, &node)) {
        if (node->type == NU_TYPE_WINDOW) {
            Window* window = DisplayManager_GetNodeWindow(&GUI.displayManager, node);
            node->inverseDpiScaleMinusOne = (1.0f / window->renderScale) - 1.0f;
        }
        else {
            node->inverseDpiScaleMinusOne = node->parent->inverseDpiScaleMinusOne;
        }
    }
}

static void NU_ResetAndComputeFitSizes(BreadthFirstSearch* bfs)
{
    Node* node;
    while (BreadthFirstSearch_Next(bfs, &node)) {

        // Reset state
        node->stateFlags = 0;
        node->clipIndex = -1;

        // Set node hidden (if explicitly hidden OR inherent hiddeness from parent unless node is a window)
        if (node->layoutFlags & HIDDEN || (node->type != NU_TYPE_WINDOW && node->parent && NodeStateHidden(node->parent))) {
            node->stateFlags |= STATE_FLAG_HIDDEN; // Don't affect layout or draw node
            continue;
        }

        // Set / inherit absolute positioning
        if (node->layoutFlags & POSITION_ABSOLUTE || (node->parent && NodeStatePosAbsolute(node->parent))) {
            node->stateFlags |= STATE_FLAG_POS_ABSOLUTE;
        }

        // Compute border + pad width / height
        float borderPadWidth = NODE_BORDER_PAD_WIDTH(node);
        float borderPadHeight = NODE_BORDER_PAD_HEIGHT(node);

        // Ensure grow min max constraints are logical
        // Ensure: min grow size > borderAndPad
        // Ensure: max grow size > min grow size
        if (node->layoutFlags & GROW_HORIZONTAL) {
            node->base.minGrowWidth = max(node->base.minGrowWidth, borderPadWidth);
            node->base.maxGrowWidth = max(node->base.minGrowWidth, node->base.maxGrowWidth);
        }
        if (node->layoutFlags & GROW_VERTICAL) {
            node->base.minGrowHeight = max(node->base.minGrowHeight, borderPadHeight);
            node->base.maxGrowHeight = max(node->base.minGrowHeight, node->base.maxGrowHeight);
        }

        // Reset position and content size
        node->base.x = 0.0f;
        node->base.y = 0.0f;
        node->base.width = 0.0f;
        node->base.height = 0.0f;
        node->base.contentWidth = 0.0f;
        node->base.contentHeight = 0.0f;

        if (node->type == NU_TYPE_WINDOW) {
            int winWidth, winHeight;
            Window* window = DisplayManager_GetNodeWindow(&GUI.displayManager, node);
            SDL_Window* sdlWin = window->sdlWin;
            SDL_GetWindowSize(sdlWin, &winWidth, &winHeight);
            node->base.width = winWidth;
            node->base.height = winHeight;
            node->base.minGrowWidth = winWidth;
            node->base.maxGrowWidth = winWidth;
            node->base.preferredWidth = winWidth;
            node->base.minGrowHeight = winHeight;
            node->base.maxGrowHeight = winHeight;
            node->base.preferredHeight = winHeight;
            node->inverseDpiScaleMinusOne = (1.0f / window->renderScale) - 1.0f;
        }
        else {
            // Inherit inverseDpiScale from parent
            node->inverseDpiScaleMinusOne = node->parent->inverseDpiScaleMinusOne;

            if (node->type == NU_TYPE_IMAGE)
            {
                // Get image dimensions
                uint16 wPx, hPx;
                ImageResourceManager_GetImageSize(&GUI.imageResourceManager, node->special.image.imageHandle, &wPx, &hPx);
                const float wPxFl = (float)wPx;
                const float hPxFl = (float)hPx;
                const float aspect = (hPxFl > 0.0f) ? (wPxFl / hPxFl) : 1.0f;

                const bool wIntrinsicPixels   = (node->special.image.widthDimType  == IMAGE_DIM_INTRINSIC_PIXELS);
                const bool hIntrinsicPixels   = (node->special.image.heightDimType == IMAGE_DIM_INTRINSIC_PIXELS);
                const bool wIntrinsicAuthored = (node->special.image.widthDimType  == IMAGE_DIM_INTRINSIC_AUTHORED);
                const bool hIntrinsicAuthored = (node->special.image.heightDimType == IMAGE_DIM_INTRINSIC_AUTHORED);
                const bool wAspect            = (node->special.image.widthDimType  == IMAGE_DIM_ASPECT);
                const bool hAspect            = (node->special.image.heightDimType == IMAGE_DIM_ASPECT);

                const float invAuthoredScale = node->special.image.inverseAuthoredScale; // 1.0f / authoredScale, authoredScale >= 1.0f
                const float invDisplayScale  = node->inverseDpiScaleMinusOne + 1.0f;     // 1.0f / displayScale

                // Compute logical units accounting for dpi scale and image dim settings
                float wLogical = 0.0f;
                float hLogical = 0.0f;
                if (wIntrinsicAuthored) wLogical = wPxFl * invAuthoredScale;
                else wLogical = wPxFl * invDisplayScale;
                if (hIntrinsicAuthored) hLogical = hPxFl * invAuthoredScale;
                else hLogical = hPxFl * invDisplayScale;

                float contentW = 0.0f;
                float contentH = 0.0f;

                // Both aspect? -> render both intrinsic
                if (wAspect && hAspect) {
                    contentW = wLogical;
                    contentH = hLogical;
                }
                else {
                    // Intrinsic axes come straight from the image.
                    if (wIntrinsicPixels || wIntrinsicAuthored) contentW = wLogical;
                    if (hIntrinsicPixels || hIntrinsicAuthored) contentH = hLogical;

                    // Derive aspect width / height from other (non-aspect) dimension
                    if (wAspect) {
                        const bool hHasIntrinsic = hIntrinsicPixels || hIntrinsicAuthored;
                        float innerHeight = hHasIntrinsic ? hLogical : (NODE_EFFECTIVE_PREFERRED_HEIGHT(node) - borderPadHeight);
                        contentW = innerHeight * aspect;
                    }
                    if (hAspect) {
                        const bool wHasIntrinsic = wIntrinsicPixels || wIntrinsicAuthored;
                        float innerWidth = wHasIntrinsic ? wLogical : (NODE_EFFECTIVE_PREFERRED_WIDTH(node) - borderPadWidth);
                        contentH = innerWidth / aspect;
                    }
                }
                node->base.contentWidth  = contentW;
                node->base.contentHeight = contentH;
            }
            else if (NODE_HAS_TEXT_CONTENT(node)) {
                Font* font = Stylesheet_Get_Font(&GUI.stylesheet, node->fontIdx);

                // Must ellipses truncate
                if ((node->layoutFlags & TEXT_OVERFLOW_ELLIPSES)) {
                    node->base.contentWidth = font->ellipsesWidth;
                    node->base.width = max(NODE_EFFECTIVE_PREFERRED_WIDTH(node), font->ellipsesWidth + borderPadWidth);
                    node->base.minGrowWidth = node->base.width;
                }
                // If text will grow horizontally
                // The fit size width must derrive from min wrap width
                else if ((node->layoutFlags & GROW_HORIZONTAL)) {
                    float32 minWrapWidth = Text_MinWrapWidth(font, node->special.text.textContent);
                    node->base.contentWidth = minWrapWidth;
                    node->base.minGrowWidth = max(node->base.minGrowWidth, minWrapWidth + borderPadWidth); // Min grow width cannot be < text min wrap width
                }
                // Set content width to unwrapped text width
                // Set width to
                else {
                    float unwrappedTextWidth = Text_CalculateUnwrappedWidth(font, node->special.text.textContent);
                    node->base.contentWidth = unwrappedTextWidth;
                    node->base.width = NODE_EFFECTIVE_PREFERRED_WIDTH(node);
                }
            }
            else if (node->type == NU_TYPE_INPUT) {
                Font* font = Stylesheet_Get_Font(&GUI.stylesheet, node->fontIdx);
                node->base.contentHeight = Font_LogicalLineHeight(font);
            }
            else {
                // Preferred size
                node->base.width = NODE_EFFECTIVE_PREFERRED_WIDTH(node);
                node->base.height = NODE_EFFECTIVE_PREFERRED_HEIGHT(node);
            }
        }

        // Always constrain min dimensions to this
        node->base.width = max(node->base.width, node->base.contentWidth + borderPadWidth + V_SCROLLBAR_RESERVE_WIDTH(&GUI.stylesheet.scrollbarStyle, node));
        node->base.height = max(node->base.height, node->base.contentHeight + borderPadHeight + H_SCROLLBAR_RESERVE_HEIGHT(&GUI.stylesheet.scrollbarStyle, node));
    }
}

static void NU_PropagateChildWidthsToParents(ReverseBreadthFirstSearch* rbfs)
{
    Node* node;
    while (ReverseBreadthFirstSearch_Next(rbfs, &node)) {
        if (NodeStateHidden(node)) continue;

        int is_layout_horizontal = !(node->layoutFlags & LAYOUT_VERTICAL);

        // Calculate content width from children's widths
        int visibleChildren = 0;
        Node* child = node->firstChild;
        while(child)
        {
            // Update content width to account for child width
            if (!NodeStateHidden(child) && child->type != NU_TYPE_WINDOW && !(child->layoutFlags & POSITION_ABSOLUTE)) {

                // Horizontal layout -> content width = sum(child widths)
                if (is_layout_horizontal) node->base.contentWidth += child->base.width;

                // Vertical layout -> content width = width of widest child
                else  {
                    node->base.contentWidth = MAX(node->base.contentWidth, child->base.width);
                }
                visibleChildren++;
            }

            child = child->nextSibling; // Move to next child
        }

        // Horizontal layout with children -> add child gap to content width
        if (is_layout_horizontal && visibleChildren > 0) node->base.contentWidth += (visibleChildren - 1) * node->base.gap;


        // Recalculate width to account for content width
        if (node->type != NU_TYPE_WINDOW && node->base.preferredWidth == 0) {
            node->base.width = node->base.contentWidth + NODE_BORDER_PAD_WIDTH(node) + V_SCROLLBAR_RESERVE_WIDTH(&GUI.stylesheet.scrollbarStyle, node);
        }
    }
}

static void NU_PropagateChildHeightsToParents(ReverseBreadthFirstSearch* rbfs)
{
    Node* node;
    while (ReverseBreadthFirstSearch_Next(rbfs, &node)) {
        if (NodeStateHidden(node)) continue;

        int is_layout_horizontal = !(node->layoutFlags & LAYOUT_VERTICAL);

        // Calculate content height from children's heights
        int visibleChildren = 0;
        Node* child = node->firstChild;
        while(child) {

            if (!NodeStateHidden(child) && child->type != NU_TYPE_WINDOW && !(child->layoutFlags & POSITION_ABSOLUTE)) {

                // Horizontal layout -> content hwight = height of tallest child
                if (is_layout_horizontal) node->base.contentHeight = MAX(node->base.contentHeight, child->base.height);

                // Vertical layout -> content height = sum(child heights)
                else node->base.contentHeight += child->base.height;
                visibleChildren++;
            }

            // Move to next child
            child = child->nextSibling;
        }

        // Vertical layout with children -> add child gap to content height
        if (!is_layout_horizontal && visibleChildren > 0) node->base.contentHeight += (visibleChildren - 1) * node->base.gap;

        // Recalculate height to account for content height
        if (node->type != NU_TYPE_WINDOW && node->base.preferredHeight == 0) {
            node->base.height = node->base.contentHeight + NODE_BORDER_PAD_HEIGHT(node) + H_SCROLLBAR_RESERVE_HEIGHT(&GUI.stylesheet.scrollbarStyle, node);
        }
    }
}

static void NU_GrowChildWidths(Node* node)
{
    float remainingWidth = node->base.width - NODE_BORDER_PAD_WIDTH(node) - V_SCROLLBAR_RESERVE_WIDTH(&GUI.stylesheet.scrollbarStyle, node);

    // ---------------------------------------------------------------------------------------
    // --- Expand widths of absolute elements if left and right distances are both defined ---
    // ---------------------------------------------------------------------------------------
    Node* child = node->firstChild;
    while (child) {

        if (!NodeStateHidden(child) && child->type != NU_TYPE_WINDOW &&
            child->layoutFlags & POSITION_ABSOLUTE &&
            child->base.left >= 0.0f && child->base.right >= 0.0f)
        {
            float expandedWidth = remainingWidth - child->base.left - child->base.right;
            if (expandedWidth > child->base.width) child->base.width = expandedWidth;
            ApplyGrowMinMaxWidth(child);
        }

        // move to the next child
        child = child->nextSibling;
    }

    // ------------------------------------------------
    // If node lays out children vertically ---------
    // ------------------------------------------------
    if (node->layoutFlags & LAYOUT_VERTICAL)
    {
        child = node->firstChild;
        while (child) {

            if (!NodeStateHidden(child) && child->type != NU_TYPE_WINDOW &&
                !(child->layoutFlags & POSITION_ABSOLUTE) &&
                child->layoutFlags & GROW_HORIZONTAL &&
                remainingWidth > child->base.width)
            {
                child->base.width = remainingWidth;
                ApplyGrowMinMaxWidth(child);
                node->base.contentWidth = max(node->base.contentWidth, child->base.width);
            }

            // move to the next child
            child = child->nextSibling;
        }
    }

    // ------------------------------------------------
    // If node lays out children horizontally -------
    // ------------------------------------------------
    else
    {
        // ----------------------------------------------------
        // --- Calculate growable count and remaining width ---
        // ----------------------------------------------------
        int growable = 0;
        int visible = 0;
        child = node->firstChild;
        while (child) {

            if (!NodeStateHidden(child) && child->type != NU_TYPE_WINDOW && !(child->layoutFlags & POSITION_ABSOLUTE))
            {
                remainingWidth -= child->base.width;
                if (child->layoutFlags & GROW_HORIZONTAL && child->type != NU_TYPE_WINDOW) growable++;
                visible++;
            }

            // move to the next child
            child = child->nextSibling;
        }
        remainingWidth -= (visible - 1) * node->base.gap;
        if (growable == 0) return;

        // -------------------------
        // --- Grow child widths ---
        // -------------------------
        while (remainingWidth > 0.01f)
        {
            // --------------------------------------------------------------
            // --- Determine smallest, second smallest and growable count ---
            // --------------------------------------------------------------
            float smallest = 1e20f;
            float secondSmallest = 1e30f;
            growable = 0;

            child = node->firstChild;
            while (child) {

                if (!NodeStateHidden(child) && child->type != NU_TYPE_WINDOW &&
                    !(child->layoutFlags & POSITION_ABSOLUTE) &&
                    (child->layoutFlags & GROW_HORIZONTAL) &&
                    child->base.width < child->base.maxGrowWidth)
                {
                    growable++;
                    if (child->base.width < smallest) {
                        secondSmallest = smallest;
                        smallest = child->base.width;
                    } else if (child->base.width < secondSmallest) {
                        secondSmallest = child->base.width;
                    }
                }

                // move to the next child
                child = child->nextSibling;
            }

            // ----------------------------
            // --- Compute width to add ---
            // ----------------------------
            float width_to_add = remainingWidth / (float)growable;
            if (secondSmallest > smallest) {
                width_to_add = min(width_to_add, secondSmallest - smallest);
            }

            // -----------------------------------------
            // --- Grow width of each eligible child ---
            // -----------------------------------------
            bool grew_any = false;
            child = node->firstChild;
            while (child) {

                // if child is growable
                if (!NodeStateHidden(child) && child->type != NU_TYPE_WINDOW &&
                    !(child->layoutFlags & POSITION_ABSOLUTE) &&
                    child->layoutFlags & GROW_HORIZONTAL &&
                    child->base.width < child->base.maxGrowWidth &&
                    child->base.width == smallest)
                {
                    float available = child->base.maxGrowWidth - child->base.width;
                    float grow = min(width_to_add, available);
                    if (grow > 0.0f) {
                        node->base.contentWidth += grow;
                        child->base.width += grow;
                        remainingWidth -= grow;
                        grew_any = true;
                    }
                }

                // move to the next child
                child = child->nextSibling;
            }
            if (!grew_any) break;
        }
    }
}

static void NU_GrowChildHeights(Node* node)
{
    float remainingHeight = node->base.height - NODE_BORDER_PAD_HEIGHT(node) - H_SCROLLBAR_RESERVE_HEIGHT(&GUI.stylesheet.scrollbarStyle, node);

    // ----------------------------------------------------------------------------------------
    // --- Expand heights of absolute elements if top and bottom distances are both defined ---
    // ----------------------------------------------------------------------------------------
    Node* child = node->firstChild;
    while(child) {

        if (!NodeStateHidden(child) && child->type != NU_TYPE_WINDOW &&
            child->layoutFlags & POSITION_ABSOLUTE &&
            child->base.top >= 0.0f && child->base.bottom >= 0.0f)
        {
            float expandedHeight = remainingHeight - child->base.top - child->base.bottom;
            if (expandedHeight > child->base.height) child->base.height = expandedHeight;
            ApplyGrowMinMaxHeight(child);
        }

        // move to the next child
        child = child->nextSibling;
    }

    if (!(node->layoutFlags & LAYOUT_VERTICAL))
    {
        child = node->firstChild;
        while(child) {

            if (!NodeStateHidden(child) && child->type != NU_TYPE_WINDOW &&
                !(child->layoutFlags & POSITION_ABSOLUTE) &&
                child->layoutFlags & GROW_VERTICAL &&
                remainingHeight > child->base.height)
            {
                child->base.height = remainingHeight;
                ApplyGrowMinMaxHeight(child);
                node->base.contentHeight = max(node->base.contentHeight, child->base.height);
            }

            // move to the next child
            child = child->nextSibling;
        }
    }
    else
    {
        // -----------------------------------------------------
        // --- Calculate growable count and remaining height ---
        // -----------------------------------------------------
        int growable = 0;
        int visible = 0;
        child = node->firstChild;
        while(child) {

            if (!NodeStateHidden(child) && child->type != NU_TYPE_WINDOW && !(child->layoutFlags & POSITION_ABSOLUTE))
            {
                remainingHeight -= child->base.height;
                if (child->layoutFlags & GROW_VERTICAL && child->type != NU_TYPE_WINDOW) growable++;
                visible++;
            }

            // move to the next child
            child = child->nextSibling;
        }
        remainingHeight -= (visible - 1) * node->base.gap;
        if (growable == 0) return;

        // --------------------------
        // --- Grow child heights ---
        // --------------------------
        while (remainingHeight > 0.01f)
        {
            // --------------------------------------------------------------
            // --- Determine smallest, second smallest and growable count ---
            // --------------------------------------------------------------
            float smallest = 1e20f;
            float secondSmallest = 1e30f;
            growable = 0;

            child = node->firstChild;
            while(child) {

                if (!NodeStateHidden(child) && child->type != NU_TYPE_WINDOW &&
                    !(child->layoutFlags & POSITION_ABSOLUTE) &&
                    (child->layoutFlags & GROW_VERTICAL) &&
                    child->base.height < child->base.maxGrowHeight)
                {
                    growable++;
                    if (child->base.height < smallest) {
                        secondSmallest = smallest;
                        smallest = child->base.height;
                    } else if (child->base.height < secondSmallest) {
                        secondSmallest = child->base.height;
                    }
                }

                // move to the next child
                child = child->nextSibling;
            }

            // -----------------------------
            // --- Compute height to add ---
            // -----------------------------
            float height_to_add = remainingHeight / (float)growable;
            if (secondSmallest > smallest) {
                height_to_add = min(height_to_add, secondSmallest - smallest);
            }

            // ------------------------------------------
            // --- Grow height of each eligible child ---
            // ------------------------------------------
            bool grew_any = false;
            child = node->firstChild;
            while(child) {

                if (!NodeStateHidden(child) && child->type != NU_TYPE_WINDOW &&
                    !(child->layoutFlags & POSITION_ABSOLUTE) &&
                    (child->layoutFlags & GROW_VERTICAL) &&
                    child->base.height < child->base.maxGrowHeight &&
                    child->base.height == smallest)
                {
                    float available = child->base.maxGrowHeight - child->base.height;
                    float grow = min(height_to_add, available);
                    if (grow > 0.0f) {
                        node->base.contentHeight += grow;
                        child->base.height += grow;
                        remainingHeight -= grow;
                        grew_any = true;
                    }
                }

                // move to the next child
                child = child->nextSibling;
            }
            if (!grew_any) break;
        }
    }
}

static void NU_GrowWidths(BreadthFirstSearch* bfs)
{
    Node* node;
    while (BreadthFirstSearch_Next(bfs, &node)) {
        if (NodeStateHidden(node) || node->type == NU_TYPE_ROW || node->type == NU_TYPE_THEAD || node->type == NU_TYPE_TABLE) continue;
        NU_GrowChildWidths(node);
    }
}

static void NU_GrowHeights(BreadthFirstSearch* bfs)
{
    Node* node;
    while (BreadthFirstSearch_Next(bfs, &node)) {
        if (NodeStateHidden(node) || node->type == NU_TYPE_TABLE) continue;
        NU_GrowChildHeights(node);
    }
}

static void NU_CalculateTableColumnWidths(BreadthFirstSearch* bfs, DepthFirstSearch* dfs)
{
    Node* node;
    while(BreadthFirstSearch_Next(bfs, &node))
    {
        if (NodeStateHidden(node) || node->type != NU_TYPE_TABLE || node->childCount == 0) continue;

        float columnWidths[4096]; int columnWidthsCount = 0;

        // ------------------------------------------------------------
        // --- Calculate the widest cell width in each table column ---
        // ------------------------------------------------------------
        Node* row = node->firstChild;
        while(row != NULL)
        {
            if (NodeStateHidden(row)) { row = row->nextSibling; continue; } // Ignore hidden rows

            int cellIndex = 0;
            Node* cell = row->firstChild;
            while(cell != NULL)
            {
                if (NodeStateHidden(cell)) {
                    cell = cell->nextSibling;
                    cellIndex++;
                    continue;
                }

                // Ignore columns beyond our fixed stack buffer
                if (cellIndex >= 4096) { cell = cell->nextSibling; cellIndex++; continue; }

                // Initialise widest cell width to 0 (in array)
                if (cellIndex == columnWidthsCount) {
                    columnWidths[cellIndex] = 0;
                    columnWidthsCount++;
                }

                // Cell widths are unshrunk at this point (table pass owns them),
                // so this is the true intrinsic width.
                if (cell->base.width > columnWidths[cellIndex]) columnWidths[cellIndex] = cell->base.width;

                // Move to the next cell
                cellIndex++;
                cell = cell->nextSibling;
            }

            // Move to the next row
            row = row->nextSibling;
        }

        // -----------------------------------------------
        // --- Apply widest column widths to all cells ---
        // -----------------------------------------------
        float32 scrollbarReserveWidth = V_SCROLLBAR_RESERVE_WIDTH(&GUI.stylesheet.scrollbarStyle, node);
        float tableInnerWidth = NODE_INNER_WIDTH(node) - scrollbarReserveWidth;
        float remainingTableInnerWidth = tableInnerWidth;
        for (int k=0; k<columnWidthsCount; k++) { remainingTableInnerWidth -= columnWidths[k]; }
        float used_table_width = tableInnerWidth - remainingTableInnerWidth;

        // Interate over all the rows in the table
        row = node->firstChild;
        while(row != NULL) {

            // Ignore hidden rows
            if (NodeStateHidden(row)) { row = row->nextSibling; continue; }

            // Calculate the row border + pad + gap
            float rowBorderPadGapWidth = NODE_BORDER_PAD_WIDTH(row);
            // Accumulate gap depending on how many visible children belong to the row
            if (row->base.gap != 0.0f) {
                int visibleCells = 0;
                Node* cell = row->firstChild;
                while(cell != NULL) {
                    if (!NodeStateHidden(cell)) visibleCells++;
                    cell = cell->nextSibling;
                }
                if (visibleCells > 1) rowBorderPadGapWidth += row->base.gap * (visibleCells - 1);
            }

            // Space available for cell content in this row (subtracted once, not per-cell)
            float availableForCells = tableInnerWidth - rowBorderPadGapWidth;
            float leftoverForCells = availableForCells - used_table_width;

            // Grow the width of all cells (and accumulate row width as we go)
            float rowUsedWidth = 0;
            int cellIndex = 0;
            int visibleCells = 0;
            Node* cell = row->firstChild;
            while(cell != NULL)
            {
                if (NodeStateHidden(cell)) { cell = cell->nextSibling; cellIndex++; continue; } // Skip hidden cells

                // Ignore columns beyond our fixed stack buffer
                if (cellIndex >= 4096) { cell = cell->nextSibling; cellIndex++; continue; }

                // Compute and set cell width
                float proportion = (used_table_width > 0.0f) ? (columnWidths[cellIndex] / used_table_width) : 0.0f;
                cell->base.width = columnWidths[cellIndex] + leftoverForCells * proportion;

                // Never let a cell go below its column minimum
                if (cell->base.width < columnWidths[cellIndex]) cell->base.width = columnWidths[cellIndex];

                // Accumulate final row width
                rowUsedWidth += cell->base.width;

                // Re-grow cell subtree
                Node* dfsNode;
                DepthFirstSearch_Reset(dfs, cell);
                while(DepthFirstSearch_Next(dfs, &dfsNode)) {
                    NU_GrowChildWidths(dfsNode);
                }

                // Move to the next cell
                visibleCells++;
                cellIndex++;
                cell = cell->nextSibling;
            }

            // Set final row width from its laid-out cells
            row->base.width = rowBorderPadGapWidth + rowUsedWidth;

            // Move to the next row
            row = row->nextSibling;
        }

        // ------------------------------------------------------------------
        // --- Recompute table width from final row/cell widths (post-layout) ---
        // ------------------------------------------------------------------
        // Column distribution may have grown cells past the original table
        // width. Recompute so the parent positions siblings using final sizes.
        float finalTableInnerWidth = 0.0f;
        row = node->lastChild;
        while(row != NULL) {
            if (NodeStateHidden(row)) { row = row->prevSibling; continue; }
            finalTableInnerWidth = row->base.width;
            break;
        }

        float finalTableWidth = finalTableInnerWidth + NODE_BORDER_PAD_WIDTH(node) - scrollbarReserveWidth;
        node->base.width = finalTableWidth;
    }
}

static void NU_WrapTextAndCalculateTextHeight(BreadthFirstSearch* bfs)
{
    Node* node;
    while (BreadthFirstSearch_Next(bfs, &node)) {
        if (NodeStateHidden(node) || !NODE_HAS_TEXT_CONTENT(node)) continue;

        Font* font = Stylesheet_Get_Font(&GUI.stylesheet, node->fontIdx);

        float32 innerWidth = NODE_INNER_WIDTH(node);

        // Expand content width from min wrap width if there is space
        // and the unwrapped text is wide enough
        if (node->layoutFlags & GROW_HORIZONTAL) {
            float unwrappedTextWidth = Text_CalculateUnwrappedWidth(font, node->special.text.textContent);
            float min = min(unwrappedTextWidth, innerWidth);
            node->base.contentWidth = min;
        }

        // Wrap text if text width exceeds inner width
        if (node->base.contentWidth > innerWidth) {
            node->base.contentWidth = innerWidth;
        }

        // Wrapping is disabled for ellipses truncated text
        if (node->layoutFlags & TEXT_OVERFLOW_ELLIPSES) {
            node->base.contentHeight = font->line_height;
        }
        // Text wrapping ie enabled
        else {
            // Calculate text height
            NuTextDimensions textDims = Text_CalculateWrappedTextDimensions(font, node->special.text.textContent, node->base.contentWidth);
            node->base.contentHeight = textDims.height;
            node->base.contentWidth = textDims.width;
        }

        // Recalculate height based on updated content height
        node->base.height = node->base.contentHeight + NODE_BORDER_PAD_HEIGHT(node);
    }
}

static void NU_PositionChildrenHorizontally(Node* node)
{
    float xScrollOffset = 0.0f;
    if ((node->layoutFlags & (OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_SCROLL_OVERLAY)) && NODE_CONTENTS_OVERFLOW_H(node)) {
        xScrollOffset = COMPUTE_SCROLL_X_OFFSET(&GUI.stylesheet.scrollbarStyle, node);
    }

    // layout dir -> top to bottom
    if (node->layoutFlags & LAYOUT_VERTICAL)
    {
        Node* child = node->firstChild;
        while(child) {

            if (NodeStateHidden(child) || child->type == NU_TYPE_WINDOW) {
                child = child->nextSibling; continue;
            }

            if (!(child->layoutFlags & POSITION_ABSOLUTE)) { // position relative
                float remaning_width = NODE_INNER_WIDTH(node) - child->base.width;
                float x_align_offset = remaning_width * 0.5f * (float)node->horizontalAlignment;
                child->base.x = node->base.x + node->base.padLeft + NODE_BORDER_LEFT(node) + x_align_offset + xScrollOffset;
            }
            else { // position absolute
                child->base.x = node->base.x + node->base.padLeft + NODE_BORDER_LEFT(node);
                if (child->base.left != INT16_MIN) {
                    child->base.x = node->base.x + child->base.left + node->base.padLeft + NODE_BORDER_LEFT(node);
                }
                else if (child->base.right != INT16_MIN) {
                    float inner_width = node->base.width - node->base.padLeft - node->base.padRight - NODE_BORDER_LEFT_RIGHT(node);
                    child->base.x = node->base.x + inner_width - child->base.width - child->base.right;
                }
            }

            // move to the next child
            child = child->nextSibling;
        }
    }
    // layout dir -> left to right
    else
    {
        // calculate remaining width (optimise this by caching this value inside node's content width variable)
        float remainingWidth = NODE_INNER_WIDTH(node) - V_SCROLLBAR_RESERVE_WIDTH(&GUI.stylesheet.scrollbarStyle, node);

        int numChildrenAffectingWidth = 0;
        Node* child = node->firstChild;
        while(child) {
            if (!NodeStateHidden(child) && child->type != NU_TYPE_WINDOW && !(child->layoutFlags & POSITION_ABSOLUTE)) {
                remainingWidth -= child->base.width; numChildrenAffectingWidth++;
            }

            // move to the next child
            child = child->nextSibling;
        }
        remainingWidth -= node->base.gap * (numChildrenAffectingWidth - 1);


        // position children horizontally
        float cursorX = 0.0f;
        child = node->firstChild;
        while(child) {
            if (NodeStateHidden(child) || child->type == NU_TYPE_WINDOW) {
                child = child->nextSibling; continue;
            }

            if (!(child->layoutFlags & POSITION_ABSOLUTE)) { // position relative
                float x_align_offset = remainingWidth * 0.5f * (float)node->horizontalAlignment;
                child->base.x += node->base.x + node->base.padLeft + NODE_BORDER_LEFT(node) + cursorX + x_align_offset + xScrollOffset;
                cursorX += child->base.width + node->base.gap;
            }
            else { // position absolute
                child->base.x = node->base.x + node->base.padLeft + NODE_BORDER_LEFT(node);
                if (child->base.left != INT16_MIN) {
                    child->base.x = node->base.x + child->base.left + node->base.padLeft + NODE_BORDER_LEFT(node);
                }
                else if (child->base.right != INT16_MIN) {
                    float inner_width = node->base.width - node->base.padLeft - node->base.padRight - NODE_BORDER_LEFT_RIGHT(node);
                    child->base.x = node->base.x + inner_width - child->base.width - child->base.right;
                }
            }

            // move to the next child
            child = child->nextSibling;
        }
    }
}

static void NU_PositionChildrenVertically(Node* node)
{
    float yScrollOffset = 0.0f;

    if ((node->layoutFlags & (OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_SCROLL_OVERLAY)) && NODE_CONTENTS_OVERFLOW_V(node))
    {
        yScrollOffset = COMPUTE_SCROLL_Y_OFFSET(&GUI.stylesheet.scrollbarStyle, node);

        // undo effect of scroll offset for table header row
        if (node->firstChild->type == NU_TYPE_THEAD) {
            node->firstChild->base.y -= yScrollOffset;
        }
    }

    // layout dir -> left to right
    if (!(node->layoutFlags & LAYOUT_VERTICAL))
    {
        Node* child = node->firstChild;
        while(child) {

            if (NodeStateHidden(child) || child->type == NU_TYPE_WINDOW) {
                child = child->nextSibling; continue;
            }

            if (!(child->layoutFlags & POSITION_ABSOLUTE)) { // position relative
                float remaining_height = (NODE_INNER_HEIGHT(node)) - child->base.height;
                float y_align_offset = remaining_height * 0.5f * (float)node->verticalAlignment;
                child->base.y += node->base.y + node->base.padTop + NODE_BORDER_TOP(node) + y_align_offset + yScrollOffset;
            }
            else { // position absolute
                child->base.y = node->base.y + node->base.padTop + NODE_BORDER_TOP(node);
                if (child->base.top > 0.0f) {
                    child->base.y = node->base.y + child->base.top + node->base.padTop + NODE_BORDER_TOP(node);
                }
                else if (child->base.bottom > 0.0f) {
                    float inner_height = node->base.height - node->base.padTop - node->base.padBottom - NODE_BORDER_TOP_BOTTOM(node);
                    child->base.y = node->base.y + inner_height - child->base.height - child->base.bottom;
                }
            }

            // move to the next child
            child = child->nextSibling;
        }

    }
    // layout dir -> top to bottom
    else
    {
        // calculate remaining height (optimise this by caching this value inside node's content height variable)
        float remainingHeight = NODE_INNER_HEIGHT(node) - H_SCROLLBAR_RESERVE_HEIGHT(&GUI.stylesheet.scrollbarStyle, node);
        int numChildrenAffectingHeight = 0;
        Node* child = node->firstChild;
        while(child) {
            if (!NodeStateHidden(child) && child->type != NU_TYPE_WINDOW && !(child->layoutFlags & POSITION_ABSOLUTE)) {
                remainingHeight -= child->base.height; numChildrenAffectingHeight++;
            }

            // move to the next child
            child = child->nextSibling;
        }
        remainingHeight -= node->base.gap * (numChildrenAffectingHeight - 1);

        // position children vertically
        float cursorY = 0.0f;
        child = node->firstChild;
        while(child) {

            if (NodeStateHidden(child) || child->type == NU_TYPE_WINDOW) {
                child = child->nextSibling; continue;
            }

            if (!(child->layoutFlags & POSITION_ABSOLUTE)) { // position relative
                float y_align_offset = remainingHeight * 0.5f * (float)node->verticalAlignment;
                child->base.y += node->base.y + node->base.padTop + NODE_BORDER_TOP(node) + cursorY + y_align_offset + yScrollOffset;
                cursorY += child->base.height + node->base.gap;
            }
            else { // position abosolute
                child->base.y = node->base.y + node->base.padTop + NODE_BORDER_TOP(node);
                if (child->base.top >= 0.0f) {
                    child->base.y = node->base.y + child->base.top + node->base.padTop + NODE_BORDER_TOP(node);
                }
                else if (child->base.bottom >= 0.0f) {
                    float inner_height = NODE_INNER_HEIGHT(node);
                    child->base.y = node->base.y + inner_height - child->base.height - child->base.bottom;
                }
            }

            // move to the next child
            child = child->nextSibling;
        }
    }
}

static void NU_CalculatePositions(BreadthFirstSearch* bfs)
{
    Node* node;
    while (BreadthFirstSearch_Next(bfs, &node)) {
        if (NodeStateHidden(node)) continue;
        NU_PositionChildrenHorizontally(node);
        NU_PositionChildrenVertically(node);
    }
}

void NU_Layout()
{
    // Reset traversal datastructures
    DepthFirstSearch* dfs = &GUI.dfs;
    BreadthFirstSearch* bfs = &GUI.bfs;
    ReverseBreadthFirstSearch* rbfs = &GUI.rbfs;
    DepthFirstSearch_Reset(dfs, GUI.tree.root);
    BreadthFirstSearch_Reset(bfs, GUI.tree.root);
    ReverseBreadthFirstSearch_Reset(rbfs, GUI.tree.root);

    // Reset state
    // inherit properties
    // compute fit sizes
    NU_ResetAndComputeFitSizes(bfs);

    // Propagate fit size widths to parents
    // bottom up
    NU_PropagateChildWidthsToParents(rbfs);

    // Grow child widths
    // according to parent sizes
    NU_GrowWidths(bfs);

    // Special case for calculating table column widths
    NU_CalculateTableColumnWidths(bfs, dfs);

    // Wrap text and calculate
    // text hights
    NU_WrapTextAndCalculateTextHeight(bfs);

    // Propagate child heights to parents
    NU_PropagateChildHeightsToParents(rbfs);

    // Grow child heights
    // according to parent sizes
    NU_GrowHeights(bfs);

    // Compute final positions
    NU_CalculatePositions(bfs);
}
