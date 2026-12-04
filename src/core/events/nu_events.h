#pragma once
#include "nu_event_defs.h"
#include <core/events/nu_event_defs.h>
#include <core/events/nu_mouse_detection.h>
#include <core/events/nu_sdl_event_handler.h>
#include <stdint.h>


// ---------------------------------
// --- Callback Event Info Array ---
// ---------------------------------
inline void EventCallbackInfoArray_Init(EventCallbackInfoArray* cbArray, int32 capacity)
{
    Array_Init(&cbArray->callbackInfos, sizeof(NU_EventCallbackInfo), 256);
    Array_Init(&cbArray->unusedSlots, sizeof(int32), 32);
    Array_Init(&cbArray->pendingFreeSlots, sizeof(int32), 32);
    cbArray->iterateDepth = 0;
}

inline void EventCallbackInfoArray_Free(EventCallbackInfoArray* cbArray)
{
    Array_Free(&cbArray->callbackInfos);
    Array_Free(&cbArray->unusedSlots);
    Array_Free(&cbArray->pendingFreeSlots);
}

inline uint32 EventCallbackInfoArray_BeginIterate(EventCallbackInfoArray* cbArray)
{
    cbArray->iterateDepth++;
    return Array_Length(&cbArray->callbackInfos);
}

void EventCallbackInfoArray_EndIterate(EventCallbackInfoArray* cbArray)
{
    cbArray->iterateDepth--;
    if (cbArray->iterateDepth > 0) return;

    // Recycle slots that were removed during iteration
    for (uint32 i=0; i<Array_Length(&cbArray->pendingFreeSlots); i++) {
        Array_Push(&cbArray->unusedSlots, Array_Get(&cbArray->pendingFreeSlots, i));
    }
    Array_Clear(&cbArray->pendingFreeSlots);
}

int32 EventCallbackInfoArray_UpdateOrAdd(EventCallbackInfoArray* cbArray, int32 index, NU_EventCallbackInfo cbInfo)
{
    // Add
    if (index == -1) {

        // If there are unused slots available
        if (cbArray->iterateDepth == 0 && Array_Length(&cbArray->unusedSlots) > 0) {

            // Get slot index
            uint32 lastUnsedArrayIndex = Array_Length(&cbArray->unusedSlots) - 1;
            int32 reuseIndex = *(int32*)Array_Get(&cbArray->unusedSlots, lastUnsedArrayIndex);
            Array_DeleteBackshift(&cbArray->unusedSlots, lastUnsedArrayIndex);

            // Replace cb info at that index
            NU_EventCallbackInfo* cbInfoGet = Array_Get(&cbArray->callbackInfos, reuseIndex);
            *cbInfoGet = cbInfo;

            // Update index
            index = reuseIndex;
        }
        // Add new callback info struct
        else {
            Array_Push(&cbArray->callbackInfos, &cbInfo);
            index = Array_Length(&cbArray->callbackInfos) - 1;
        }
    }
    // Update existing callback info struct
    else {
        NU_EventCallbackInfo* cbInfoGet = Array_Get(&cbArray->callbackInfos, index);
        *cbInfoGet = cbInfo;
    }

    return index;
}

void EventCallbackInfoArray_Remove(EventCallbackInfoArray* cbArray, int32 index)
{
    NU_EventCallbackInfo* cbInfoGet = Array_Get(&cbArray->callbackInfos, index);
    cbInfoGet->using = false;
    if (cbArray->iterateDepth > 0) Array_Push(&cbArray->pendingFreeSlots, &index);
    else Array_Push(&cbArray->unusedSlots, &index);
}


// --------------------
// --- Event System ---
// --------------------
void EventSystem_Init()
{
    EventCallbackInfoArray_Init(&GUI.eventSystem.nonIteratedEvents, 256);
    EventCallbackInfoArray_Init(&GUI.eventSystem.resizeEvents, 32);
    EventCallbackInfoArray_Init(&GUI.eventSystem.mouseMoveEvents, 32);
    EventCallbackInfoArray_Init(&GUI.eventSystem.mouseWheelEvents, 32);
    EventCallbackInfoArray_Init(&GUI.eventSystem.mouseDownOutsideEvents, 32);
    EventCallbackInfoArray_Init(&GUI.eventSystem.mouseUpOutsideEvents, 32);
    EventCallbackInfoArray_Init(&GUI.eventSystem.keyDownEvents, 32);
    EventCallbackInfoArray_Init(&GUI.eventSystem.keyUpEvents, 32);
    EventCallbackInfoArray_Init(&GUI.eventSystem.typeEvents, 32);
    EventCallbackInfoArray_Init(&GUI.eventSystem.gamepadConnectEvents, 32);
    EventCallbackInfoArray_Init(&GUI.eventSystem.gamepadDisconnectEvents, 32);
    Array_Init(&GUI.eventSystem.eventRegistries, sizeof(NodeEventRegistry), 256);
}

