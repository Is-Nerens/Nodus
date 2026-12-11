#pragma once

typedef enum StylePseudoClass
{
    PSEUDO_HOVER = 0,
    PSEUDO_PRESS = 1,
    PSEUDO_FOCUS = 2,
    PSEUDO_NONE = -1
} StylePseudoClass;

#include "nu_stylesheet_tokens.h"

typedef struct StyleItem
{
    uint64 propertyFlags;
    uint32 referenceCount;
    int hoverPseudoItemIndex;
    int pressPseudoItemIndex;
    int focusPseudoItemIndex;
    int imageHandle;
    float imageInverseAuthoredScale;
    uint16 preferredWidth, preferredHeight;
    uint16 minGrowWidth, maxGrowWidth, minGrowHeight, maxGrowHeight;
    int16 left, right, top, bottom;
    uint16 layoutFlags;
    uint8 gap, padTop, padBottom, padLeft, padRight;
    uint8 borderTop, borderBottom, borderLeft, borderRight;
    uint8 borderHairlineFlags;
    uint8 borderRadiusTl, borderRadiusTr, borderRadiusBl, borderRadiusBr;
    uint8 backgroundR, backgroundG, backgroundB;
    uint8 borderR, borderG, borderB;
    uint8 textR, textG, textB;
    int8 boxShadowOffsetX, boxShadowOffsetY;
    uint8 boxShadowBlur;
    int8 boxShadowSpread;
    uint8 boxShadowR, boxShadowG, boxShadowB, boxShadowA;
    uint8 fontIdx;
    uint8 imageWidthDimType;
    uint8 imageHeightDimType;
    uint8 imageRepeat;
    uint8 imageFilter;
    char horizontalAlignment;
    char verticalAlignment;
    char horizontalTextAlignment;
    char verticalTextAlignment;
    uint8 inputType;
    bool updated;
} StyleItem;

enum NuStyleDirValue {
    NU_STYLE_DIR_HORIZONTAL,
    NU_STYLE_DIR_VERTICAL
};

enum NuStyleGrowValue {
    NU_STYLE_GROW_HORIZONTAL,
    NU_STYLE_GROW_VERTICAL,
    NU_STYLE_GROW_BOTH,
    NU_STYLE_GROW_NONE
};

enum NuStyleOverflowVerticalValue
{
    NU_STYLE_OVERFLOW_VERTICAL_SCROLL,
    NU_STYLE_OVERFLOW_VERTICAL_SCROLL_OVERLAY,
    NU_STYLE_OVERFLOW_VERTICAL_HIDDEN,
    NU_STYLE_OVERFLOW_VERTICAL_VISIBLE,
};

enum NuStyleOverflowHorizontalValue {
    NU_STYLE_OVERFLOW_HORIZONTAL_SCROLL,
    NU_STYLE_OVERFLOW_HORIZONTAL_SCROLL_OVERLAY,
    NU_STYLE_OVERFLOW_HORIZONTAL_HIDDEN,
    NU_STYLE_OVERFLOW_HORIZONTAL_VISIBLE,
};

enum NuStylePositionValue {
    NU_STYLE_POSITION_RELATIVE,
    NU_STYLE_POSITION_ABSOLUTE
};

enum NuStyleAlignValue {
  NU_STYLE_ALIGN_LEFT,
  NU_STYLE_ALIGN_CENTER,
  NU_STYLE_ALIGN_RIGHT,
  NU_STYLE_ALIGN_TOP,
  NU_STYLE_ALIGN_BOTTOM,
};

enum NuStyleImageRepeatValue {
    NU_STYLE_IMAGE_REPEAT_NONE,
    NU_STYLE_IMAGE_REPEAT_HORIZONTAL,
    NU_STYLE_IMAGE_REPEAT_VERTICAL,
    NU_STYLE_IMAGE_REPEAT_BOTH
};

