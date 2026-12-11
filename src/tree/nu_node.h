#pragma once

// Layout flags
#define LAYOUT_VERTICAL                    (1ULL << 0)
#define GROW_HORIZONTAL                    (1ULL << 1)
#define GROW_VERTICAL                      (1ULL << 2)
#define OVERFLOW_VERTICAL_SCROLL           (1ULL << 3)
#define OVERFLOW_VERTICAL_SCROLL_OVERLAY   (1ULL << 4)
#define OVERFLOW_VERTICAL_HIDDEN           (1ULL << 5)
#define OVERFLOW_HORIZONTAL_SCROLL         (1ULL << 6)
#define OVERFLOW_HORIZONTAL_SCROLL_OVERLAY (1ULL << 7)
#define OVERFLOW_HORIZONTAL_HIDDEN         (1ULL << 8)
#define HIDE_BACKGROUND                    (1ULL << 9)
#define POSITION_ABSOLUTE                  (1ULL << 10)
#define HIDDEN                             (1ULL << 11)
#define IGNORE_MOUSE                       (1ULL << 12)
#define BOX_SHADOW                         (1ULL << 13)
#define TEXT_OVERFLOW_ELLIPSES             (1ULL << 14)

// Border hairline flags
#define BORDER_TOP_HAIRLINE    (1 << 0)
#define BORDER_BOTTOM_HAIRLINE (1 << 1)
#define BORDER_LEFT_HAIRLINE   (1 << 2)
#define BORDER_RIGHT_HAIRLINE  (1 << 3)

// State flags
#define STATE_FLAG_HIDDEN       (1 << 0)
#define STATE_FLAG_POS_ABSOLUTE (1 << 1)

// Property flags
#define PROPERTY_FLAG_LAYOUT_DIR          (1ULL << 0)
#define PROPERTY_FLAG_GROW                (1ULL << 1)
#define PROPERTY_FLAG_VERTICAL_SCROLL     (1ULL << 2)
#define PROPERTY_FLAG_HORIZONTAL_SCROLL   (1ULL << 3)
#define PROPERTY_FLAG_POSITION_ABSOLUTE   (1ULL << 4)
#define PROPERTY_FLAG_HIDDEN              (1ULL << 5)
#define PROPERTY_FLAG_IGNORE_MOUSE        (1ULL << 6)
#define PROPERTY_FLAG_GAP                 (1ULL << 7)
#define PROPERTY_FLAG_PREFERRED_WIDTH     (1ULL << 8)
#define PROPERTY_FLAG_MIN_GROW_WIDTH      (1ULL << 9)
#define PROPERTY_FLAG_MAX_GROW_WIDTH      (1ULL << 10)
#define PROPERTY_FLAG_PREFERRED_HEIGHT    (1ULL << 11)
#define PROPERTY_FLAG_MIN_GROW_HEIGHT     (1ULL << 12)
#define PROPERTY_FLAG_MAX_GROW_HEIGHT     (1ULL << 13)
#define PROPERTY_FLAG_ALIGN_H             (1ULL << 14)
#define PROPERTY_FLAG_ALIGN_V             (1ULL << 15)
#define PROPERTY_FLAG_TEXT_ALIGN_H        (1ULL << 16)
#define PROPERTY_FLAG_TEXT_ALIGN_V        (1ULL << 17)
#define PROPERTY_FLAG_TEXT_OVERFLOW       (1ULL << 18)
#define PROPERTY_FLAG_LEFT                (1ULL << 19)
#define PROPERTY_FLAG_RIGHT               (1ULL << 20)
#define PROPERTY_FLAG_TOP                 (1ULL << 21)
#define PROPERTY_FLAG_BOTTOM              (1ULL << 22)
#define PROPERTY_FLAG_BACKGROUND          (1ULL << 23)
#define PROPERTY_FLAG_HIDE_BACKGROUND     (1ULL << 24)
#define PROPERTY_FLAG_BORDER_COLOUR       (1ULL << 25)
#define PROPERTY_FLAG_TEXT_COLOUR         (1ULL << 26)
#define PROPERTY_FLAG_BORDER_TOP          (1ULL << 27)
#define PROPERTY_FLAG_BORDER_BOTTOM       (1ULL << 28)
#define PROPERTY_FLAG_BORDER_LEFT         (1ULL << 29)
#define PROPERTY_FLAG_BORDER_RIGHT        (1ULL << 30)
#define PROPERTY_FLAG_BORDER_RADIUS_TL    (1ULL << 31)
#define PROPERTY_FLAG_BORDER_RADIUS_TR    (1ULL << 32)
#define PROPERTY_FLAG_BORDER_RADIUS_BL    (1ULL << 33)
#define PROPERTY_FLAG_BORDER_RADIUS_BR    (1ULL << 34)
#define PROPERTY_FLAG_PAD_TOP             (1ULL << 35)
#define PROPERTY_FLAG_PAD_BOTTOM          (1ULL << 36)
#define PROPERTY_FLAG_PAD_LEFT            (1ULL << 37)
#define PROPERTY_FLAG_PAD_RIGHT           (1ULL << 38)
#define PROPERTY_FLAG_BOX_SHADOW          (1ULL << 39)
#define PROPERTY_FLAG_IMAGE               (1ULL << 40)
#define PROPERTY_FLAG_IMAGE_WIDTH_DIM     (1ULL << 41)
#define PROPERTY_FLAG_IMAGE_HEIGHT_DIM    (1ULL << 42)
#define PROPERTY_FLAG_AUTHORED_SCALE      (1ULL << 43)
#define PROPERTY_FLAG_IMAGE_REPEAT        (1ULL << 44)
#define PROPERTY_FLAG_IMAGE_FILTER        (1ULL << 45)
#define PROPERTY_FLAG_INPUT_TYPE          (1ULL << 46)
#define PROPERTY_FLAG_FONT                (1ULL << 47)