void EventSystem_Free()
{
    EventCallbackInfoArray_Free(&GUI.eventSystem.nonIteratedEvents);
    EventCallbackInfoArray_Free(&GUI.eventSystem.resizeEvents);
    EventCallbackInfoArray_Free(&GUI.eventSystem.mouseMoveEvents);
    EventCallbackInfoArray_Free(&GUI.eventSystem.mouseWheelEvents);
    EventCallbackInfoArray_Free(&GUI.eventSystem.mouseDownOutsideEvents);
    EventCallbackInfoArray_Free(&GUI.eventSystem.mouseUpOutsideEvents);
    EventCallbackInfoArray_Free(&GUI.eventSystem.keyDownEvents);
    EventCallbackInfoArray_Free(&GUI.eventSystem.keyUpEvents);
    EventCallbackInfoArray_Free(&GUI.eventSystem.typeEvents);
    EventCallbackInfoArray_Free(&GUI.eventSystem.gamepadConnectEvents);
    EventCallbackInfoArray_Free(&GUI.eventSystem.gamepadDisconnectEvents);
    Array_Free(&GUI.eventSystem.eventRegistries);
}

void EventSystem_BindEvent(Node* node, void* args, NU_EventCallback callback, enum NuEventType eventType, int widgetID)
{
    struct NuEvent event = {0}; event.node = node;
    NU_EventCallbackInfo cbInfo = { event, args, callback, widgetID, true };

    // Get or create node event registry
    NodeEventRegistry* registry = NULL;
    if (node->eventRegistryIndex != -1) {
        registry = Array_Get(&GUI.eventSystem.eventRegistries, node->eventRegistryIndex);
    }
    else {
        registry = Array_PushEmpty(&GUI.eventSystem.eventRegistries);
        node->eventRegistryIndex = Array_Length(&GUI.eventSystem.eventRegistries) - 1;
        registry->onClickIndex = -1;
        registry->onMouseDownIndex = -1;
        registry->onMouseUpIndex = -1;
        registry->onScrollIndex = -1;
        registry->onMouseInIndex = -1;
        registry->onMouseOutIndex = -1;
        registry->onFocusIndex = -1;
        registry->onDefocusIndex = -1;
        registry->onInputChangedIndex = -1;
        registry->onResizeIndex = -1;
        registry->onMouseDownOutsideIndex = -1;
        registry->onMouseUpOutsideIndex = -1;
        registry->onMouseMoveIndex = -1;
        registry->onMouseWheelIndex = -1;
        registry->onKeyDownIndex = -1;
        registry->onKeyUpIndex = -1;
        registry->onTypeIndex = -1;
        registry->onGamepadConnectIndex = -1;
        registry->onGamepadDisconnectIndex = -1;
        registry->node = node;
    }

    switch (eventType) {
        case NU_EVENT_ON_CLICK:
            registry->onClickIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.nonIteratedEvents, registry->onClickIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_CLICK;
            break;
        case NU_EVENT_ON_MOUSE_DOWN:
            registry->onMouseDownIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.nonIteratedEvents, registry->onMouseDownIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_MOUSE_DOWN;
            break;
        case NU_EVENT_ON_MOUSE_UP:
            registry->onMouseUpIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.nonIteratedEvents, registry->onMouseUpIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_MOUSE_UP;
            break;
        case NU_EVENT_ON_SCROLL:
            registry->onScrollIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.nonIteratedEvents, registry->onScrollIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_SCROLL;
            break;
        case NU_EVENT_ON_MOUSE_IN:
            registry->onMouseInIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.nonIteratedEvents, registry->onMouseInIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_MOUSE_IN;
            break;
        case NU_EVENT_ON_MOUSE_OUT:
            registry->onMouseOutIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.nonIteratedEvents, registry->onMouseOutIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_MOUSE_OUT;
            break;
        case NU_EVENT_ON_INPUT_FOCUS:
            registry->onFocusIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.nonIteratedEvents, registry->onFocusIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_INPUT_FOCUS;
            break;
        case NU_EVENT_ON_INPUT_DEFOCUS:
            registry->onDefocusIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.nonIteratedEvents, registry->onDefocusIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_INPUT_DEFOCUS;
            break;
        case NU_EVENT_ON_INPUT_CHANGED:
            registry->onInputChangedIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.nonIteratedEvents, registry->onInputChangedIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_INPUT_CHANGED;
            break;
        case NU_EVENT_ON_RESIZE:
            cbInfo.event.resize.prevWidth = node->base.width;
            cbInfo.event.resize.prevHeight = node->base.height;
            cbInfo.event.resize.width = node->base.width;
            cbInfo.event.resize.height = node->base.height;
            registry->onResizeIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.resizeEvents, registry->onResizeIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_RESIZE;
            break;
        case NU_EVENT_ON_MOUSE_DOWN_OUTSIDE:
            registry->onMouseDownOutsideIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.mouseDownOutsideEvents, registry->onMouseDownOutsideIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_MOUSE_DOWN_OUTSIDE;
            break;
        case NU_EVENT_ON_MOUSE_UP_OUTSIDE:
            registry->onMouseUpOutsideIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.mouseUpOutsideEvents, registry->onMouseUpOutsideIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_MOUSE_UP_OUTSIDE;
            break;
        case NU_EVENT_ON_MOUSE_MOVED:
            registry->onMouseMoveIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.mouseMoveEvents, registry->onMouseMoveIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_MOUSE_MOVED;
            break;
        case NU_EVENT_ON_MOUSE_WHEEL:
            registry->onMouseWheelIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.mouseWheelEvents, registry->onMouseWheelIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_MOUSE_WHEEL;
            break;
        case NU_EVENT_ON_KEY_DOWN:
            registry->onKeyDownIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.keyDownEvents, registry->onKeyDownIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_KEY_DOWN;
            break;
        case NU_EVENT_ON_KEY_UP:
            registry->onKeyUpIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.keyUpEvents, registry->onKeyUpIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_KEY_UP;
            break;
        case NU_EVENT_ON_TYPE:
            registry->onTypeIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.typeEvents, registry->onTypeIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_TYPE;
            break;
        case NU_EVENT_ON_GAMEPAD_CONNECT:
            registry->onGamepadConnectIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.gamepadConnectEvents, registry->onGamepadConnectIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_GAMEPAD_CONNECT;
            break;
        case NU_EVENT_ON_GAMEPAD_DISCONNECT:
            registry->onGamepadDisconnectIndex = EventCallbackInfoArray_UpdateOrAdd(&GUI.eventSystem.gamepadDisconnectEvents, registry->onGamepadDisconnectIndex, cbInfo);
            node->eventFlags |= NU_EVENT_FLAG_ON_GAMEPAD_DISCONNECT;
            break;
    }
}