enum NuStyleImageFilterValue {
    NU_STYLE_IMAGE_FILTER_LINEAR,
    NU_STYLE_IMAGE_FILTER_NEAREST
};

typedef struct StylesheetVariable
{
    enum StylesheetVariableDtype type;
    int value;
} StylesheetVariable;

typedef struct StylesheetScreenQuery
{
    StylesheetToken comparator;
    int screenWidth;
} StylesheetScreenQuery;

#define SCROLLBAR_THUMB_STYLE_FLAG_MIN_LENGTH       (1ULL << 0)
#define SCROLLBAR_THUMB_STYLE_FLAG_THICKNESS        (1ULL << 1)
#define SCROLLBAR_THUMB_STYLE_FLAG_BORDER_TOP       (1ULL << 2)
#define SCROLLBAR_THUMB_STYLE_FLAG_BORDER_BOTTOM    (1ULL << 3)
#define SCROLLBAR_THUMB_STYLE_FLAG_BORDER_LEFT      (1ULL << 4)
#define SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RIGHT     (1ULL << 5)
#define SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_TL (1ULL << 6)
#define SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_TR (1ULL << 7)
#define SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_BL (1ULL << 8)
#define SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_BR (1ULL << 9)
#define SCROLLBAR_THUMB_STYLE_FLAG_BACKGROUND       (1ULL << 10)
#define SCROLLBAR_THUMB_STYLE_FLAG_BORDER_COLOUR    (1ULL << 11)

typedef struct StylesheetScrollThumbStyle {
    uint16 styleFlags; // Only used in css parser
    uint8 thumbMinLength;
    uint8 thumbThickness;
    uint8 thumbBorderTop, thumbBorderBottom, thumbBorderLeft, thumbBorderRight;
    uint8 thumbBorderRadiusTl, thumbBorderRadiusTr, thumbBorderRadiusBl, thumbBorderRadiusBr;
    uint8 thumbBackgroundR, thumbBackgroundG, thumbBackgroundB, thumbBackgroundA;
    uint8 thumbBorderR, thumbBorderG, thumbBorderB, thumbBorderA, thumbBorderHairlineFlags;
} StylesheetScrollThumbStyle;

typedef struct Stylesheet_Scrollbar_Style
{
    StylesheetScrollThumbStyle baseThumb;
    StylesheetScrollThumbStyle hoverThumb;
    StylesheetScrollThumbStyle pressThumb;
    uint8 trackPadTop, trackPadBottom, trackPadLeft, trackPadRight;
    uint8 trackBorderTop, trackBorderBottom, trackBorderLeft, trackBorderRight, trackBorderHairlineFlags;
    uint8 trackBorderRadiusTl, trackBorderRadiusTr, trackBorderRadiusBl, trackBorderRadiusBr;
    uint8 trackBackgroundR, trackBackgroundG, trackBackgroundB, trackBackgroundA;
    uint8 trackBorderR, trackBorderG, trackBorderB, trackBorderA;
} Stylesheet_Scrollbar_Style;

typedef struct Stylesheet
{
    Array items;
    Array variables;
    Array fonts;
    Array fontJobs;
    LinearStringmap classIndexMap; // Maps class (str) -> item index
    LinearStringmap idIndexMap;    // Maps id    (str) -> item index
    LinearStringmap fontNameIndexMap;
    Stylesheet_Scrollbar_Style scrollbarStyle;
} Stylesheet;

typedef struct StyleTextRef
{
    uint32 tokenIndex;
    uint32 srcIndex;
    uint32 len;
} StyleTextRef;

typedef struct Stylesheet_FontLoadJob
{
    Stylesheet* stylesheet;
    int fontIdx;
    float dpiScale;
} Stylesheet_FontLoadJob;

typedef struct Stylesheet_FontLoaderJobBatch
{
    Stylesheet_FontLoadJob* jobs;
    int start;
    int end;
} Stylesheet_FontLoaderJobBatch;