// Image settings
#define IMAGE_DIM_INTRINSIC_PIXELS   0
#define IMAGE_DIM_INTRINSIC_AUTHORED 1
#define IMAGE_DIM_SPECIFIC           2
#define IMAGE_DIM_ASPECT             3
#define IMAGE_REPEAT_NONE            0
#define IMAGE_REPEAT_HORIZONTAL      1
#define IMAGE_REPEAT_VERTICAL        2
#define IMAGE_REPEAT_BOTH            3
#define IMAGE_FILTER_LINEAR          0
#define IMAGE_FILTER_NEAREST         1

// Node type
#define NU_TYPE_WINDOW 0
#define NU_TYPE_BOX    1
#define NU_TYPE_BUTTON 2
#define NU_TYPE_INPUT  3
#define NU_TYPE_CANVAS 4
#define NU_TYPE_IMAGE  5
#define NU_TYPE_TABLE  6
#define NU_TYPE_THEAD  7
#define NU_TYPE_ROW    8
#define NU_TYPE_FRAME  9
#define NU_TYPE_IMPORT 10
#define NU_TYPE_UNKNOWN 11

/* Node type opaque definitions */
typedef struct NuNode NuNode;
typedef struct NuWindow NuWindow;
typedef struct NuBox NuBox;
typedef struct NuFrame NuFrame;
typedef struct NuButton NuButton;
typedef struct NuInput NuInput;
typedef struct NuCanvas NuCanvas;
typedef struct NuImage NuImage;
typedef struct NuTable NuTable;
typedef struct NuThead NuThead;
typedef struct NuRow NuRow;

// Base node generic public members
typedef struct NodePublicBase {
    float32 x, y, width, height;
    float32 contentWidth, contentHeight;
    float32 scrollX, scrollV;
    uint16 preferredWidth, preferredHeight;
    uint16 minGrowWidth, maxGrowWidth;
    uint16 minGrowHeight, maxGrowHeight;
    int16 left, right, top, bottom;
    uint8 gap;
    uint8 padTop, padBottom, padLeft, padRight;
    uint8 borderTop, borderBottom, borderLeft, borderRight;
    uint8 borderHairlineFlags;
    uint8 borderRadiusTl, borderRadiusTr;
    uint8 borderRadiusBl, borderRadiusBr;
    uint8 backgroundR, backgroundG, backgroundB;
    uint8 borderR, borderG, borderB;
    int8 boxShadowOffsetX, boxShadowOffsetY;
    uint8 boxShadowBlur;
    int8 boxShadowSpread;
    uint8 boxShadowR, boxShadowG, boxShadowB, boxShadowA;
} NodePublicBase;

/* Node type-specific data */
typedef struct NuInputSpecial {
    int32 textInputHandle;
} NuInputSpecial;

typedef struct NuTextSpecial {
    char* textContent;
} NuTextSpecial;

typedef struct NuImageSpecial {
    int32 imageHandle;
    float32 inverseAuthoredScale;
    uint8 widthDimType;
    uint8 heightDimType;
    uint8 repeat;
    uint8 filter;
} NuImageSpecial;

typedef struct NuCanvasSpecial {
    int32 ctxHandle;
} NuCanvasSpecial;

typedef union NodeSpecialUnion {
    NuTextSpecial text;
    NuInputSpecial input;
    NuImageSpecial image;
    NuCanvasSpecial canvas;
} NodeSpecialUnion;

typedef struct TextInput {
    char* buffer;
    uint64 lastDragTime;
    float32 dragStartMouseX;
    float32 cursorOffset;
    float32 highlightOffset;
    float32 textOffset;
    int32 decimalByteIndex;
    uint16 numBytes;
    uint16 capacity;
    uint16 cursorBytes;
    uint16 highlightBytes;
    uint8 type; // 0 -> text, 1 -> number
    bool dragging;
    bool updateOffsetsPostLayout;
} TextInput;