void EventSystem_UnbindEvent(Node* node, NuEventType eventType)
{
    if (node->eventRegistryIndex == -1) return;
    NodeEventRegistry* registry = Array_Get(&GUI.eventSystem.eventRegistries, node->eventRegistryIndex);
    switch (eventType) {
        case NU_EVENT_ON_CLICK:
            if (registry->onClickIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onClickIndex);
            registry->onClickIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_CLICK);
            break;
        case NU_EVENT_ON_MOUSE_DOWN:
            if (registry->onMouseDownIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onMouseDownIndex);
            registry->onMouseDownIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_MOUSE_DOWN);
            break;
        case NU_EVENT_ON_MOUSE_UP:
            if (registry->onMouseUpIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onMouseUpIndex);
            registry->onMouseUpIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_MOUSE_UP);
            break;
        case NU_EVENT_ON_SCROLL:
            if (registry->onScrollIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onScrollIndex);
            registry->onScrollIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_SCROLL);
            break;
        case NU_EVENT_ON_MOUSE_IN:
            if (registry->onMouseInIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onMouseInIndex);
            registry->onMouseInIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_MOUSE_IN);
            break;
        case NU_EVENT_ON_MOUSE_OUT:
            if (registry->onMouseOutIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onMouseOutIndex);
            registry->onMouseOutIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_MOUSE_OUT);
            break;
        case NU_EVENT_ON_INPUT_FOCUS:
            if (registry->onFocusIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onFocusIndex);
            registry->onFocusIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_INPUT_FOCUS);
            break;
        case NU_EVENT_ON_INPUT_DEFOCUS:
            if (registry->onDefocusIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onDefocusIndex);
            registry->onDefocusIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_INPUT_DEFOCUS);
            break;
        case NU_EVENT_ON_INPUT_CHANGED:
            if (registry->onInputChangedIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onInputChangedIndex);
            registry->onInputChangedIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_INPUT_CHANGED);
            break;
        case NU_EVENT_ON_RESIZE:
            if (registry->onResizeIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.resizeEvents, registry->onResizeIndex);
            registry->onResizeIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_RESIZE);
            break;
        case NU_EVENT_ON_MOUSE_DOWN_OUTSIDE:
            if (registry->onMouseDownOutsideIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.mouseDownOutsideEvents, registry->onMouseDownOutsideIndex);
            registry->onMouseDownOutsideIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_MOUSE_DOWN_OUTSIDE);
            break;
        case NU_EVENT_ON_MOUSE_UP_OUTSIDE:
            if (registry->onMouseUpOutsideIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.mouseUpOutsideEvents, registry->onMouseUpOutsideIndex);
            registry->onMouseUpOutsideIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_MOUSE_UP_OUTSIDE);
            break;
        case NU_EVENT_ON_MOUSE_MOVED:
            if (registry->onMouseMoveIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.mouseMoveEvents, registry->onMouseMoveIndex);
            registry->onMouseMoveIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_MOUSE_MOVED);
            break;
        case NU_EVENT_ON_MOUSE_WHEEL:
            if (registry->onMouseWheelIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.mouseWheelEvents, registry->onMouseWheelIndex);
            registry->onMouseWheelIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_MOUSE_WHEEL);
            break;
        case NU_EVENT_ON_KEY_DOWN:
            if (registry->onKeyDownIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.keyDownEvents, registry->onKeyDownIndex);
            registry->onKeyDownIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_KEY_DOWN);
            break;
        case NU_EVENT_ON_KEY_UP:
            if (registry->onKeyUpIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.keyUpEvents, registry->onKeyUpIndex);
            registry->onKeyUpIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_KEY_UP);
            break;
        case NU_EVENT_ON_TYPE:
            if (registry->onTypeIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.typeEvents, registry->onTypeIndex);
            registry->onTypeIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_TYPE);
            break;
        case NU_EVENT_ON_GAMEPAD_CONNECT:
            if (registry->onGamepadConnectIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.gamepadConnectEvents, registry->onGamepadConnectIndex);
            registry->onGamepadConnectIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_GAMEPAD_CONNECT);
            break;
        case NU_EVENT_ON_GAMEPAD_DISCONNECT:
            if (registry->onGamepadDisconnectIndex != -1) EventCallbackInfoArray_Remove(&GUI.eventSystem.gamepadDisconnectEvents, registry->onGamepadDisconnectIndex);
            registry->onGamepadDisconnectIndex = -1;
            node->eventFlags &= ~(NU_EVENT_FLAG_ON_GAMEPAD_DISCONNECT);
            break;
    }
}

