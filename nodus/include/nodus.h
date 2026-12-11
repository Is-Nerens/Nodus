#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// --------------------
// --- Import Macro ---
// --------------------
#if defined(_WIN64)
    #define _IMPORT __declspec(dllimport)
#elif defined(__APPLE__) || defined(__linux__)
    #define _IMPORT __attribute__((visibility("default")))
#else
    #define _IMPORT
#endif

#ifdef __cplusplus
extern "C" {
#endif

// ----------------------------
// --- Opaque Node Pointers ---
// ----------------------------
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

// -----------------------------
// --- Node Type Definitions ---
// -----------------------------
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

/* Node type definitions */
typedef struct NuBaseReadonly
{
    uint16_t preferredWidth, preferredHeight;
    uint16_t minWidth, maxWidth;
    uint16_t minHeight, maxHeight;
    int16_t left, right, top, bottom;
    uint8_t gap;
    uint8_t padTop, padBottom, padLeft, padRight;
    uint8_t borderTop, borderBottom, borderLeft, borderRight;
    uint8_t borderRadiusTl, borderRadiusTr;
    uint8_t borderRadiusBl, borderRadiusBr;
    uint8_t backgroundR, backgroundG, backgroundB;
    uint8_t borderR, borderG, borderB;
} NuBaseReadonly;

typedef struct NuColor
{
    uint8_t r, g, b, a;
} NuColor;

typedef struct NuTextDimensions {
    float width;
    float height;
} NuTextDimensions;

typedef enum NuEventType
{
    NU_EVENT_ON_CLICK,
    NU_EVENT_ON_MOUSE_DOWN,
    NU_EVENT_ON_MOUSE_UP,
    NU_EVENT_ON_SCROLL,
    NU_EVENT_ON_MOUSE_IN,
    NU_EVENT_ON_MOUSE_OUT,
    NU_EVENT_ON_INPUT_FOCUS,
    NU_EVENT_ON_INPUT_DEFOCUS,
    NU_EVENT_ON_INPUT_CHANGED,
    NU_EVENT_ON_RESIZE,
    NU_EVENT_ON_MOUSE_DOWN_OUTSIDE,
    NU_EVENT_ON_MOUSE_UP_OUTSIDE,
    NU_EVENT_ON_MOUSE_MOVED,
    NU_EVENT_ON_MOUSE_WHEEL,
    NU_EVENT_ON_KEY_DOWN,
    NU_EVENT_ON_KEY_UP,
    NU_EVENT_ON_TYPE,
    NU_EVENT_ON_GAMEPAD_CONNECT,
    NU_EVENT_ON_GAMEPAD_DISCONNECT
} NuEventType;

typedef enum NuKeycode
{
    NU_KEY_UNKNOWN = 0,
    NU_KEY_SPACE = 32,
    NU_KEY_APOSTROPHE = 39,
    NU_KEY_COMMA = 44,
    NU_KEY_MINUS = 45,
    NU_KEY_PERIOD = 46,
    NU_KEY_SLASH = 47,
    NU_KEY_0 = 48,
    NU_KEY_1 = 49,
    NU_KEY_2 = 50,
    NU_KEY_3 = 51,
    NU_KEY_4 = 52,
    NU_KEY_5 = 53,
    NU_KEY_6 = 54,
    NU_KEY_7 = 55,
    NU_KEY_8 = 56,
    NU_KEY_9 = 57,
    NU_KEY_SEMICOLON = 59,
    NU_KEY_EQUALS = 61,
    NU_KEY_A = 97,
    NU_KEY_B = 98,
    NU_KEY_C = 99,
    NU_KEY_D = 100,
    NU_KEY_E = 101,
    NU_KEY_F = 102,
    NU_KEY_G = 103,
    NU_KEY_H = 104,
    NU_KEY_I = 105,
    NU_KEY_J = 106,
    NU_KEY_K = 107,
    NU_KEY_L = 108,
    NU_KEY_M = 109,
    NU_KEY_N = 110,
    NU_KEY_O = 111,
    NU_KEY_P = 112,
    NU_KEY_Q = 113,
    NU_KEY_R = 114,
    NU_KEY_S = 115,
    NU_KEY_T = 116,
    NU_KEY_U = 117,
    NU_KEY_V = 118,
    NU_KEY_W = 119,
    NU_KEY_X = 120,
    NU_KEY_Y = 121,
    NU_KEY_Z = 122,
    NU_KEY_LEFT_BRACKET = 91,
    NU_KEY_BACKSLASH = 92,
    NU_KEY_RIGHT_BRACKET = 93,
    NU_KEY_GRAVE = 96,
    NU_KEY_ESCAPE = 27,
    NU_KEY_ENTER = 13,
    NU_KEY_TAB = 9,
    NU_KEY_BACKSPACE = 8,
    NU_KEY_DELETE = 127,
    NU_KEY_CLEAR = 0x4000009cu,
    NU_KEY_UP = 0x40000052u,        // 1073741906
    NU_KEY_DOWN = 0x40000051u,      // 1073741905
    NU_KEY_LEFT = 0x40000050u,      // 1073741904
    NU_KEY_RIGHT = 0x4000004fu,     // 1073741903
    NU_KEY_HOME = 0x4000004au,      // 1073741898
    NU_KEY_END = 0x4000004du,       // 1073741901
    NU_KEY_PAGE_UP = 0x4000004bu,   // 1073741899
    NU_KEY_PAGE_DOWN = 0x4000004eu, // 1073741902
    NU_KEY_INSERT = 0x40000049u,    // 1073741897
    NU_KEY_LEFT_SHIFT = 0x400000e1u,   // 1073742049
    NU_KEY_LEFT_CTRL = 0x400000e0u,    // 1073742048
    NU_KEY_LEFT_ALT = 0x400000e2u,     // 1073742050
    NU_KEY_LEFT_GUI = 0x400000e3u,     // 1073742051
    NU_KEY_RIGHT_SHIFT = 0x400000e5u,  // 1073742053
    NU_KEY_RIGHT_CTRL = 0x400000e4u,   // 1073742052
    NU_KEY_RIGHT_ALT = 0x400000e6u,    // 1073742054
    NU_KEY_RIGHT_GUI = 0x400000e7u,    // 1073742055
    NU_KEY_CAPS_LOCK = 0x40000039u,    // 1073741881
    NU_KEY_NUM_LOCK = 0x40000053u,     // 1073741907
    NU_KEY_SCROLL_LOCK = 0x40000047u,  // 1073741895
    NU_KEY_KP_0 = 0x40000062u,         // 1073741922
    NU_KEY_KP_1 = 0x40000059u,         // 1073741913
    NU_KEY_KP_2 = 0x4000005au,         // 1073741914
    NU_KEY_KP_3 = 0x4000005bu,         // 1073741915
    NU_KEY_KP_4 = 0x4000005cu,         // 1073741916
    NU_KEY_KP_5 = 0x4000005du,         // 1073741917
    NU_KEY_KP_6 = 0x4000005eu,         // 1073741918
    NU_KEY_KP_7 = 0x4000005fu,         // 1073741919
    NU_KEY_KP_8 = 0x40000060u,         // 1073741920
    NU_KEY_KP_9 = 0x40000061u,         // 1073741921
    NU_KEY_KP_PERIOD = 0x40000063u,    // 1073741923
    NU_KEY_KP_DIVIDE = 0x40000054u,    // 1073741908
    NU_KEY_KP_MULTIPLY = 0x40000055u,  // 1073741909
    NU_KEY_KP_MINUS = 0x40000056u,     // 1073741910
    NU_KEY_KP_PLUS = 0x40000057u,      // 1073741911
    NU_KEY_KP_ENTER = 0x40000058u,     // 1073741912
    NU_KEY_KP_EQUALS = 0x40000067u,    // 1073741927
    NU_KEY_KP_COMMA = 0x40000085u,     // 1073741957
    NU_KEY_KP_SPACE = 0x400000cdu,     // 1073742029
    NU_KEY_F1 = 0x4000003au,   // 1073741882
    NU_KEY_F2 = 0x4000003bu,   // 1073741883
    NU_KEY_F3 = 0x4000003cu,   // 1073741884
    NU_KEY_F4 = 0x4000003du,   // 1073741885
    NU_KEY_F5 = 0x4000003eu,   // 1073741886
    NU_KEY_F6 = 0x4000003fu,   // 1073741887
    NU_KEY_F7 = 0x40000040u,   // 1073741888
    NU_KEY_F8 = 0x40000041u,   // 1073741889
    NU_KEY_F9 = 0x40000042u,   // 1073741890
    NU_KEY_F10 = 0x40000043u,  // 1073741891
    NU_KEY_F11 = 0x40000044u,  // 1073741892
    NU_KEY_F12 = 0x40000045u,  // 1073741893
    NU_KEY_F13 = 0x40000068u,  // 1073741928
    NU_KEY_F14 = 0x40000069u,  // 1073741929
    NU_KEY_F15 = 0x4000006au,  // 1073741930
    NU_KEY_F16 = 0x4000006bu,  // 1073741931
    NU_KEY_F17 = 0x4000006cu,  // 1073741932
    NU_KEY_F18 = 0x4000006du,  // 1073741933
    NU_KEY_F19 = 0x4000006eu,  // 1073741934
    NU_KEY_F20 = 0x4000006fu,  // 1073741935
    NU_KEY_F21 = 0x40000070u,  // 1073741936
    NU_KEY_F22 = 0x40000071u,  // 1073741937
    NU_KEY_F23 = 0x40000072u,  // 1073741938
    NU_KEY_F24 = 0x40000073u,  // 1073741939
    NU_KEY_PRINT_SCREEN = 0x40000046u,  // 1073741894
    NU_KEY_PAUSE = 0x40000048u,        // 1073741896
    NU_KEY_APPLICATION = 0x40000065u,   // 1073741925
    NU_KEY_POWER = 0x40000066u,        // 1073741926
    NU_KEY_EXECUTE = 0x40000074u,      // 1073741940
    NU_KEY_HELP = 0x40000075u,         // 1073741941
    NU_KEY_MENU = 0x40000076u,         // 1073741942
    NU_KEY_SELECT = 0x40000077u,       // 1073741943
    NU_KEY_STOP = 0x40000078u,         // 1073741944
    NU_KEY_AGAIN = 0x40000079u,        // 1073741945
    NU_KEY_UNDO = 0x4000007au,         // 1073741946
    NU_KEY_CUT = 0x4000007bu,          // 1073741947
    NU_KEY_COPY = 0x4000007cu,         // 1073741948
    NU_KEY_PASTE = 0x4000007du,        // 1073741949
    NU_KEY_FIND = 0x4000007eu,         // 1073741950
    NU_KEY_MUTE = 0x4000007fu,         // 1073741951
    NU_KEY_VOLUME_UP = 0x40000080u,    // 1073741952
    NU_KEY_VOLUME_DOWN = 0x40000081u,  // 1073741953
    NU_KEY_AUDIO_NEXT = 0x4000010bu,   // 1073742091
    NU_KEY_AUDIO_PREV = 0x4000010cu,   // 1073742092
    NU_KEY_AUDIO_STOP = 0x4000010du,   // 1073742093
    NU_KEY_AUDIO_PLAY = 0x40000106u,   // 1073742086
    NU_KEY_AUDIO_MUTE = 0x4000007fu,   // 1073741951
    NU_KEY_AUDIO_VOLUME_UP = 0x40000080u,   // 1073741952
    NU_KEY_AUDIO_VOLUME_DOWN = 0x40000081u, // 1073741953
    NU_KEY_AC_SEARCH = 0x40000118u,    // 1073742104
    NU_KEY_AC_HOME = 0x40000119u,      // 1073742105
    NU_KEY_AC_BACK = 0x4000011au,      // 1073742106
    NU_KEY_AC_FORWARD = 0x4000011bu,   // 1073742107
    NU_KEY_AC_STOP = 0x4000011cu,      // 1073742108
    NU_KEY_AC_REFRESH = 0x4000011du,   // 1073742109
    NU_KEY_AC_BOOKMARKS = 0x4000011eu, // 1073742110
} NuKeycode;

typedef enum NuGamepadcode
{
    NU_GAMEPAD_BUTTON_SOUTH         = 0,
    NU_GAMEPAD_BUTTON_EAST          = 1,
    NU_GAMEPAD_BUTTON_WEST          = 2,
    NU_GAMEPAD_BUTTON_NORTH         = 3,
    NU_GAMEPAD_BUTTON_BACK          = 4,
    NU_GAMEPAD_BUTTON_GUIDE         = 5,
    NU_GAMEPAD_BUTTON_START         = 6,
    NU_GAMEPAD_BUTTON_LEFTSHOULDER  = 9,
    NU_GAMEPAD_BUTTON_RIGHTSHOULDER = 10,
    NU_GAMEPAD_BUTTON_DPAD_UP       = 11,
    NU_GAMEPAD_BUTTON_DPAD_DOWN     = 12,
    NU_GAMEPAD_BUTTON_DPAD_LEFT     = 13,
    NU_GAMEPAD_BUTTON_DPAD_RIGHT    = 14,
    NU_GAMEPAD_BUTTON_MISC1         = 15,
    NU_GAMEPAD_BUTTON_PADDLE1       = 16,
    NU_GAMEPAD_BUTTON_PADDLE2       = 17,
    NU_GAMEPAD_BUTTON_PADDLE3       = 18,
    NU_GAMEPAD_BUTTON_TOUCHPAD      = 20,
    NU_GAMEPAD_AXIS_TRIGGERLEFT     = 4,
    NU_GAMEPAD_AXIS_TRIGGERRIGHT    = 5,
} NuGamepadcode;

typedef enum NuMouseCode
{
    NU_MOUSE_LEFT,
    NU_MOUSE_RIGHT,
    NU_MOUSE_MIDDLE
} NuMousecode;

// ------------------------
// --- Stylesheet Enums ---
// ------------------------
enum NuStyleDirValue
{
    NU_STYLE_DIR_HORIZONTAL,
    NU_STYLE_DIR_VERTICAL
};

enum NuStyleGrowValue
{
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

enum NuStyleOverflowHorizontalValue
{
    NU_STYLE_OVERFLOW_HORIZONTAL_SCROLL,
    NU_STYLE_OVERFLOW_HORIZONTAL_SCROLL_OVERLAY,
    NU_STYLE_OVERFLOW_HORIZONTAL_HIDDEN,
    NU_STYLE_OVERFLOW_HORIZONTAL_VISIBLE,
};

enum NuStylePositionValue
{
    NU_STYLE_POSITION_RELATIVE,
    NU_STYLE_POSITION_ABSOLUTE
};

enum NuStyleAlignValue
{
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

// ---------------------
// --- Event Structs ---
// ---------------------
typedef struct NuEventInfoMouse
{
    int mouseBtn;
    int mouseX, mouseY;
    float deltaX, deltaY;
    float wheelDelta;
} NuEventInfoMouse;

typedef struct NuEventInfoInput
{
    char text[5];
} NuEventInfoInput;

typedef struct NuEventInfoGamepad
{
    uint8_t gamepadID;
} NuEventInfoGamepad;

typedef struct NuEventInfoKeypress
{
    NuKeycode keycode;
    bool repeat;
} NuEventInfoKeypress;

typedef struct NuEventInfoType
{
    char text[5];
} NuEventInfoType;

typedef struct NuEventInfoResize
{
    float prevWidth, prevHeight;
    float width, height;
} NuEventInfoResize;

typedef struct NuEvent
{
    NuNode* node;
    NuEventInfoMouse mouse;
    NuEventInfoInput input;
    NuEventInfoKeypress keypress;
    NuEventInfoType type;
    NuEventInfoResize resize;
    NuEventType eventType;
} NuEvent;

// ----------------------
// --- Canvas Structs ---
// ----------------------
typedef enum NuCanvasRenderType {
    NU_CANVAS_TYPE_UNBUFFERED,
    NU_CANVAS_TYPE_BUFFERED_NO_MSAA,
    NU_CANVAS_TYPE_BUFFERED_MSAA_4X,
} NuCanvasRenderType;

// ----------------------------
// --- Callback Definitions ---
// ----------------------------
typedef void (*NuEventCallback)(NuEvent event, void* args);
typedef void (*NuCallback)(void* args);
typedef void (*NuWidgetCreateCallback)(NuNode* root, int widgetID, void* args);
typedef void (*NuWidgetUpdateCallback)(NuNode* root, void* args, const NuEvent* event);

// ---------------------
// --- App Functions ---
// ---------------------
typedef struct {
    const char* xmlPath;
    const char* cssPath;
    NuCallback InitCallback;
    NuCallback QuitCallback;
    void* InitArgs;
    void* QuitArgs;
} NuConfig;
_IMPORT int NU_CREATE_GUI(NuConfig* config);
_IMPORT int NU_ADD_TIMER(uint32_t intervalMs, NuCallback callback, void* args);
_IMPORT void NU_REMOVE_TIMER(int timer);
_IMPORT void NU_SET_FRAME_CALLBACK(NuCallback callback, void* args);
_IMPORT void NU_REMOVE_FRAME_CALLBACK();
_IMPORT void NU_CLEAR_ERRORS(void);
_IMPORT const char* NU_GET_NEXT_ERROR(void);

// ------------------------
// --- Cursor Functions ---
// ------------------------
_IMPORT void NU_SET_CURSOR_DEFAULT(void);
_IMPORT void NU_SET_CURSOR_POINTER(void);
_IMPORT void NU_SET_CURSOR_TEXT(void);
_IMPORT void NU_SET_CURSOR_WAIT(void);
_IMPORT void NU_SET_CURSOR_CROSSHAIR(void);
_IMPORT void NU_SET_CURSOR_MOVE(void);
_IMPORT void NU_SET_CURSOR_NS_RESIZE(void);
_IMPORT void NU_SET_CURSOR_EW_RESIZE(void);
_IMPORT void NU_SET_CURSOR_NWSE_RESIZE(void);
_IMPORT void NU_SET_CURSOR_NESW_RESIZE(void);

// -----------------------------
// --- Input Query Functions ---
// -----------------------------
_IMPORT bool NU_MOUSE_DOWN(NuMousecode mousecode);
_IMPORT bool NU_MOUSE_UP(NuMousecode mousecode);
_IMPORT bool NU_MOUSE_PRESSED(NuMousecode mousecode);
_IMPORT bool NU_KEY_PRESSED(NuKeycode keycode);
_IMPORT bool NU_GAMEPAD_PRESSED(uint8_t gamepadID, NuGamepadcode gamepadcode);
_IMPORT void NU_GAMEPAD_L_STICK(uint8_t gamepadID, float* x, float* y);
_IMPORT void NU_GAMEPAD_R_STICK(uint8_t gamepadID, float* x, float* y);
_IMPORT float NU_GAMEPAD_L_TRIGGER(uint8_t gamepadID);
_IMPORT float NU_GAMEPAD_R_TRIGGER(uint8_t gamepadID);


// -----------------------
// --- Style Functions ---
// -----------------------

// Special Functions
_IMPORT void NU_SET_CLASS(NuNode* node, const char* class);
_IMPORT void NU_REMOVE_CLASS(NuNode* node);
_IMPORT void NU_LOAD_FONT(const char* name, int size, int weight, const char* filepathTTF);
_IMPORT bool NU_UNLOAD_IMAGE(const char* filepath);

// Class Style Getter / Creators
_IMPORT int NU_CLASS_STYLE(const char* class);
_IMPORT int NU_CLASS_HOVER_STYLE(int classStyleID);
_IMPORT int NU_CLASS_PRESS_STYLE(int classStyleID);
_IMPORT int NU_CLASS_FOCUS_STYLE(int classStyleID);

// Node Type Style Getters
_IMPORT int NU_DEFAULT_STYLE();
_IMPORT int NU_WINDOW_TYPE_STYLE();
_IMPORT int NU_WINDOW_TYPE_HOVER_STYLE();
_IMPORT int NU_WINDOW_TYPE_PRESS_STYLE();
_IMPORT int NU_BOX_TYPE_STYLE();
_IMPORT int NU_BOX_TYPE_HOVER_STYLE();
_IMPORT int NU_BOX_TYPE_PRESS_STYLE();
_IMPORT int NU_BUTTON_TYPE_STYLE();
_IMPORT int NU_BUTTON_TYPE_HOVER_STYLE();
_IMPORT int NU_BUTTON_TYPE_PRESS_STYLE();
_IMPORT int NU_INPUT_TYPE_STYLE();
_IMPORT int NU_INPUT_TYPE_HOVER_STYLE();
_IMPORT int NU_INPUT_TYPE_PRESS_STYLE();
_IMPORT int NU_INPUT_TYPE_FOCUS_STYLE();
_IMPORT int NU_CANVAS_TYPE_STYLE();
_IMPORT int NU_CANVAS_TYPE_HOVER_STYLE();
_IMPORT int NU_CANVAS_TYPE_PRESS_STYLE();
_IMPORT int NU_IMAGE_TYPE_STYLE();
_IMPORT int NU_IMAGE_TYPE_HOVER_STYLE();
_IMPORT int NU_IMAGE_TYPE_PRESS_STYLE();
_IMPORT int NU_TABLE_TYPE_STYLE();
_IMPORT int NU_TABLE_TYPE_HOVER_STYLE();
_IMPORT int NU_TABLE_TYPE_PRESS_STYLE();
_IMPORT int NU_THEAD_TYPE_STYLE();
_IMPORT int NU_THEAD_TYPE_HOVER_STYLE();
_IMPORT int NU_THEAD_TYPE_PRESS_STYLE();
_IMPORT int NU_ROW_TYPE_STYLE();
_IMPORT int NU_ROW_TYPE_HOVER_STYLE();
_IMPORT int NU_ROW_TYPE_PRESS_STYLE();
_IMPORT int NU_FRAME_TYPE_STYLE();
_IMPORT int NU_FRAME_TYPE_HOVER_STYLE();
_IMPORT int NU_FRAME_TYPE_PRESS_STYLE();

// Style Modification Functions
_IMPORT void NU_STYLE_DIR(int styleID, enum NuStyleDirValue value);
_IMPORT void NU_STYLE_GROW(int styleID, enum NuStyleGrowValue value);
_IMPORT void NU_STYLE_OVERFLOW_VERTICAL(int styleID, enum NuStyleOverflowVerticalValue value);
_IMPORT void NU_STYLE_OVERFLOW_HORIZONTAL(int styleID, enum NuStyleOverflowHorizontalValue value);
_IMPORT void NU_STYLE_POSITION(int styleID, enum NuStylePositionValue value);
_IMPORT void NU_STYLE_HIDE(int styleID, bool value);
_IMPORT void NU_STYLE_IGNORE_MOUSE(int styleID, bool value);
_IMPORT void NU_STYLE_GAP(int styleID, uint8_t value);
_IMPORT void NU_STYLE_WIDTH(int styleID, uint16_t value);
_IMPORT void NU_STYLE_MIN_GROW_WIDTH(int styleID, uint16_t value);
_IMPORT void NU_STYLE_MAX_GROW_WIDTH(int styleID, uint16_t value);
_IMPORT void NU_STYLE_HEIGHT(int styleID, uint16_t value);
_IMPORT void NU_STYLE_MIN_GROW_HEIGHT(int styleID, uint16_t value);
_IMPORT void NU_STYLE_MAX_GROW_HEIGHT(int styleID, uint16_t value);
_IMPORT void NU_STYLE_ALIGN_HORIZONTAL(int styleID, enum NuStyleAlignValue value);
_IMPORT void NU_STYLE_ALIGN_VERTICAL(int styleID, enum NuStyleAlignValue value);
_IMPORT void NU_STYLE_TEXT_ALIGN_HORIZONTAL(int styleID, enum NuStyleAlignValue value);
_IMPORT void NU_STYLE_TEXT_ALIGN_VERTICAL(int styleID, enum NuStyleAlignValue value);
_IMPORT void NU_STYLE_TEXT_OVERFLOW_ELLIPSES(int styleID, bool value);
_IMPORT void NU_STYLE_LEFT(int styleID, int16_t value);
_IMPORT void NU_STYLE_RIGHT(int styleID, int16_t value);
_IMPORT void NU_STYLE_TOP(int styleID, int16_t value);
_IMPORT void NU_STYLE_BOTTOM(int styleID, int16_t value);
_IMPORT void NU_STYLE_BACKGROUND(int styleID, NuColor color);
_IMPORT void NU_STYLE_BACKGROUND_NONE(int styleID);
_IMPORT void NU_STYLE_BORDER_COLOR(int styleID, NuColor color);
_IMPORT void NU_STYLE_TEXT_COLOR(int styleID, NuColor color);
_IMPORT void NU_STYLE_BORDER(int styleID, uint8_t value);
_IMPORT void NU_STYLE_BORDER_HAIRLINE(int styleID);
_IMPORT void NU_STYLE_BORDER_TOP(int styleID, uint8_t value);
_IMPORT void NU_STYLE_BORDER_TOP_HAIRLINE(int styleID);
_IMPORT void NU_STYLE_BORDER_BOTTOM(int styleID, uint8_t value);
_IMPORT void NU_STYLE_BORDER_BOTTOM_HAIRLINE(int styleID);
_IMPORT void NU_STYLE_BORDER_LEFT(int styleID, uint8_t value);
_IMPORT void NU_STYLE_BORDER_LEFT_HAIRLINE(int styleID);
_IMPORT void NU_STYLE_BORDER_RIGHT(int styleID, uint8_t value);
_IMPORT void NU_STYLE_BORDER_RIGHT_HAIRLINE(int styleID);
_IMPORT void NU_STYLE_BORDER_RADIUS(int styleID, uint8_t value);
_IMPORT void NU_STYLE_BORDER_RADIUS_TOP_LEFT(int styleID, uint8_t value);
_IMPORT void NU_STYLE_BORDER_RADIUS_TOP_RIGHT(int styleID, uint8_t value);
_IMPORT void NU_STYLE_BORDER_RADIUS_BOTTOM_LEFT(int styleID, uint8_t value);
_IMPORT void NU_STYLE_BORDER_RADIUS_BOTTOM_RIGHT(int styleID, uint8_t value);
_IMPORT void NU_STYLE_PADDING(int styleID, uint8_t value);
_IMPORT void NU_STYLE_PADDING_TOP(int styleID, uint8_t value);
_IMPORT void NU_STYLE_PADDING_BOTTOM(int styleID, uint8_t value);
_IMPORT void NU_STYLE_PADDING_LEFT(int styleID, uint8_t value);
_IMPORT void NU_STYLE_PADDING_RIGHT(int styleID, uint8_t value);
_IMPORT void NU_STYLE_FONT(int styleID, const char* name);
_IMPORT void NU_STYLE_BOX_SHADOW(int styleID, int8_t offsetX, int8_t offsetY, uint8_t blur, int8_t spread, NuColor color);
_IMPORT void NU_STYLE_BOX_SHADOW_NONE(int styleID);
_IMPORT void NU_STYLE_IMAGE_SOURCE(int styleID, const char* filepath);
_IMPORT void NU_STYLE_WIDTH_IMAGE_PIXELS(int styleID);
_IMPORT void NU_STYLE_HEIGHT_IMAGE_PIXELS(int styleID);
_IMPORT void NU_STYLE_WIDTH_IMAGE_AUTHORED(int styleID);
_IMPORT void NU_STYLE_HEIGHT_IMAGE_AUTHORED(int styleID);
_IMPORT void NU_STYLE_WIDTH_IMAGE_PIXELS(int styleID);
_IMPORT void NU_STYLE_AUTHORED_SCALE(int styleID, float value);
_IMPORT void NU_STYLE_WIDTH_ASPECT(int styleID);
_IMPORT void NU_STYLE_HEIGHT_ASPECT(int styleID);
_IMPORT void NU_STYLE_IMAGE_REPEAT(int styleID, enum NuStyleImageRepeatValue value);
_IMPORT void NU_STYLE_IMAGE_FILTER(int styleID, enum NuStyleImageFilterValue value);

// Scrollbar Thumb Style Functions
_IMPORT void NU_SCROLLBAR_THUMB_MIN_LENGTH(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_HOVER_MIN_LENGTH(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_PRESS_MIN_LENGTH(uint8_t value);
//---
_IMPORT void NU_SCROLLBAR_THUMB_THICKNESS(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_HOVER_THICKNESS(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_PRESS_THICKNESS(uint8_t value);
//---
_IMPORT void NU_SCROLLBAR_THUMB_BORDER(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER(uint8_t value);
//---
_IMPORT void NU_SCROLLBAR_THUMB_BORDER_TOP(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_TOP(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_TOP(uint8_t value);
//---
_IMPORT void NU_SCROLLBAR_THUMB_BORDER_BOTTOM(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_BOTTOM(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_BOTTOM(uint8_t value);
//---
_IMPORT void NU_SCROLLBAR_THUMB_BORDER_LEFT(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_LEFT(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_LEFT(uint8_t value);
//---
_IMPORT void NU_SCROLLBAR_THUMB_BORDER_RIGHT(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_RIGHT(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_RIGHT(uint8_t value);
//---
_IMPORT void NU_SCROLLBAR_THUMB_BORDER_RADIUS(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_RADIUS(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_RADIUS(uint8_t value);
//---
_IMPORT void NU_SCROLLBAR_THUMB_BORDER_RADIUS_TOP_LEFT(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_RADIUS_TOP_LEFT(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_RADIUS_TOP_LEFT(uint8_t value);
//---
_IMPORT void NU_SCROLLBAR_THUMB_BORDER_RADIUS_TOP_RIGHT(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_RADIUS_TOP_RIGHT(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_RADIUS_TOP_RIGHT(uint8_t value);
//---
_IMPORT void NU_SCROLLBAR_THUMB_BORDER_RADIUS_BOTTOM_LEFT(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_RADIUS_BOTTOM_LEFT(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_RADIUS_BOTTOM_LEFT(uint8_t value);
//---
_IMPORT void NU_SCROLLBAR_THUMB_BORDER_RADIUS_BOTTOM_RIGHT(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_RADIUS_BOTTOM_RIGHT(uint8_t value);
_IMPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_RADIUS_BOTTOM_RIGHT(uint8_t value);
//---
_IMPORT void NU_SCROLLBAR_THUMB_BACKGROUND(NuColor color);
_IMPORT void NU_SCROLLBAR_THUMB_HOVER_BACKGROUND(NuColor color);
_IMPORT void NU_SCROLLBAR_THUMB_PRESS_BACKGROUND(NuColor color);
//---
_IMPORT void NU_SCROLLBAR_THUMB_BORDER_COLOR(NuColor color);
_IMPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_COLOR(NuColor color);
_IMPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_COLOR(NuColor color);

// Scrollbar Track Style Functions
_IMPORT void NU_SCROLLBAR_TRACK_PADDING(uint8_t value);
_IMPORT void NU_SCROLLBAR_TRACK_PADDING_TOP(uint8_t value);
_IMPORT void NU_SCROLLBAR_TRACK_PADDING_BOTTOM(uint8_t value);
_IMPORT void NU_SCROLLBAR_TRACK_PADDING_LEFT(uint8_t value);
_IMPORT void NU_SCROLLBAR_TRACK_PADDING_RIGHT(uint8_t value);
_IMPORT void NU_SCROLLBAR_TRACK_BORDER_TOP(uint8_t value);
_IMPORT void NU_SCROLLBAR_TRACK_BORDER_BOTTOM(uint8_t value);
_IMPORT void NU_SCROLLBAR_TRACK_BORDER_LEFT(uint8_t value);
_IMPORT void NU_SCROLLBAR_TRACK_BORDER_RIGHT(uint8_t value);
_IMPORT void NU_SCROLLBAR_TRACK_BORDER_RADIUS(uint8_t value);
_IMPORT void NU_SCROLLBAR_TRACK_BORDER_RADIUS_TOP_LEFT(uint8_t value);
_IMPORT void NU_SCROLLBAR_TRACK_BORDER_RADIUS_TOP_RIGHT(uint8_t value);
_IMPORT void NU_SCROLLBAR_TRACK_BORDER_RADIUS_BOTTOM_LEFT(uint8_t value);
_IMPORT void NU_SCROLLBAR_TRACK_BORDER_RADIUS_BOTTOM_RIGHT(uint8_t value);
_IMPORT void NU_SCROLLBAR_TRACK_BACKGROUND(NuColor color);
_IMPORT void NU_SCROLLBAR_TRACK_BORDER_COLOR(NuColor color);

// --------------------------------
// --- Node Retrieval Functions ---
// --------------------------------
_IMPORT NuWindow* NU_ROOT_NODE();
_IMPORT NuNode* NU_HOVERED_NODE();
_IMPORT NuNode* NU_NODE_WITH_ID(const char* id);
_IMPORT NuNode* NU_FIRST_DESCENDENT_WITH_CLASS(const NuNode* node, const char* class);
_IMPORT NuNode* NU_FIRST_DESCENDENT_WITH_TYPE(const NuNode* node, uint8_t type);

// --------------------------------
// --- Node Traversal Functions ---
// --------------------------------
/** Returns the parent of a node. */
_IMPORT NuNode* NU_PARENT(const NuNode* node);
/**
 * Returns the child of a node at a given index.
 * The return value will be NULL if the child does not exist.
 */
_IMPORT NuNode* NU_CHILD(const NuNode* node, uint32_t childIndex);
/**
 * Returns the next adjacent sibling of a node within its parent.
 * The return value will be NULL if the next sibling does not exist.
 */
_IMPORT NuNode* NU_NEXT_SIBLING(const NuNode* node);
/**
 * Returns the previous adjacent sibling of a node within its parent.
 * The return value will be NULL if the previous sibling does not exist.
 */
_IMPORT NuNode* NU_PREVIOUS_SIBLING(const NuNode* node);

// -------------------------------
// --- Node Creation Functions ---
// -------------------------------
/**
 * Creates a window node.
 * It is appended as the last child of parent.
 */
_IMPORT NuWindow* NU_WINDOW(NuNode* parent);

/**
 * Creates a box node.
 * It is appended as the last child of parent.
 */
_IMPORT NuBox* NU_BOX(NuNode* parent);

/**
 * Creates a frame node.
 * It is appended as the last child of parent.
 */
_IMPORT NuFrame* NU_FRAME(NuNode* parent);

/**
 * Creates a button node.
 * It is appended as the last child of parent.
 */
_IMPORT NuButton* NU_BUTTON(NuNode* parent);

/**
 * Creates an input node.
 * It is appended as the last child of parent.
 */
_IMPORT NuInput* NU_INPUT(NuNode* parent);
/**
 * Creates a canvas node.
 * It is appended as the last child of parent.
 */
_IMPORT NuCanvas* NU_CANVAS(NuNode* parent);
/**
 * Creates an image node.
 * It is appended as the last child of parent.
 */
_IMPORT NuImage* NU_IMAGE(NuNode* parent);
/**
 * Creates a table node.
 * It is appended as the last child of parent.
 */
_IMPORT NuTable* NU_TABLE(NuNode* parent);
/**
 * Creates a table header node.
 * It is appended as the last child of parent.
 */
_IMPORT NuThead* NU_THEAD(NuNode* parent);
/**
 * Creates a row node.
 * It is appended as the last child of parent.
 */
_IMPORT NuRow* NU_ROW(NuNode* parent);
/**
 * Deletes a node in place.
 * Maintains the order of siblings.
 */
_IMPORT void NU_DELETE_NODE(NuNode* node);


// Node queries
/**
 * Returns a node's type.
 * e.g. NU_TYPE_WINDOW for a window node.
 */
_IMPORT uint8_t NU_TYPE(const NuNode* node);

/**
 * Returns the number of children that a node has.
 */
_IMPORT uint32_t NU_CHILD_COUNT(const NuNode* node);

/**
 * Returns a boolean indicating the visibility of a node.
 */
_IMPORT bool NU_IS_SHOWN(const NuNode* node);


// ------------------------------
// --- Generic Node Functions ---
// ------------------------------
_IMPORT void NU_BIND_EVENT(NuNode* node, NuEventType event, NuEventCallback callback, void* args, int widgetID);
_IMPORT void NU_UNBIND_EVENT(NuNode* node, NuEventType eventType);
_IMPORT void NU_GET_SCREEN_DIMENSIONS(const NuNode* node, int* screenWidthOut, int* screenHeightOut);
_IMPORT bool NU_DOES_DESCEND(const NuNode* node, const NuNode* ancestor);
_IMPORT void NU_SHIFT_NODE_IN_PARENT(NuNode* node, int index);
_IMPORT void NU_REPARENT_NODE(NuNode* node, NuNode* newParent);
_IMPORT const NuBaseReadonly* NU_BASE_GET(const NuNode* node);

// Node Style Override Functions
_IMPORT void NU_SET_DIR(NuNode* node, enum NuStyleDirValue value);
_IMPORT void NU_SET_GROW(NuNode* node, enum NuStyleGrowValue value);
_IMPORT void NU_SET_OVERFLOW_VERTICAL(NuNode* node, enum NuStyleOverflowVerticalValue value);
_IMPORT void NU_SET_OVERFLOW_HORIZONTAL(NuNode* node, enum NuStyleOverflowHorizontalValue value);
_IMPORT void NU_SET_POSITION(NuNode* node, enum NuStylePositionValue value);
_IMPORT void NU_SET_HIDE(NuNode* node, bool value);
_IMPORT void NU_SET_IGNORE_MOUSE(NuNode* node, bool value);
_IMPORT void NU_SET_GAP(NuNode* node, uint8_t value);
_IMPORT void NU_SET_WIDTH(NuNode* node, uint16_t value);
_IMPORT void NU_SET_MIN_GROW_WIDTH(NuNode* node, uint16_t value);
_IMPORT void NU_SET_MAX_GROW_WIDTH(NuNode* node, uint16_t value);
_IMPORT void NU_SET_HEIGHT(NuNode* node, uint16_t value);
_IMPORT void NU_SET_MIN_GROW_HEIGHT(NuNode* node, uint16_t value);
_IMPORT void NU_SET_MAX_GROW_HEIGHT(NuNode* node, uint16_t value);
_IMPORT void NU_SET_ALIGN_HORIZONTAL(NuNode* node, enum NuStyleAlignValue value);
_IMPORT void NU_SET_ALIGN_VERTICAL(NuNode* node, enum NuStyleAlignValue value);
_IMPORT void NU_SET_TEXT_ALIGN_VERTICAL(NuNode* node, enum NuStyleAlignValue value);
_IMPORT void NU_SET_TEXT_ALIGN_HORIZONTAL(NuNode* node, enum NuStyleAlignValue value);
_IMPORT void NU_SET_TOP(NuNode* node, uint16_t value);
_IMPORT void NU_SET_BOTTOM(NuNode* node, uint16_t value);
_IMPORT void NU_SET_LEFT(NuNode* node, uint16_t value);
_IMPORT void NU_SET_RIGHT(NuNode* node, uint16_t value);
_IMPORT void NU_SET_BACKGROUND(NuNode* node, NuColor color);
_IMPORT void NU_SET_BACKGROUND_NONE(NuNode* node);
_IMPORT void NU_SET_BORDER_COLOR(NuNode* node, NuColor color);
_IMPORT void NU_SET_TEXT_COLOR(NuNode* node, NuColor color);
_IMPORT void NU_SET_BORDER(NuNode* node, uint8_t value);
_IMPORT void NU_SET_BORDER_HAIRLINE(NuNode* node);
_IMPORT void NU_SET_BORDER_TOP(NuNode* node, uint8_t value);
_IMPORT void NU_SET_BORDER_TOP_HAIRLINE(NuNode* node);
_IMPORT void NU_SET_BORDER_BOTTOM(NuNode* node, uint8_t value);
_IMPORT void NU_SET_BORDER_BOTTOM_HAIRLINE(NuNode* node);
_IMPORT void NU_SET_BORDER_LEFT(NuNode* node, uint8_t value);
_IMPORT void NU_SET_BORDER_LEFT_HAIRLINE(NuNode* node);
_IMPORT void NU_SET_BORDER_RIGHT(NuNode* node, uint8_t value);
_IMPORT void NU_SET_BORDER_RIGHT_HAIRLINE(NuNode* node);
_IMPORT void NU_SET_BORDER_RADIUS(NuNode* node, uint8_t value);
_IMPORT void NU_SET_BORDER_RADIUS_TOP_LEFT(NuNode* node, uint8_t value);
_IMPORT void NU_SET_BORDER_RADIUS_TOP_RIGHT(NuNode* node, uint8_t value);
_IMPORT void NU_SET_BORDER_RADIUS_BOTTOM_LEFT(NuNode* node, uint8_t value);
_IMPORT void NU_SET_BORDER_RADIUS_BOTTOM_RIGHT(NuNode* node, uint8_t value);
_IMPORT void NU_SET_PADDING(NuNode* node, uint8_t value);
_IMPORT void NU_SET_PADDING_TOP(NuNode* node, uint8_t value);
_IMPORT void NU_SET_PADDING_BOTTOM(NuNode* node, uint8_t value);
_IMPORT void NU_SET_PADDING_LEFT(NuNode* node, uint8_t value);
_IMPORT void NU_SET_PADDING_RIGHT(NuNode* node, uint8_t value);
_IMPORT void NU_SET_FONT(NuNode* node, const char* name);
_IMPORT void NU_SET_BOX_SHADOW(NuNode* node, int8_t offsetX, int8_t offsetY, uint8_t blur, int8_t spread, NuColor color);
_IMPORT void NU_SET_BOX_SHADOW_NONE(NuNode* node);
_IMPORT void NU_SET_IMAGE_SOURCE(NuImage* imageNode, const char* filepath);
_IMPORT void NU_SET_WIDTH_IMAGE_PIXELS(NuImage* imageNode);
_IMPORT void NU_SET_HEIGHT_IMAGE_PIXELS(NuImage* imageNode);
_IMPORT void NU_SET_WIDTH_IMAGE_AUTHORED(NuImage* imageNode);
_IMPORT void NU_SET_HEIGHT_IMAGE_AUTHORED(NuImage* imageNode);
_IMPORT void NU_SET_AUTHORED_SCALE(NuImage* imageNode, float value);
_IMPORT void NU_SET_WIDTH_ASPECT(NuImage* imageNode);
_IMPORT void NU_SET_HEIGHT_ASPECT(NuImage* imageNode);
_IMPORT void NU_SET_IMAGE_REPEAT(NuImage* imageNode, enum NuStyleImageRepeatValue value);
_IMPORT void NU_SET_IMAGE_FILTER(NuImage* imageNode, enum NuStyleImageFilterValue value);

// Node Style Remove Override Functions
_IMPORT void NU_INHERIT_DIR(NuNode* node);
_IMPORT void NU_INHERIT_GROW(NuNode* node);
_IMPORT void NU_INHERIT_OVERFLOW_VERTICAL(NuNode* node);
_IMPORT void NU_INHERIT_OVERFLOW_HORIZONTAL(NuNode* node);
_IMPORT void NU_INHERIT_POSITION(NuNode* node);
_IMPORT void NU_INHERIT_HIDE(NuNode* node);
_IMPORT void NU_INHERIT_IGNORE_MOUSE(NuNode* node);
_IMPORT void NU_INHERIT_GAP(NuNode* node);
_IMPORT void NU_INHERIT_WIDTH(NuNode* node);
_IMPORT void NU_INHERIT_MIN_WIDTH(NuNode* node);
_IMPORT void NU_INHERIT_MAX_WIDTH(NuNode* node);
_IMPORT void NU_INHERIT_HEIGHT(NuNode* node);
_IMPORT void NU_INHERIT_MIN_HEIGHT(NuNode* node);
_IMPORT void NU_INHERIT_MAX_HEIGHT(NuNode* node);
_IMPORT void NU_INHERIT_ALIGH_HORIZONTAL(NuNode* node);
_IMPORT void NU_INHERIT_ALIGN_VERTICAL(NuNode* node);
_IMPORT void NU_INHERIT_TEXT_ALIGN_HORIZONTAL(NuNode* node);
_IMPORT void NU_INHERIT_TEXT_ALIGN_VERTICAL(NuNode* node);
_IMPORT void NU_INHERIT_TOP(NuNode* node);
_IMPORT void NU_INHERIT_BOTTOM(NuNode* node);
_IMPORT void NU_INHERIT_LEFT(NuNode* node);
_IMPORT void NU_INHERIT_RIGHT(NuNode* node);
_IMPORT void NU_INHERIT_BACKGROUND(NuNode* node);
_IMPORT void NU_INHERIT_BORDER_COLOR(NuNode* node);
_IMPORT void NU_INHEIRT_TEXT_COLOR(NuNode* node);
_IMPORT void NU_INHERIT_BORDER(NuNode* node);
_IMPORT void NU_INHERIT_BORDER_TOP(NuNode* node);
_IMPORT void NU_INHERIT_BORDER_BOTTOM(NuNode* node);
_IMPORT void NU_INHERIT_BORDER_LEFT(NuNode* node);
_IMPORT void NU_INHERIT_BORDER_RIGHT(NuNode* node);
_IMPORT void NU_INHERIT_BORDER_RADIUS(NuNode* node);
_IMPORT void NU_INHERIT_BORDER_RADIUS_TOP_LEFT(NuNode* node);
_IMPORT void NU_INHERIT_BORDER_RADIUS_TOP_RIGHT(NuNode* node);
_IMPORT void NU_INHERIT_BORDER_RADIUS_BOTTOM_LEFT(NuNode* node);
_IMPORT void NU_INHERIT_BORDER_RADIUS_BOTTOM_RIGHT(NuNode* node);
_IMPORT void NU_INHERIT_PADDING(NuNode* node);
_IMPORT void NU_INHERIT_PADDING_TOP(NuNode* node);
_IMPORT void NU_INHERIT_PADDING_BOTTOM(NuNode* node);
_IMPORT void NU_INHERIT_PADDING_LEFT(NuNode* node);
_IMPORT void NU_INHERIT_PADDING_RIGHT(NuNode* node);
_IMPORT void NU_INHERIT_FONT(NuNode* node);
_IMPORT void NU_INHERIT_BOX_SHADOW(NuNode* node);
_IMPORT void NU_INHERIT_IMAGE_SOURCE(NuImage* imageNode);
_IMPORT void NU_INHERIT_IMAGE_WIDTH_DIM(NuImage* imageNode);
_IMPORT void NU_INHERIT_IMAGE_HEIGHT_DIM(NuImage* imageNode);
_IMPORT void NU_INHERIT_AUTHORED_SCALE(NuImage* imageNode);
_IMPORT void NU_INHERIT_WIDTH_ASPECT(NuImage* imageNode);
_IMPORT void NU_INHERIT_HEIGHT_ASPECT(NuImage* imageNode);
_IMPORT void NU_INHERIT_IMAGE_REPEAT(NuImage* imageNode);
_IMPORT void NU_INHERIT_IMAGE_FILTER(NuImage* imageNode);

// ------------------------------------
// --- Node Type Specific Functions ---
// ------------------------------------
_IMPORT void NU_BOX_SET_TEXT_CONTENT(NuBox* box, char* string);
_IMPORT void NU_BUTTON_SET_TEXT_CONTENT(NuButton* button, char* string);
_IMPORT void NU_INPUT_SET_TEXT_CONTENT(NuInput* input, char* string);
_IMPORT void NU_WINDOW_SET_TITLE(NuWindow* window, const char* string);
_IMPORT void NU_WINDOW_SET_FULLSCREEN(NuWindow* window);
_IMPORT void NU_WINDOW_SET_WINDOWED(NuWindow* window);
_IMPORT void NU_INPUT_FOCUS(NuInput* node);
_IMPORT const char* NU_INPUT_GET_TEXT_CONTENT(const NuInput* input);

// ------------------------
// --- Widget Functions ---
// ------------------------
_IMPORT int NU_WIDGET(NuNode* widgetRoot,
    NuWidgetCreateCallback createCB,
    NuWidgetUpdateCallback updateCB,
    void* createCB_Args,
    void* updateCB_Args
);
_IMPORT void NU_WIDGET_UPDATE(int widgetID);
_IMPORT void NU_WIDGET_DELETE(int widgetID, bool deleteRoot);

// ------------------------
// --- Canvas Functions ---
// ------------------------
_IMPORT int NU_CANVAS_CTX(const NuCanvas* canvasNode);
_IMPORT void NU_CANVAS_CLEAR(int contextID);
_IMPORT float NU_CANVAS_WIDTH(int contextID);
_IMPORT float NU_CANVAS_HEIGHT(int contextID);
_IMPORT NuColor NU_COLOR_FROM_HEXCODE(const char* hexcode);
_IMPORT void NU_CANVAS_DRAW_BORDER_RECT(
    int context,
    float x, float y, float w, float h,
    float thickness,
    NuColor borderColor,
    NuColor fillColor
);
_IMPORT void NU_CANVAS_DRAW_TRIANGLE(
    int context,
    float x1, float y1,
    float x2, float y2,
    float x3, float y3,
    float thickness,
    NuColor borderColor,
    NuColor fillColor
);
_IMPORT void NU_CANVAS_DRAW_VLINE(
    int context,
    float x, float y, float height,
    float thickness,
    NuColor color
);
_IMPORT void NU_CANVAS_DRAW_HLINE(
    int context,
    float x, float y, float width,
    float thickness,
    NuColor color
);
_IMPORT void NU_CANVAS_DRAW_LINE(
    int context,
    float x1, float y1, float x2, float y2,
    float thickness,
    NuColor color
);
_IMPORT void NU_CANVAS_DRAW_DASHED_LINE(
    int context,
    float x1, float y1, float x2, float y2,
    float thickness,
    uint8_t* dashPattern,
    uint32_t dashPatternLen,
    NuColor color
);
_IMPORT void NU_CANVAS_SET_FONT(int context, const char* fontName);
_IMPORT void NU_CANVAS_DRAW_TEXT(
    int context,
    float x, float y,
    float wrapWidth,
    NuColor color,
    const char* string
);
_IMPORT NuTextDimensions NU_CANVAS_TEXT_DIMENSIONS(
    int context,
    float wrapWidth,
    const char* string
);
_IMPORT float NU_CANVAS_DRAW_LEN_TEXT(
    int context,
    float x, float y,
    float wrapWidth,
    NuColor color,
    const char* string,
    size_t stringLen
);
_IMPORT float NU_CANVAS_LEN_TEXT_WIDTH(
    int context,
    const char* string,
    size_t stringLen
);
_IMPORT float NU_CANVAS_TEXT_LINE_HEIGHT(int context);


#ifdef __cplusplus
}
#endif