/* Private node storing public and private members */
typedef struct Node
{
    struct Node* parent;
    struct Node* nextSibling;      // Next sibling in linked-list style array
    struct Node* prevSibling;      // Prev sibling in linked-list style array
    struct Node* firstChild;       // First child in linked-list style child array
    struct Node* lastChild;        // Last child in linked-list style child array
    NodePublicBase base;           // Publicly readible to library user
    NodeSpecialUnion special;      // Node type-specific data
    uint64 overrideStyleFlags;     // Bitflags determine which style properties ignore the stylesheet
    float32 inverseDpiScaleMinusOne;
    int classStyleIndex;
    int idStyleIndex;
    int clipIndex;
    int32 widgetID;
    uint32 subtreeSize;
    uint32 eventFlags;             // Bit flags indicating bound events
    int32 eventRegistryIndex;
    uint16 childCount;
    uint16 layoutFlags;            // Bit flags controlling layout and rendering
    bool isPartitionRoot;
    uint8 type;
    uint8 layer;                   // Depth of this node in the tree [0, 1, ..n]
    uint8 stateFlags;              // State bitflags (eg. "STATE_FLAG_HIDDEN")
    uint8 fontIdx;                 // Index of a font stored in an array
    int8  windowID;                // Index of a window stored in a container
    uint8 textR, textG, textB;
    uint8 horizontalAlignment;     // Left, Center, Right [0, 1, 2]
    uint8 verticalAlignment;       // Top, Center, Bottom [0, 1, 2]
    uint8 horizontalTextAlignment; // Left, Center, Right [0, 1, 2]
    uint8 verticalTextAlignment;   // Top, Center, Bottom [0, 1, 2]
} Node;

/* Other structs used by the layout engine */
typedef struct NU_NodeDimensions
{
    float32 width, height;
} NU_NodeDimensions;

typedef struct ClipBounds
{
    int parentClipIndex;
    float32 top;
    float32 bottom;
    float32 left;
    float32 right;
} ClipBounds;

typedef enum NodeOverlap
{
    NODE_OVERLAP_OUTSIDE,
    NODE_OVERLAP_PARTIAL,
    NODE_OVERLAP_INSIDE
} NodeOverlap;

/* Useful quality of life functions for querying node state */
inline bool NodeStateHidden(Node* node)
{
    return (node->stateFlags & STATE_FLAG_HIDDEN) != 0;
}

inline bool NodeStatePosAbsolute(Node* node)
{
    return (node->stateFlags & STATE_FLAG_POS_ABSOLUTE) != 0;
}

static inline float32 NODE_BORDER_TOP(const Node* node)
{
    float32 h = (float32)!!(node->base.borderHairlineFlags & BORDER_TOP_HAIRLINE);
    return (float32)node->base.borderTop * (1.0f + h * node->inverseDpiScaleMinusOne);
}

static inline float32 NODE_BORDER_BOTTOM(const Node* node)
{
    float32 h = (float32)!!(node->base.borderHairlineFlags & BORDER_BOTTOM_HAIRLINE);
    return (float32)node->base.borderBottom * (1.0f + h * node->inverseDpiScaleMinusOne);
}

static inline float32 NODE_BORDER_LEFT(const Node* node)
{
    float32 h = (float32)!!(node->base.borderHairlineFlags & BORDER_LEFT_HAIRLINE);
    return (float32)node->base.borderLeft * (1.0f + h * node->inverseDpiScaleMinusOne);
}

static inline float32 NODE_BORDER_RIGHT(const Node* node)
{
    float32 h = (float32)!!(node->base.borderHairlineFlags & BORDER_RIGHT_HAIRLINE);
    return (float32)node->base.borderRight * (1.0f + h * node->inverseDpiScaleMinusOne);
}

static inline float32 NODE_BORDER_LEFT_RIGHT(const Node* node)
{
    uint32_t f = node->base.borderHairlineFlags;
    float32 l  = (float32)node->base.borderLeft;
    float32 r  = (float32)node->base.borderRight;
    float32 hl = (float32)!!(f & BORDER_LEFT_HAIRLINE);
    float32 hr = (float32)!!(f & BORDER_RIGHT_HAIRLINE);
    return l + r + (l * hl + r * hr) * node->inverseDpiScaleMinusOne;
}

static inline float32 NODE_BORDER_TOP_BOTTOM(const Node* node)
{
    uint32_t f = node->base.borderHairlineFlags;
    float32 t  = (float32)node->base.borderTop;
    float32 b  = (float32)node->base.borderBottom;
    float32 ht = (float32)!!(f & BORDER_TOP_HAIRLINE);
    float32 hb = (float32)!!(f & BORDER_BOTTOM_HAIRLINE);
    return t + b + (t * ht + b * hb) * node->inverseDpiScaleMinusOne;
}