void EventSystem_UnregisterNodeEvents(Node* node)
{
    if (node->eventRegistryIndex == -1) return;

    NodeEventRegistry* registry = Array_Get(&GUI.eventSystem.eventRegistries, node->eventRegistryIndex);

    if (node->eventFlags & NU_EVENT_FLAG_ON_CLICK)              EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onClickIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_MOUSE_DOWN)         EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onMouseDownIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_MOUSE_UP)           EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onMouseUpIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_SCROLL)             EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onScrollIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_MOUSE_IN)           EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onMouseInIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_MOUSE_OUT)          EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onMouseOutIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_INPUT_FOCUS)        EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onFocusIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_INPUT_DEFOCUS)      EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onDefocusIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_INPUT_CHANGED)      EventCallbackInfoArray_Remove(&GUI.eventSystem.nonIteratedEvents, registry->onInputChangedIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_RESIZE)             EventCallbackInfoArray_Remove(&GUI.eventSystem.resizeEvents, registry->onResizeIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_MOUSE_DOWN_OUTSIDE) EventCallbackInfoArray_Remove(&GUI.eventSystem.mouseDownOutsideEvents, registry->onMouseDownOutsideIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_MOUSE_UP_OUTSIDE)   EventCallbackInfoArray_Remove(&GUI.eventSystem.mouseUpOutsideEvents, registry->onMouseUpOutsideIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_MOUSE_MOVED)        EventCallbackInfoArray_Remove(&GUI.eventSystem.mouseMoveEvents, registry->onMouseMoveIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_MOUSE_WHEEL)        EventCallbackInfoArray_Remove(&GUI.eventSystem.mouseWheelEvents, registry->onMouseWheelIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_KEY_DOWN)           EventCallbackInfoArray_Remove(&GUI.eventSystem.keyDownEvents, registry->onKeyDownIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_KEY_UP)             EventCallbackInfoArray_Remove(&GUI.eventSystem.keyUpEvents, registry->onKeyUpIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_TYPE)               EventCallbackInfoArray_Remove(&GUI.eventSystem.typeEvents, registry->onTypeIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_GAMEPAD_CONNECT)    EventCallbackInfoArray_Remove(&GUI.eventSystem.gamepadConnectEvents, registry->onGamepadConnectIndex);
    if (node->eventFlags & NU_EVENT_FLAG_ON_GAMEPAD_DISCONNECT) EventCallbackInfoArray_Remove(&GUI.eventSystem.gamepadDisconnectEvents, registry->onGamepadDisconnectIndex);

    // Delete registry (update registry index of the node of the registry that backfilled)
    uint32 lastIndex = Array_Length(&GUI.eventSystem.eventRegistries) - 1;
    if (node->eventRegistryIndex == lastIndex) {
        Array_DeleteBackfill(&GUI.eventSystem.eventRegistries, node->eventRegistryIndex);
    }
    else {
        NodeEventRegistry* lastRegistry = Array_Get(&GUI.eventSystem.eventRegistries, lastIndex);
        lastRegistry->node->eventRegistryIndex = node->eventRegistryIndex;
        Array_DeleteBackfill(&GUI.eventSystem.eventRegistries, node->eventRegistryIndex);
    }
    node->eventRegistryIndex = -1;
}


