#pragma once
#include "nu_keycode_enums.h"

#define NU_EVENT_FLAG_ON_CLICK                  (1U << 0)
#define NU_EVENT_FLAG_ON_MOUSE_DOWN             (1U << 1)
#define NU_EVENT_FLAG_ON_MOUSE_UP               (1U << 2)
#define NU_EVENT_FLAG_ON_SCROLL                 (1U << 3)
#define NU_EVENT_FLAG_ON_MOUSE_IN               (1U << 4)
#define NU_EVENT_FLAG_ON_MOUSE_OUT              (1U << 5)
#define NU_EVENT_FLAG_ON_INPUT_FOCUS            (1U << 6)
#define NU_EVENT_FLAG_ON_INPUT_DEFOCUS          (1U << 7)
#define NU_EVENT_FLAG_ON_INPUT_CHANGED          (1U << 8)
#define NU_EVENT_FLAG_ON_RESIZE                 (1U << 9)
#define NU_EVENT_FLAG_ON_MOUSE_DOWN_OUTSIDE     (1U << 10)
#define NU_EVENT_FLAG_ON_MOUSE_UP_OUTSIDE       (1U << 11)
#define NU_EVENT_FLAG_ON_MOUSE_MOVED            (1U << 12)
#define NU_EVENT_FLAG_ON_MOUSE_WHEEL            (1U << 13)
#define NU_EVENT_FLAG_ON_KEY_DOWN               (1U << 14)
#define NU_EVENT_FLAG_ON_KEY_UP                 (1U << 15)
#define NU_EVENT_FLAG_ON_TYPE                   (1U << 16)
#define NU_EVENT_FLAG_ON_GAMEPAD_CONNECT        (1U << 17)
#define NU_EVENT_FLAG_ON_GAMEPAD_DISCONNECT     (1U << 18)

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

typedef struct NuEventInfoMouse
{
    int mouseBtn;
    int mouseX, mouseY;
    float deltaX, deltaY;
    float wheelDelta;
} NuEventInfoMouse;

typedef struct NuEventInfoGamepad
{
    uint8 gamepadID;
} NuEventInfoGamepad;

typedef struct NuEventInfoInput
{
    char text[5];
} NuEventInfoInput;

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
    Node* node;
    NuEventInfoMouse mouse;
    NuEventInfoGamepad gamepad;
    NuEventInfoInput input;
    NuEventInfoKeypress keypress;
    NuEventInfoType type;
    NuEventInfoResize resize;
    NuEventType eventType;
} NuEvent;

typedef void (*NU_EventCallback)(NuEvent event, void* args);

typedef struct NU_EventCallbackInfo
{
    NuEvent event;
    void* args;
    NU_EventCallback callback;
    int widgetID;
    bool using;
} NU_EventCallbackInfo;

typedef struct EventCallbackInfoArray {
    Array callbackInfos;
    Array unusedSlots;
    Array pendingFreeSlots;
    uint32 iterateDepth;
} EventCallbackInfoArray;

typedef struct NodeEventRegistry {
    int32 onClickIndex;
    int32 onMouseDownIndex;
    int32 onMouseUpIndex;
    int32 onScrollIndex;
    int32 onMouseInIndex;
    int32 onMouseOutIndex;
    int32 onFocusIndex;
    int32 onDefocusIndex;
    int32 onInputChangedIndex;
    int32 onResizeIndex;
    int32 onMouseDownOutsideIndex;
    int32 onMouseUpOutsideIndex;
    int32 onMouseMoveIndex;
    int32 onMouseWheelIndex;
    int32 onKeyDownIndex;
    int32 onKeyUpIndex;
    int32 onTypeIndex;
    int32 onGamepadConnectIndex;
    int32 onGamepadDisconnectIndex;
    Node* node;
} NodeEventRegistry;

typedef struct EventSystem {
    EventCallbackInfoArray nonIteratedEvents;
    EventCallbackInfoArray resizeEvents;
    EventCallbackInfoArray mouseDownOutsideEvents;
    EventCallbackInfoArray mouseUpOutsideEvents;
    EventCallbackInfoArray mouseMoveEvents;
    EventCallbackInfoArray mouseWheelEvents;
    EventCallbackInfoArray keyDownEvents;
    EventCallbackInfoArray keyUpEvents;
    EventCallbackInfoArray typeEvents;
    EventCallbackInfoArray gamepadConnectEvents;
    EventCallbackInfoArray gamepadDisconnectEvents;
    Array eventRegistries;
} EventSystem;




// ----------------------------
// --- Function Definitions ---
// ----------------------------
void EventSystem_Init();

void EventSystem_Free();

void EventSystem_BindEvent(Node* node, void* args, NU_EventCallback callback, enum NuEventType event_type, int widgetID);

void EventSystem_UnbindEvent(Node* node, enum NuEventType eventType);

void EventSystem_UnregisterNodeEvents(Node* node);


// -----------------------------------
// --- Random Access Lookup Events ---
// -----------------------------------
void TriggerOnClickEvent(Node* node, float mouseX, float mouseY, int mouseBtn);

void TriggerOnMouseDownEvent(Node* node, float mouseX, float mouseY, int mouseBtn);

void TriggerOnMouseUpEvent(Node* node, float mouseX, float mouseY, int mouseBtn);

void TriggerOnScrollEvent(Node* node);

void TriggerOnMouseInEvent(Node* node, float mouseX, float mouseY);

void TriggerOnMouseOutEvent(Node* node, float mouseX, float mouseY);

void TriggerOnInputFocusEvent(Node* node);

void TriggerOnInputDefocusEvent(Node* node);

void TriggerOnInputChangedEvent(Node* node, const char* text);


// -----------------------
// --- Iterated Events ---
// -----------------------
void TriggerAllResizeEvents();

void TriggerAllMouseupEvents(float mouseX, float mouseY, int mouseBtn);

void TriggerAllMouseMoveEvents(float mouseX, float mouseY, float mouseDeltaX, float mouseDeltaY);

void TriggerAllMouseWheelEvents(float wheelDelta);

void TriggerAllMouseDownOutsideEvents(float mouseX, float mouseY, int mouseBtn);

void TriggerAllMouseUpOutsideEvents(float mouseX, float mouseY, int mouseBtn);

void TriggerAllOnKeyDownEvents(SDL_Keycode keycode, bool repeat);

void TriggerAllOnKeyUpEvents(SDL_Keycode keycode, bool repeat);

void TriggerAllOnTypeEvents(const char* text);

void TriggerAllGamepadConnectEvents(uint8 gamepadID);

void TriggerAllGamepadDisconnectEvents(uint8 gamepadID);
