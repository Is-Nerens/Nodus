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
    int nextVariationIndex;
    int screenQueryIndex;
    int hoverPseudoItemIndex;
    int pressPseudoItemIndex;
    int focusPseudoItemIndex;
    int imageHandle;
    uint16 preferredWidth, preferredHeight;
    uint16 minWidth, maxWidth, minHeight, maxHeight;
    int16 left, right, top, bottom;
    uint16 layoutFlags;
    uint8 gap, padTop, padBottom, padLeft, padRight;
    uint8 borderTop, borderBottom, borderLeft, borderRight;
    uint8 borderHairlineFlags;
    uint8 borderRadiusTl, borderRadiusTr, borderRadiusBl, borderRadiusBr;
    uint8 backgroundR, backgroundG, backgroundB;
    uint8 borderR, borderG, borderB;
    uint8 textR, textG, textB;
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
} StyleItem;

typedef struct StylesheetVariable
{
    enum StylesheetVariableDtype type;
    int value;
    int nextVariationIndex;
    int screenQueryIndex;
} StylesheetVariable;

typedef struct StylesheetScreenQuery
{
    StylesheetToken comparator;
    int screenWidth;
} StylesheetScreenQuery;

typedef struct Stylesheet_Scrollbar_Style
{
    bool overlay;
    uint8 thumbMinLength;
    uint8 thumbThickness;
    uint8 thumbBorderTop, thumbBorderBottom, thumbBorderLeft, thumbBorderRight;
    uint8 thumbBorderRadiusTl, thumbBorderRadiusTr, thumbBorderRadiusBl, thumbBorderRadiusBr;
    uint8 thumbBackgroundR, thumbBackgroundG, thumbBackgroundB, thumbBackgroundA;
    uint8 thumbBorderR, thumbBorderG, thumbBorderB, thumbBorderA, thumbBorderHairlineFlags;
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
    Array screenQueries;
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