// ------------------------------------
// --- Random lookup event triggers ---
// ------------------------------------
void TriggerOnClickEvent(Node* node, float mouseX, float mouseY, int mouseBtn)
{
    if (node->eventFlags & NU_EVENT_FLAG_ON_CLICK)
    {
        EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.nonIteratedEvents);
        NodeEventRegistry* registry = Array_Get(&GUI.eventSystem.eventRegistries, node->eventRegistryIndex);
        int32 index = registry->onClickIndex;
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index);

        // Trigger callback
        cbInfo->event.mouse.mouseBtn = mouseBtn;
        cbInfo->event.mouse.mouseX = mouseX;
        cbInfo->event.mouse.mouseY = mouseY;
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
        EventCallbackInfoArray_EndIterate(&GUI.eventSystem.nonIteratedEvents);
    }
}

void TriggerOnMouseDownEvent(Node* node, float mouseX, float mouseY, int mouseBtn)
{
    if (node->eventFlags & NU_EVENT_FLAG_ON_MOUSE_DOWN)
    {
        EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.nonIteratedEvents);
        NodeEventRegistry* registry = Array_Get(&GUI.eventSystem.eventRegistries, node->eventRegistryIndex);
        int32 index = registry->onMouseDownIndex;
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index);

        // Trigger callback
        cbInfo->event.mouse.mouseBtn = mouseBtn;
        cbInfo->event.mouse.mouseX = mouseX;
        cbInfo->event.mouse.mouseY = mouseY;
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
        EventCallbackInfoArray_EndIterate(&GUI.eventSystem.nonIteratedEvents);
    }
}

void TriggerOnMouseUpEvent(Node* node, float mouseX, float mouseY, int mouseBtn)
{
    if (node->eventFlags & NU_EVENT_FLAG_ON_MOUSE_UP)
    {
        EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.nonIteratedEvents);
        NodeEventRegistry* registry = Array_Get(&GUI.eventSystem.eventRegistries, node->eventRegistryIndex);
        int32 index = registry->onMouseUpIndex;
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index);

        // Trigger callback
        cbInfo->event.mouse.mouseBtn = mouseBtn;
        cbInfo->event.mouse.mouseX = mouseX;
        cbInfo->event.mouse.mouseY = mouseY;
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
        EventCallbackInfoArray_EndIterate(&GUI.eventSystem.nonIteratedEvents);
    }
}

void TriggerOnMouseInEvent(Node* node, float mouseX, float mouseY)
{
    if (node->eventFlags & NU_EVENT_FLAG_ON_MOUSE_IN)
    {
        EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.nonIteratedEvents);
        NodeEventRegistry* registry = Array_Get(&GUI.eventSystem.eventRegistries, node->eventRegistryIndex);
        int32 index = registry->onMouseInIndex;
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index);

        // Trigger callback
        cbInfo->event.mouse.mouseBtn = -1;
        cbInfo->event.mouse.mouseX = mouseX;
        cbInfo->event.mouse.mouseY = mouseY;
        cbInfo->event.mouse.deltaX = 0.0f;
        cbInfo->event.mouse.deltaY = 0.0f;
        cbInfo->event.mouse.wheelDelta = 0.0f;
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
        EventCallbackInfoArray_EndIterate(&GUI.eventSystem.nonIteratedEvents);
    }
}