static inline float32 NODE_BORDER_PAD_WIDTH(const Node* node)
{
    return NODE_BORDER_LEFT_RIGHT(node) + node->base.padLeft + node->base.padRight;
}

static inline float32 NODE_BORDER_PAD_HEIGHT(const Node* node)
{
    return NODE_BORDER_TOP_BOTTOM(node) + node->base.padTop + node->base.padBottom;
}

static inline float32 NODE_INNER_WIDTH(const Node* node)
{
    return node->base.width - (NODE_BORDER_LEFT_RIGHT(node) + node->base.padLeft + node->base.padRight);
}

static inline float32 NODE_INNER_HEIGHT(const Node* node)
{
    return node->base.height - (NODE_BORDER_TOP_BOTTOM(node) + node->base.padTop + node->base.padBottom);
}

static inline bool NODE_HAS_TEXT_CONTENT(const Node* node)
{
    return node->special.text.textContent != NULL &&
    (node->type == NU_TYPE_BOX || node->type == NU_TYPE_BUTTON);
}

static inline bool NODE_CAN_HAVE_TEXT_CONTENT(const Node* node)
{
    return node->type == NU_TYPE_BOX || node->type == NU_TYPE_BUTTON;
}

static inline bool NODE_CONTENTS_OVERFLOW_V(const Node* node)
{
    return node->base.contentHeight > NODE_INNER_HEIGHT(node);
}

static inline bool NODE_CONTENTS_OVERFLOW_H(const Node* node)
{
    return node->base.contentWidth > NODE_INNER_WIDTH(node);
}

static inline bool NODE_V_OVERFLOW_CLIPPING_ENABLED(const Node* node)
{
    return (node->layoutFlags & (OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_SCROLL_OVERLAY | OVERFLOW_VERTICAL_HIDDEN)) != 0;
}

static inline bool NODE_H_OVERFLOW_CLIPPING_ENABLED(const Node* node)
{
    return (node->layoutFlags & (OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_SCROLL_OVERLAY | OVERFLOW_HORIZONTAL_HIDDEN)) != 0;
}

void ApplyNodeDefaults(Node* node, Node* parent, uint8 type, uint16 layer)
{
    // Zero init
    memset(node, 0, sizeof(Node));

    // Init members passed as args to this function
    node->parent = parent;
    node->layer = layer;
    node->type = type;

    // Set specific fields to default values
    node->classStyleIndex = -1;
    node->idStyleIndex = -1;
    node->base.maxGrowWidth = node->base.maxGrowHeight = UINT16_MAX;
    node->base.backgroundR = node->base.backgroundG = node->base.backgroundB = 50;
    node->base.borderR = node->base.borderG = node->base.borderB = 100;
    node->inverseDpiScaleMinusOne = 0.0f;
    node->horizontalTextAlignment = 0;
    node->verticalTextAlignment = 1;
    node->eventRegistryIndex = -1;
    node->widgetID = -1;
    node->subtreeSize = 1;
    node->textR = 240;
    node->textG = 240;
    node->textB = 240;

    if (NODE_CAN_HAVE_TEXT_CONTENT(node)) {
        node->textR = node->textG = node->textB = 255;
    }

    // Set defaults based on node type
    switch (node->type)
    {
    case NU_TYPE_TABLE:
        node->overrideStyleFlags |= PROPERTY_FLAG_LAYOUT_DIR;
        node->layoutFlags |= LAYOUT_VERTICAL;
        break;
    case NU_TYPE_THEAD:
        node->overrideStyleFlags |= PROPERTY_FLAG_GROW;
        node->layoutFlags |= GROW_HORIZONTAL;
        break;
    case NU_TYPE_ROW:
        node->overrideStyleFlags |= PROPERTY_FLAG_GROW;
        node->layoutFlags |= GROW_HORIZONTAL;
        break;
    case NU_TYPE_INPUT:
        node->special.input.textInputHandle = -1;
        break;
    case NU_TYPE_CANVAS:
        node->special.canvas.ctxHandle = -1;
        break;
    case NU_TYPE_IMAGE:
        node->special.image.inverseAuthoredScale = 1.0f / 1.0f; // = 1
        break;
    case NU_TYPE_FRAME:
        node->overrideStyleFlags |= PROPERTY_FLAG_HIDE_BACKGROUND;
        node->layoutFlags |= HIDE_BACKGROUND;
        break;
    default:
        break;
    }

    // Inherit parent's window (if node is not a window itself)
    if (node->type != NU_TYPE_WINDOW) {
        node->windowID = node->parent->windowID;
    }
}