void TriggerOnMouseOutEvent(Node* node, float mouseX, float mouseY)
{
    if (node->eventFlags & NU_EVENT_FLAG_ON_MOUSE_OUT)
    {
        EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.nonIteratedEvents);
        NodeEventRegistry* registry = Array_Get(&GUI.eventSystem.eventRegistries, node->eventRegistryIndex);
        int32 index = registry->onMouseOutIndex;
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index);

        // Trigger callback
        cbInfo->event.mouse.mouseBtn = -1;
        cbInfo->event.mouse.mouseX = mouseX;
        cbInfo->event.mouse.mouseY = mouseY;
        cbInfo->event.mouse.deltaX = 0.0f;
        cbInfo->event.mouse.deltaY = 0.0f;
        cbInfo->event.mouse.wheelDelta = 0.0f;
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
        EventCallbackInfoArray_EndIterate(&GUI.eventSystem.nonIteratedEvents);
    }
}

void TriggerOnScrollEvent(Node* node)
{
    if (node->eventFlags & NU_EVENT_FLAG_ON_SCROLL)
    {
        EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.nonIteratedEvents);
        NodeEventRegistry* registry = Array_Get(&GUI.eventSystem.eventRegistries, node->eventRegistryIndex);
        int32 index = registry->onScrollIndex;
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index);

        // Trigger callback
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
        EventCallbackInfoArray_EndIterate(&GUI.eventSystem.nonIteratedEvents);
    }
}

void TriggerOnInputFocusEvent(Node* node)
{
    if (node->eventFlags & NU_EVENT_FLAG_ON_INPUT_FOCUS)
    {
        EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.nonIteratedEvents);
        NodeEventRegistry* registry = Array_Get(&GUI.eventSystem.eventRegistries, node->eventRegistryIndex);
        int32 index = registry->onFocusIndex;
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index);

        // Trigger callback
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
        EventCallbackInfoArray_EndIterate(&GUI.eventSystem.nonIteratedEvents);
    }
}

void TriggerOnInputDefocusEvent(Node* node)
{
    if (node->eventFlags & NU_EVENT_FLAG_ON_INPUT_DEFOCUS)
    {
        EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.nonIteratedEvents);
        NodeEventRegistry* registry = Array_Get(&GUI.eventSystem.eventRegistries, node->eventRegistryIndex);
        int32 index = registry->onDefocusIndex;
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index);

        // Trigger callback
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
        EventCallbackInfoArray_EndIterate(&GUI.eventSystem.nonIteratedEvents);
    }
}

void TriggerOnInputChangedEvent(Node* node, const char* text)
{
    if (node->eventFlags & NU_EVENT_FLAG_ON_INPUT_CHANGED)
    {
        EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.nonIteratedEvents);
        NodeEventRegistry* registry = Array_Get(&GUI.eventSystem.eventRegistries, node->eventRegistryIndex);
        int32 index = registry->onInputChangedIndex;
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index);

        // Trigger callback
        strcpy(cbInfo->event.input.text, text);
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.nonIteratedEvents.callbackInfos, index); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
        EventCallbackInfoArray_EndIterate(&GUI.eventSystem.nonIteratedEvents);
    }
}


// --------------------------------
// --- Iterative event triggers ---
// --------------------------------
void TriggerAllResizeEvents()
{
    uint32 count = EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.resizeEvents);
    for (uint32 i=0; i<count; i++) {
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.resizeEvents.callbackInfos, i);
        Node* node = cbInfo->event.node;
        if (cbInfo->using && (node->base.width != cbInfo->event.resize.width || node->base.height != cbInfo->event.resize.height))
        {
            cbInfo->event.resize.prevWidth = cbInfo->event.resize.width;
            cbInfo->event.resize.prevHeight = cbInfo->event.resize.height;
            cbInfo->event.resize.width = node->base.width;
            cbInfo->event.resize.height = node->base.height;

            // Trigger calback
            if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

            // Run widget update function (if widget is bound)
            cbInfo = Array_Get(&GUI.eventSystem.resizeEvents.callbackInfos, i); // Reget in case of realloc inside user callback
            if (cbInfo->using && cbInfo->widgetID >= 0) {
                NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
                widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
            }
        }
    }
    EventCallbackInfoArray_EndIterate(&GUI.eventSystem.resizeEvents);
}

void TriggerAllMouseDownOutsideEvents(float mouseX, float mouseY, int mouseBtn)
{
    uint32 count = EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.mouseDownOutsideEvents);
    for (uint32 i=0; i<count; i++) {
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.mouseDownOutsideEvents.callbackInfos, i);
        Node* node = cbInfo->event.node;

        // Skip if node was recently deleted OR node is hovered
        if (!cbInfo->using || node == GUI.hovered_node) continue;

        // Trigger callback
        cbInfo->event.mouse.mouseBtn = mouseBtn;
        cbInfo->event.mouse.mouseX = mouseX;
        cbInfo->event.mouse.mouseY = mouseY;
        cbInfo->event.mouse.deltaX = 0.0f;
        cbInfo->event.mouse.deltaY = 0.0f;
        cbInfo->event.mouse.wheelDelta = 0.0f;
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.mouseDownOutsideEvents.callbackInfos, i); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
    }
    EventCallbackInfoArray_EndIterate(&GUI.eventSystem.mouseDownOutsideEvents);
}

void TriggerAllMouseUpOutsideEvents(float mouseX, float mouseY, int mouseBtn)
{
    uint32 count = EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.mouseUpOutsideEvents);
    for (uint32 i=0; i<count; i++) {
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.mouseUpOutsideEvents.callbackInfos, i);
        Node* node = cbInfo->event.node;

        // Skip if node was recently deleted OR node is hovered
        if (!cbInfo->using || node == GUI.hovered_node) continue;

        // Trigger callback
        cbInfo->event.mouse.mouseBtn = mouseBtn;
        cbInfo->event.mouse.mouseX = mouseX;
        cbInfo->event.mouse.mouseY = mouseY;
        cbInfo->event.mouse.deltaX = 0.0f;
        cbInfo->event.mouse.deltaY = 0.0f;
        cbInfo->event.mouse.wheelDelta = 0.0f;
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.mouseUpOutsideEvents.callbackInfos, i); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
    }
    EventCallbackInfoArray_EndIterate(&GUI.eventSystem.mouseUpOutsideEvents);
}

void TriggerAllMouseMoveEvents(float mouseX, float mouseY, float mouseDeltaX, float mouseDeltaY)
{
    uint32 count = EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.mouseMoveEvents);
    for (uint32 i=0; i<count; i++) {
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.mouseMoveEvents.callbackInfos, i);
        Node* node = cbInfo->event.node;

        // Skip if node was recently deleted
        if (!cbInfo->using) continue;

        // Trigger callback
        cbInfo->event.mouse.mouseBtn = -1;
        cbInfo->event.mouse.mouseX = mouseX;
        cbInfo->event.mouse.mouseY = mouseY;
        cbInfo->event.mouse.deltaX = mouseDeltaX;
        cbInfo->event.mouse.deltaY = mouseDeltaY;
        cbInfo->event.mouse.wheelDelta = 0.0f;
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.mouseMoveEvents.callbackInfos, i); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
    }
    EventCallbackInfoArray_EndIterate(&GUI.eventSystem.mouseMoveEvents);
}

void TriggerAllMouseWheelEvents(float wheelDelta)
{
    uint32 count = EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.mouseWheelEvents);
    for (uint32 i=0; i<count; i++) {
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.mouseWheelEvents.callbackInfos, i);
        Node* node = cbInfo->event.node;

        // Skip if node was recently deleted
        if (!cbInfo->using) continue;

        // Trigger callback
        cbInfo->event.mouse.wheelDelta = wheelDelta;
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.mouseWheelEvents.callbackInfos, i); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
    }
    EventCallbackInfoArray_EndIterate(&GUI.eventSystem.mouseWheelEvents);
}

void TriggerAllOnKeyDownEvents(SDL_Keycode keycode, bool repeat)
{
    uint32 count = EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.keyDownEvents);
    for (uint32 i=0; i<count; i++) {
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.keyDownEvents.callbackInfos, i);
        Node* node = cbInfo->event.node;

        // Skip if node was recently deleted
        if (!cbInfo->using) continue;

        // Trigger callback
        cbInfo->event.keypress.keycode = keycode;
        cbInfo->event.keypress.repeat = repeat;
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.keyDownEvents.callbackInfos, i); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
    }
    EventCallbackInfoArray_EndIterate(&GUI.eventSystem.keyDownEvents);
}

void TriggerAllOnKeyUpEvents(SDL_Keycode keycode, bool repeat)
{
    uint32 count = EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.keyUpEvents);
    for (uint32 i=0; i<count; i++) {
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.keyUpEvents.callbackInfos, i);
        Node* node = cbInfo->event.node;

        // Skip if node was recently deleted
        if (!cbInfo->using) continue;

        // Trigger callback
        cbInfo->event.keypress.keycode = keycode;
        cbInfo->event.keypress.repeat = repeat;
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.keyUpEvents.callbackInfos, i); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
    }
    EventCallbackInfoArray_EndIterate(&GUI.eventSystem.keyUpEvents);
}

void TriggerAllOnTypeEvents(const char* text)
{
    uint32 count = EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.typeEvents);
    for (uint32 i=0; i<count; i++) {
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.typeEvents.callbackInfos, i);
        Node* node = cbInfo->event.node;

        // Skip if node was recently deleted
        if (!cbInfo->using) continue;

        // Trigger callback
        strcpy(cbInfo->event.type.text, text);
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.typeEvents.callbackInfos, i); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
    }
    EventCallbackInfoArray_EndIterate(&GUI.eventSystem.typeEvents);
}

void TriggerAllGamepadConnectEvents(uint8 gamepadID)
{
    uint32 count = EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.gamepadConnectEvents);
    for (uint32 i=0; i<count; i++) {
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.gamepadConnectEvents.callbackInfos, i);
        Node* node = cbInfo->event.node;

        // Skip if node was recently deleted
        if (!cbInfo->using) continue;

        // Trigger callback
        cbInfo->event.gamepad.gamepadID = gamepadID;
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.gamepadConnectEvents.callbackInfos, i); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
    }
    EventCallbackInfoArray_EndIterate(&GUI.eventSystem.gamepadConnectEvents);
}

void TriggerAllGamepadDisconnectEvents(uint8 gamepadID)
{
    uint32 count = EventCallbackInfoArray_BeginIterate(&GUI.eventSystem.gamepadDisconnectEvents);
    for (uint32 i=0; i<count; i++) {
        NU_EventCallbackInfo* cbInfo = Array_Get(&GUI.eventSystem.gamepadDisconnectEvents.callbackInfos, i);
        Node* node = cbInfo->event.node;

        // Skip if node was recently deleted
        if (!cbInfo->using) continue;

        // Trigger callback
        cbInfo->event.gamepad.gamepadID = gamepadID;
        if (cbInfo->callback) cbInfo->callback(cbInfo->event, cbInfo->args);

        // Run widget update function (if widget is bound)
        cbInfo = Array_Get(&GUI.eventSystem.gamepadDisconnectEvents.callbackInfos, i); // Reget in case of realloc inside user callback
        if (cbInfo->using && cbInfo->widgetID >= 0) {
            NU_Widget* widget = Container_Get(&GUI.widgets, cbInfo->widgetID);
            widget->updateCB((NuNode*)(widget->root), widget->updateCB_Args, &cbInfo->event);
        }
    }
    EventCallbackInfoArray_EndIterate(&GUI.eventSystem.gamepadDisconnectEvents);
}


// --------------------------------------------
// --- Remove all associated node resources ---
// --------------------------------------------
void NU_DissociateNode(Node* node)
{
    EventSystem_UnregisterNodeEvents(node);

    switch(node->type) {
        case NU_TYPE_WINDOW:
            DisplayManager_DestroyWindow(&GUI.displayManager, node);
            break;
        case NU_TYPE_CANVAS: {
            NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, node->special.canvas.ctxHandle);
            if (ctx) {
                Canvas_FreeContext(ctx, &GUI.displayManager, &GUI.imageResourceManager);
                Container_Remove(&GUI.canvasContexts, node->special.canvas.ctxHandle);
            }
            break;
        }
        case NU_TYPE_INPUT: {
            TextInput* inputText = Container_Get(&GUI.textInputs, node->special.input.textInputHandle);
            InputText_Free(inputText);
            Container_Remove(&GUI.textInputs, node->special.input.textInputHandle);
            break;
        }
        default: break;
    }
    if (node->idStyleIndex != -1) Hashmap_Delete(&GUI.idStyleIndexToNodeMap, &node->idStyleIndex);
    if (node->classStyleIndex != -1) {
        StyleItem* item = Array_Get(&GUI.stylesheet.items, node->classStyleIndex);
        item->referenceCount--;
    }
    if (node == GUI.hovered_node) GUI.hovered_node = NULL;
    if (node == GUI.mouse_down_node)  GUI.mouse_down_node = NULL;
    if (node == GUI.scroll_hovered_node) GUI.scroll_hovered_node = NULL;
    if (node == GUI.scroll_mouse_down_node) GUI.scroll_mouse_down_node = NULL;
    if (node == GUI.focused_node) GUI.focused_node = NULL;
    if (node->widgetID != -1) Container_Remove(&GUI.widgets, node->widgetID);
}
