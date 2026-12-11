#include <core/nu_includes.h>
#include <stdint.h>

// Export macro
#if defined(IPC_STATIC)
    #define _EXPORT
#elif defined(_WIN64)
    #define _EXPORT __declspec(dllexport)
#elif defined(__APPLE__) || defined(__linux__)
    #define _EXPORT __attribute__((visibility("default")))
#else
    #define _EXPORT
#endif


// --------------------------
// --- Nodus UI functions ---
// --------------------------
static NuConfig* g_Config = NULL;

void NU_FREE()
{
    TreeFree(&GUI.tree);
    ThreadPool_Destroy(&GUI.threadPool);
    for (int i=0; i<GUI.canvasContexts.size; i++) {
        NU_Canvas_Context* ctx = Container_GetAt(&GUI.canvasContexts, i);
        Canvas_FreeContext(ctx, &GUI.displayManager, &GUI.imageResourceManager);
    }
    ImageResourceManager_Free(&GUI.imageResourceManager, &GUI.displayManager);
    ErrorSystem_Free(&GUI.errorSystem);
    Hashmap_Free(&GUI.idStyleIndexToNodeMap);
    StringArena_Free(&GUI.nodeTextArena);
    Stylesheet_Free(&GUI.stylesheet, GUI.displayManager.device, GUI.displayManager.fontPool);
    DisplayManager_Free(&GUI.displayManager);
    Container_Free(&GUI.canvasContexts);
    Container_Free(&GUI.textInputs);
    Container_Free(&GUI.timers);
    Container_Free(&GUI.widgets);
    Array_Free(&GUI.layoutScrollAutoNodes);
    Array_Free(&GUI.borderRectsRenderData);
    Array_Free(&GUI.boxShadowRenderData);
    for (int i=0; i<GUI.perFontTextRenderData.size; i++) {
        Array* renderData = Array_Get(&GUI.perFontTextRenderData, i);
        Array_Free(renderData);
    }
    for (int i=0; i<GUI.perFontClippedTextRenderData.size; i++) {
        Array* renderData = Array_Get(&GUI.perFontClippedTextRenderData, i);
        Array_Free(renderData);
    }
    Array_Free(&GUI.perFontTextRenderData);
    Array_Free(&GUI.perFontClippedTextRenderData);
    DepthFirstSearch_Free(&GUI.dfs);
    BreadthFirstSearch_Free(&GUI.bfs);
    ReverseBreadthFirstSearch_Free(&GUI.rbfs);
    EventSystem_Free();
}

static SDL_AppResult SDLCALL NU_Internal_Init(void **appstate, int argc, char *argv[])
{
    if (!g_Config) return SDL_APP_FAILURE; // No config, cannot initialize

    // Init SDL
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) return SDL_APP_FAILURE;
    SDL_SetHint("SDL_MOUSE_FOCUS_CLICKTHROUGH", "1");
    SDL_SetHint(SDL_HINT_MAC_SCROLL_MOMENTUM, "1");
    SDL_SetHint(SDL_HINT_MAIN_CALLBACK_RATE, "0");

    // Init Freetype
    FT_Init_FreeType(&nu_global_freetype);

    // Init Systems
    ErrorSystem_Init(&GUI.errorSystem);
    ThreadPool_Init(&GUI.threadPool, 1.0f);
    DisplayManager_Init(&GUI.displayManager);
    ImageResourceManager_Init(&GUI.imageResourceManager, &GUI.displayManager);
    Stylesheet_Init(&GUI.stylesheet);

    // Init data structures
    StringArena_Init(&GUI.nodeTextArena, 1024);
    Hashmap_Init(&GUI.idStyleIndexToNodeMap, sizeof(int), sizeof(Node*), 256);
    Array_Init(&GUI.layoutScrollAutoNodes, sizeof(Node*), 20);

    // Init canvas context and text input containers
    GUI.canvasContexts = Container_Create(sizeof(NU_Canvas_Context));
    GUI.textInputs = Container_Create(sizeof(TextInput));
    GUI.timers = Container_Create(sizeof(NU_Timer));
    GUI.widgets = Container_Create(sizeof(NU_Widget));

    // Init Event System (allocates memory)
    EventSystem_Init();

    // Cursors
    GUI.cursorDefault    = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_DEFAULT);
    GUI.cursorPointer    = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_POINTER);
    GUI.cursorText       = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_TEXT);
    GUI.cursorWait       = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_WAIT);
    GUI.cursorCrosshair  = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_CROSSHAIR);
    GUI.cursorMove       = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_MOVE);
    GUI.cursorNsResize   = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NS_RESIZE);
    GUI.cursorEwResize   = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_EW_RESIZE);
    GUI.cursorNwseResize = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NWSE_RESIZE);
    GUI.cursorNeswResize = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NESW_RESIZE);

    // State nodes
    GUI.hovered_node = NULL;
    GUI.prev_hovered_node = NULL;
    GUI.mouse_down_node = NULL;
    GUI.prev_mouse_down_node = NULL;
    GUI.focused_node = NULL;
    GUI.prev_focused_node = NULL;
    GUI.scroll_hovered_node = NULL;
    GUI.scroll_mouse_down_node = NULL;
    GUI.hScrollbarHovered = false;
    GUI.hScrollbarPressed = false;
    GUI.vScrollbarHovered = false;
    GUI.vScrollbarPressed = false;

    // App state
    GUI.running = false;
    GUI.repaint = true;

    // Frame callback
    GUI.frameCallback = NULL;
    GUI.frameCallbackArgs = NULL;

    // Traversal
    GUI.dfs = DepthFirstSearch_Create(GUI.tree.root);
    GUI.bfs = BreadthFirstSearch_Create(GUI.tree.root);
    GUI.rbfs = ReverseBreadthFirstSearch_Create(GUI.tree.root);

    Node* rootNode = NULL;

    // Gamepads
    GUI.gamepadCapacity = 8;
    for (uint8 i=0; i<GUI.gamepadCapacity; i++) {
        GUI.gamepads[i] = NULL;
    }

    // Create stylesheet from css
    if (g_Config->cssPath) {
        if (!Stylesheet_Create(&GUI.stylesheet, g_Config->cssPath, &GUI.imageResourceManager, &GUI.displayManager)) return SDL_APP_FAILURE;
    }

    // Create from xml template
    if (g_Config->xmlPath) {
        if (!NU_Internal_Load_XML(g_Config->xmlPath, &GUI.imageResourceManager, &GUI.displayManager)) return SDL_APP_FAILURE;
        rootNode = GUI.tree.root;
    }
    // Create tree + root window node
    else {
        rootNode = TreeCreate(&GUI.tree);
        DisplayManager_CreateWindow(&GUI.displayManager, rootNode, "", 100, 100);
    }

    // Init render data arrays
    Array_Init(&GUI.borderRectsRenderData, sizeof(BorderRectRenderData), 2000);
    Array_Init(&GUI.boxShadowRenderData, sizeof(BoxShadowRenderData), 64);
    Array_Init(&GUI.imagesRenderData, sizeof(ImageRenderData), 1024);
    Array_Init(&GUI.perFontTextRenderData, sizeof(Array), 8);
    Array_Init(&GUI.perFontClippedTextRenderData, sizeof(Array), 8);

    // Timer mutex
    GUI.guiMutex = SDL_CreateMutex();

    GUI.running = true;

    // Call the user's InitCallback (if provided)
    if (g_Config->InitCallback) g_Config->InitCallback(g_Config->InitArgs);

    // Node DPI scales are required before applying stylesheet
    NU_InitDpiScales();

    // Apply stylesheet -> Loads fonts at correct DPI scales
    NU_Internal_Apply_Stylesheet(&GUI.stylesheet, GUI.tree.root);

    // Initial layout calculation
    NU_Layout();

    return SDL_APP_CONTINUE;
}

static SDL_AppResult SDLCALL NU_Internal_Iterate(void *appstate)
{
    if (!GUI.running) return SDL_APP_SUCCESS;

    // Remove deferred removal timers
    for (int i=GUI.timers.size-1; i>=0; i--) {
        NU_Timer* timer = Container_GetAt(&GUI.timers, i);
        int id = Container_IdAt(&GUI.timers, i);
        if (timer->willBeRemoved) Container_Remove(&GUI.timers, id);
    }

    // Call frame callback if there is one
    if (GUI.frameCallback) GUI.frameCallback(GUI.frameCallbackArgs);

    // Process text input if there is one focused
    if (GUI.focused_node != NULL) {
        Node* node = GUI.focused_node;
        Font* font = Stylesheet_Get_Font(&GUI.stylesheet, node->fontIdx);
        TextInput* inputText = Container_Get(&GUI.textInputs, node->special.input.textInputHandle);
        float mouseX, mouseY;
        DisplayManager_GetLocalMouseCoords(&GUI.displayManager, &mouseX, &mouseY);
        if (InputText_MouseDrag(inputText, node, font, mouseX)) {
            SetNodeWindowRepaint(node);
        }
    }

    if (GUI.reapplyStylesheet) {
        for (uint32 i=0; i<Windows_Count(&GUI.displayManager.windows); i++) {
            Window* window = Windows_WindowAt(&GUI.displayManager.windows, i);
            window->repaint = true;
        }
        NU_Internal_Apply_Stylesheet(&GUI.stylesheet, GUI.tree.root);
        GUI.displayManager.uiChanged = true;
        GUI.reapplyStylesheet = false;
    }

    // Render UI if something changed
    if (GUI.displayManager.uiChanged)
    {
        printf("layout\n");
        timer_start();
        NU_Layout();
        timer_stop();
        NU_Mouse_Hover();

        printf("draw\n");
        timer_start();
        NU_Draw();
        timer_stop();

        printf("resize events\n");
        timer_start();
        TriggerAllResizeEvents();
        timer_stop();
        GUI.displayManager.uiChanged = false;
    }

    // Present windows that must be presented this frame
    if (GUI.displayManager.numWindowsWaitingToPresent > 0)
    {
        // Find the nearest deadline and the window that owns it
        Window* nearestWindow = NULL;
        uint64 nearestDeadline = UINT64_MAX;
        for (int i=0; i<Windows_Count(&GUI.displayManager.windows); i++) {
            Window* window = Windows_WindowAt(&GUI.displayManager.windows, i);
            if (window->waitingToPresent && window->nextPresentTime < nearestDeadline) {
                nearestDeadline = window->nextPresentTime;
                nearestWindow = window;
            }
        }

        // Wait for vblank of nearest window to present
        Window_WaitForPresentation(nearestWindow, &GUI.displayManager, 0);
        nearestWindow->nextPresentTime = nu_time() + nearestWindow->refreshDuration;

        // Update status of all windows whose deadlines have expired OR
        // share a display with "nearestWindow"
        uint64 now = nu_time();
        for (int i=0; i<Windows_Count(&GUI.displayManager.windows); i++) {
            Window* window = Windows_WindowAt(&GUI.displayManager.windows, i);
            if (window->waitingToPresent && ((window->nextPresentTime <= now) || (window->displayID == nearestWindow->displayID)))
            {
                if (window->displayID == nearestWindow->displayID) {
                    window->nextPresentTime = nearestWindow->nextPresentTime;
                }
                window->waitingToPresent = false;
                GUI.displayManager.numWindowsWaitingToPresent--;
            }
        }
    }
    else
    {
        SDL_Delay(4);
    }

    return SDL_APP_CONTINUE;
}

static SDL_AppResult SDLCALL NU_Internal_Event(void *appstate, SDL_Event *event)
{
    HandleEvent(event);
    return SDL_APP_CONTINUE;
}

static void SDLCALL NU_Internal_Quit(void *appstate, SDL_AppResult result)
{

    if (g_Config && g_Config->QuitCallback) g_Config->QuitCallback(g_Config->QuitArgs);
    NU_FREE();
}

static int SDLCALL NU_RunAppBridge(int argc, char *argv[])
{
    return SDL_EnterAppMainCallbacks(argc, argv,
                                     NU_Internal_Init,
                                     NU_Internal_Iterate,
                                     NU_Internal_Event,
                                     NU_Internal_Quit);
}

_EXPORT int NU_CREATE_GUI(NuConfig* config)
{
    g_Config = config;
    return SDL_RunApp(0, NULL, NU_RunAppBridge, NULL);
}


// -----------------------
// --- Timer functions ---
// -----------------------
int TimerHandler(void* args)
{
    while (GUI.running)
    {
        uint64 shortestRemainingDuration = 100;


        uint64 currentTimeMs = SDL_GetTicks();
        int timerCount = Container_Count(&GUI.timers);

        for (int i=0; i<timerCount; i++)
        {
            NU_Timer* timer = Container_GetAt(&GUI.timers, i);
            if (!timer->willBeRemoved)
            {
                uint64 timeSinceLastFired = currentTimeMs - timer->lastFiredTime;

                // Timer ticks now
                if (timeSinceLastFired >= timer->intervalMs)
                {
                    timer->lastFiredTime = currentTimeMs;
                    timer->callback(timer->args);
                    currentTimeMs = SDL_GetTicks(); // Update current time to counteract drift during callback
                    if (timer->intervalMs < shortestRemainingDuration) shortestRemainingDuration = timer->intervalMs;
                }
                // Timer waiting
                else
                {
                    uint64 remaining = timer->intervalMs - timeSinceLastFired;
                    if (remaining < shortestRemainingDuration) shortestRemainingDuration = remaining;
                }
            }
        }

        // Sleep until next timer is due
        if (shortestRemainingDuration < 1) shortestRemainingDuration = 1;
        SDL_Delay((uint32)shortestRemainingDuration);
    }

    return 0;
}

_EXPORT int NU_ADD_TIMER(uint32 intervalMs, NU_Callback callback, void* args)
{
    NU_Timer timer;
    timer.intervalMs = intervalMs;
    timer.lastFiredTime = 0;
    timer.callback = callback;
    timer.args = args;
    timer.syncState = false;
    int timerId = Container_Add(&GUI.timers, &timer);
    return timerId;
}

_EXPORT void NU_REMOVE_TIMER(int timer)
{
    NU_Timer* _timer = Container_Get(&GUI.timers, timer);
    if (_timer) _timer->willBeRemoved = true;
}

_EXPORT void NU_SET_FRAME_CALLBACK(NU_Callback callback, void* args)
{
    GUI.frameCallback = callback;
    GUI.frameCallbackArgs = args;
}

_EXPORT void NU_REMOVE_FRAME_CALLBACK()
{
    GUI.frameCallback = NULL;
    GUI.frameCallbackArgs = NULL;
}

// -----------------------
// --- Error functions ---
// -----------------------
_EXPORT void NU_CLEAR_ERRORS()
{
    ErrorSystem_Clear(&GUI.errorSystem);
}

_EXPORT const char* NU_GET_NEXT_ERROR()
{
    return ErrorSystem_GetNextError(&GUI.errorSystem);
}

// ------------------------
// --- Colour functions ---
// ------------------------
_EXPORT NuColor NU_COLOR_FROM_HEXCODE(const char* hexcode)
{
    NuColor black = { 0, 0, 0, 255 };
    if (!hexcode) return black;
    uint32 offset = (hexcode[0] == '#') ? 1 : 0;
    hexcode += offset;
    if (hexcode[0] == '\0' || hexcode[1] == '\0' ||
        hexcode[2] == '\0' || hexcode[3] == '\0' ||
        hexcode[4] == '\0' || hexcode[5] == '\0') return black;
    int32 r1 = HexValue(hexcode[0]);
    int32 r2 = HexValue(hexcode[1]);
    int32 g1 = HexValue(hexcode[2]);
    int32 g2 = HexValue(hexcode[3]);
    int32 b1 = HexValue(hexcode[4]);
    int32 b2 = HexValue(hexcode[5]);
    if (r1 < 0 || r2 < 0 ||
        g1 < 0 || g2 < 0 ||
        b1 < 0 || b2 < 0) {
        return black;
    }
    uint8 alpha = 255;
    if (hexcode[6] != '\0') {
        if (hexcode[7] == '\0' || hexcode[8] != '\0') return black;
        int32 a1 = HexValue(hexcode[6]);
        int32 a2 = HexValue(hexcode[7]);
        if (a1 < 0 || a2 < 0) return black;
        alpha = (uint8)((a1 << 4) | a2);
    }
    NuColor color = {
        (uint8)((r1 << 4) | r2),
        (uint8)((g1 << 4) | g2),
        (uint8)((b1 << 4) | b2),
        alpha
    };
    return color;
}

// ------------------------------
// --- Screen Query Functions ---
// ------------------------------
_EXPORT void NU_GET_SCREEN_DIMENSIONS(
    const NuNode* node,
    int* screenWidthOut,
    int* screenHeightOut)
{
    Node* nodeP = (Node*)(node);
    Window* win = DisplayManager_GetNodeWindow(&GUI.displayManager, nodeP);
    *screenWidthOut = win->displayWidthPx;
    *screenHeightOut = win->displayHeightPx;
}


// ------------------------
// --- Cursor Functions ---
// ------------------------
_EXPORT void NU_SET_CURSOR_DEFAULT(void)
{
    SDL_SetCursor(GUI.cursorDefault);
}

_EXPORT void NU_SET_CURSOR_POINTER(void)
{
    SDL_SetCursor(GUI.cursorPointer);
}

_EXPORT void NU_SET_CURSOR_TEXT(void)
{
    SDL_SetCursor(GUI.cursorText);
}

_EXPORT void NU_SET_CURSOR_WAIT(void)
{
    SDL_SetCursor(GUI.cursorWait);
}

_EXPORT void NU_SET_CURSOR_CROSSHAIR(void)
{
    SDL_SetCursor(GUI.cursorCrosshair);
}

_EXPORT void NU_SET_CURSOR_MOVE(void)
{
    SDL_SetCursor(GUI.cursorMove);
}

_EXPORT void NU_SET_CURSOR_NS_RESIZE(void)
{
    SDL_SetCursor(GUI.cursorNsResize);
}

_EXPORT void NU_SET_CURSOR_EW_RESIZE(void)
{
    SDL_SetCursor(GUI.cursorEwResize);
}

_EXPORT void NU_SET_CURSOR_NWSE_RESIZE(void)
{
    SDL_SetCursor(GUI.cursorNwseResize);
}

_EXPORT void NU_SET_CURSOR_NESW_RESIZE(void)
{
    SDL_SetCursor(GUI.cursorNeswResize);
}


// -------------------------------
// --- Node Creation Functions ---
// -------------------------------
_EXPORT uint8 NU_TYPE(const NuNode* node)
{
    Node* nodeP = (Node*)(node);
    return nodeP->type;
}

_EXPORT uint32 NU_CHILD_COUNT(const NuNode* node)
{
    Node* nodeP = (Node*)(node);
    return (uint32)nodeP->childCount;
}

_EXPORT NuNode* NU_NEXT_SIBLING(const NuNode* node)
{
    Node* nodeP = (Node*)(node);
    return (NuNode*)(nodeP->nextSibling);
}

_EXPORT NuNode* NU_PREVIOUS_SIBLING(const NuNode* node)
{
    Node* nodeP = (Node*)(node);
    return (NuNode*)(nodeP->prevSibling);
}

_EXPORT NuWindow* NU_WINDOW(NuNode* parent)
{
    if (parent == NULL) return NULL;
    Node* parentP = (Node*)(parent);
    Node* node = TreeCreateNode(&GUI.tree, parentP, NU_TYPE_WINDOW);
    Stylesheet_ApplyStyleToNode(&GUI.stylesheet, node, PSEUDO_NONE);
    DisplayManager_CreateWindow(&GUI.displayManager, node, "",
        max(node->base.width, 100),
        max(node->base.height, 100)
    );
    return (NuWindow*)(node);
}

_EXPORT NuBox* NU_BOX(NuNode* parent)
{
    if (parent == NULL) return NULL;
    Node* parentP = (Node*)(parent);
    Node* node = TreeCreateNode(&GUI.tree, parentP, NU_TYPE_BOX);
    Stylesheet_ApplyStyleToNode(&GUI.stylesheet, node, PSEUDO_NONE);
    SetNodeWindowRepaint(node);
    return (NuBox*)(node);
}

_EXPORT NuFrame* NU_FRAME(NuNode* parent)
{
    if (parent == NULL) return NULL;
    Node* parentP = (Node*)(parent);
    Node* node = TreeCreateNode(&GUI.tree, parentP, NU_TYPE_FRAME);
    Stylesheet_ApplyStyleToNode(&GUI.stylesheet, node, PSEUDO_NONE);
    SetNodeWindowRepaint(node);
    return (NuFrame*)(node);
}

_EXPORT NuButton* NU_BUTTON(NuNode* parent)
{
    if (parent == NULL) return NULL;
    Node* parentP = (Node*)(parent);
    Node* node = TreeCreateNode(&GUI.tree, parentP, NU_TYPE_BUTTON);
    Stylesheet_ApplyStyleToNode(&GUI.stylesheet, node, PSEUDO_NONE);
    SetNodeWindowRepaint(node);
    return (NuButton*)(node);
}

_EXPORT NuInput* NU_INPUT(NuNode* parent)
{
    if (parent == NULL) return NULL;
    Node* parentP = (Node*)(parent);
    Node* node = TreeCreateNode(&GUI.tree, parentP, NU_TYPE_INPUT);
    TextInput textInput;
    InputText_Init(&textInput);
    node->special.input.textInputHandle = Container_Add(&GUI.textInputs, &textInput);
    Stylesheet_ApplyStyleToNode(&GUI.stylesheet, node, PSEUDO_NONE);
    SetNodeWindowRepaint(node);
    return (NuInput*)(node);
}

_EXPORT NuCanvas* NU_CANVAS(NuNode* parent)
{
    if (parent == NULL) return NULL;
    Node* parentP = (Node*)(parent);
    Node* node = TreeCreateNode(&GUI.tree, parentP, NU_TYPE_CANVAS);
    Stylesheet_ApplyStyleToNode(&GUI.stylesheet, node, PSEUDO_NONE);
    SetNodeWindowRepaint(node);
    return (NuCanvas*)(node);
}

_EXPORT NuImage* NU_IMAGE(NuNode* parent)
{
    if (parent == NULL) return NULL;
    Node* parentP = (Node*)(parent);
    Node* node = TreeCreateNode(&GUI.tree, parentP, NU_TYPE_IMAGE);
    Stylesheet_ApplyStyleToNode(&GUI.stylesheet, node, PSEUDO_NONE);
    SetNodeWindowRepaint(node);
    return (NuImage*)(node);
}

_EXPORT NuTable* NU_TABLE(NuNode* parent)
{
    if (parent == NULL) return NULL;
    Node* parentP = (Node*)(parent);
    Node* node = TreeCreateNode(&GUI.tree, parentP, NU_TYPE_TABLE);
    Stylesheet_ApplyStyleToNode(&GUI.stylesheet, node, PSEUDO_NONE);
    SetNodeWindowRepaint(node);
    return (NuTable*)(node);
}

_EXPORT NuThead* NU_THEAD(NuNode* parent)
{
    if (parent == NULL) return NULL;
    Node* parentP = (Node*)(parent);
    Node* node = TreeCreateNode(&GUI.tree, parentP, NU_TYPE_THEAD);
    Stylesheet_ApplyStyleToNode(&GUI.stylesheet, node, PSEUDO_NONE);
    SetNodeWindowRepaint(node);
    return (NuThead*)(node);
}

_EXPORT NuRow* NU_ROW(NuNode* parent)
{
    if (parent == NULL) return NULL;
    Node* parentP = (Node*)(parent);
    Node* node = TreeCreateNode(&GUI.tree, parentP, NU_TYPE_ROW);
    Stylesheet_ApplyStyleToNode(&GUI.stylesheet, node, PSEUDO_NONE);
    SetNodeWindowRepaint(node);
    return (NuRow*)(node);
}

_EXPORT void NU_DELETE_NODE(NuNode* node)
{
    Node* nodeP = (Node*)(node);
    SetNodeWindowRepaint(nodeP);
    TreeDeleteNode(&GUI.tree, nodeP, NU_DissociateNode);
}

// ------------------------------
// --- Generic Node Functions ---
// ------------------------------
_EXPORT void NU_BIND_EVENT(NuNode* node, NuEventType eventType, NU_EventCallback callback, void* args, int widgetID)
{
    EventSystem_BindEvent((Node*)(node), args, callback, eventType, widgetID);
}

_EXPORT void NU_UNBIND_EVENT(NuNode* node, NuEventType eventType)
{
    EventSystem_UnbindEvent((Node*)(node), eventType);
}

_EXPORT NuNode* NU_PARENT(const NuNode* node)
{
    Node* nodeP = (Node*)(node);
    if (nodeP->parent) return NULL;
    return (NuNode*)(nodeP->parent);
}

_EXPORT NuNode* NU_CHILD(const NuNode* node, uint32 childIndex)
{
    Node* nodeP = (Node*)(node);
    if (nodeP == NULL || childIndex >= nodeP->childCount) return NULL;
    Node* child = nodeP->firstChild;
    uint32 i = 0;
    while(child) {
        if (i == childIndex) return (NuNode*)(child);
        i++;
        child = child->nextSibling;
    }
    return NULL;
}

_EXPORT void NU_SHIFT_NODE_IN_PARENT(NuNode* node, int index)
{
    Node* nodeP = (Node*)(node);
    TreeShiftNodeInParent(&GUI.tree, nodeP, index);
    // work out the repaint
}

_EXPORT void NU_REPARENT_NODE(NuNode* node, Node* newParent)
{
    Node* nodeP = (Node*)(node);
    Node* newParentP = (Node*)(newParent);
    TreeReparentNode(&GUI.tree, nodeP, newParentP);
    // work out the repaint
}

_EXPORT const NodePublicBase* NU_BASE_GET(NuNode* node)
{
    Node* nodeP = (Node*)node;
    return &nodeP->base;
}

_EXPORT void NU_SET_PREFERRED_WIDTH(NuNode* node, uint16_t preferredWidth)
{
    Node* nodeP = (Node*)node;
    nodeP->base.preferredWidth = preferredWidth;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_PREFERRED_WIDTH;
    SetNodeWindowRepaint(nodeP);
}

// -------------------------------------
// --- Node Style Override Functions ---
// -------------------------------------
_EXPORT void NU_SET_DIR(NuNode* node, enum NuStyleDirValue value)
{
    Node* nodeP = (Node*)node;
    if (value == NU_STYLE_DIR_HORIZONTAL) {
        nodeP->layoutFlags &= ~(LAYOUT_VERTICAL);
        nodeP->overrideStyleFlags |= PROPERTY_FLAG_LAYOUT_DIR;
    }
    else {
        nodeP->layoutFlags |= LAYOUT_VERTICAL;
        nodeP->overrideStyleFlags |= PROPERTY_FLAG_LAYOUT_DIR;
    }
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_GROW(NuNode* node, enum NuStyleGrowValue value)
{
    Node* nodeP = (Node*)node;
    switch(value) {
        case NU_STYLE_GROW_VERTICAL:
            nodeP->layoutFlags |= (GROW_VERTICAL);
            nodeP->layoutFlags &= ~(GROW_HORIZONTAL);
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_GROW;
            break;
        case NU_STYLE_GROW_HORIZONTAL:
            nodeP->layoutFlags |= (GROW_HORIZONTAL);
            nodeP->layoutFlags &= ~(GROW_VERTICAL);
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_GROW;
            break;
        case NU_STYLE_GROW_BOTH:
            nodeP->layoutFlags |= (GROW_HORIZONTAL | GROW_VERTICAL);
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_GROW;
            break;
        case NU_STYLE_GROW_NONE:
            nodeP->layoutFlags &= ~(GROW_HORIZONTAL | GROW_VERTICAL);
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_GROW;
            break;
    }
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_OVERFLOW_VERTICAL(NuNode* node, enum NuStyleOverflowVerticalValue value)
{
    Node* nodeP = (Node*)node;
    switch(value) {
        case NU_STYLE_OVERFLOW_VERTICAL_SCROLL:
            nodeP->layoutFlags |= OVERFLOW_VERTICAL_SCROLL;
            nodeP->layoutFlags &= ~(OVERFLOW_VERTICAL_SCROLL_OVERLAY | OVERFLOW_VERTICAL_HIDDEN);
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_VERTICAL_SCROLL;
            break;
        case NU_STYLE_OVERFLOW_VERTICAL_SCROLL_OVERLAY:
            nodeP->layoutFlags |= OVERFLOW_VERTICAL_SCROLL_OVERLAY;
            nodeP->layoutFlags &= ~(OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_HIDDEN);
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_VERTICAL_SCROLL;
            break;
        case NU_STYLE_OVERFLOW_VERTICAL_HIDDEN:
            nodeP->layoutFlags |= OVERFLOW_VERTICAL_HIDDEN;
            nodeP->layoutFlags &= ~(OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_SCROLL_OVERLAY);
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_VERTICAL_SCROLL;
            break;
        case NU_STYLE_OVERFLOW_VERTICAL_VISIBLE:
            nodeP->layoutFlags &= ~(OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_SCROLL_OVERLAY | OVERFLOW_VERTICAL_HIDDEN);
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_VERTICAL_SCROLL;
            break;
    }
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_OVERFLOW_HORIZONTAL(NuNode* node, enum NuStyleOverflowHorizontalValue value)
{
    Node* nodeP = (Node*)node;
    switch(value) {
        case NU_STYLE_OVERFLOW_HORIZONTAL_SCROLL:
            nodeP->layoutFlags |= OVERFLOW_HORIZONTAL_SCROLL;
            nodeP->layoutFlags &= ~(OVERFLOW_HORIZONTAL_SCROLL_OVERLAY | OVERFLOW_HORIZONTAL_HIDDEN);
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_HORIZONTAL_SCROLL;
            break;
        case NU_STYLE_OVERFLOW_HORIZONTAL_SCROLL_OVERLAY:
            nodeP->layoutFlags |= OVERFLOW_HORIZONTAL_SCROLL_OVERLAY;
            nodeP->layoutFlags &= ~(OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_HIDDEN);
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_HORIZONTAL_SCROLL;
            break;
        case NU_STYLE_OVERFLOW_HORIZONTAL_HIDDEN:
            nodeP->layoutFlags |= OVERFLOW_HORIZONTAL_HIDDEN;
            nodeP->layoutFlags &= ~(OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_SCROLL_OVERLAY);
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_HORIZONTAL_SCROLL;
            break;
        case NU_STYLE_OVERFLOW_HORIZONTAL_VISIBLE:
            nodeP->layoutFlags &= ~(OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_SCROLL_OVERLAY | OVERFLOW_HORIZONTAL_HIDDEN);
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_HORIZONTAL_SCROLL;
            break;
    }
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_POSITION(NuNode* node, enum NuStylePositionValue value)
{
    Node* nodeP = (Node*)node;
    switch(value) {
        case NU_STYLE_POSITION_RELATIVE:
            nodeP->layoutFlags &= ~(POSITION_ABSOLUTE);
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_POSITION_ABSOLUTE;
            break;
        case NU_STYLE_POSITION_ABSOLUTE:
            nodeP->layoutFlags |= POSITION_ABSOLUTE;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_POSITION_ABSOLUTE;
            break;
    }
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_HIDE(NuNode* node, bool value)
{
    Node* nodeP = (Node*)node;
    if (value) {
        nodeP->layoutFlags |= HIDDEN;
        nodeP->overrideStyleFlags |= PROPERTY_FLAG_HIDDEN;
    }
    else {
        nodeP->layoutFlags &= ~(HIDDEN);
        nodeP->overrideStyleFlags |= PROPERTY_FLAG_HIDDEN;
    }
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_IGNORE_MOUSE(NuNode* node, bool value)
{
    Node* nodeP = (Node*)node;
    if (value) {
        nodeP->layoutFlags |= IGNORE_MOUSE;
        nodeP->overrideStyleFlags |= PROPERTY_FLAG_IGNORE_MOUSE;
    }
    else {
        nodeP->layoutFlags &= ~(IGNORE_MOUSE);
        nodeP->overrideStyleFlags |= PROPERTY_FLAG_IGNORE_MOUSE;
    }
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_GAP(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.gap = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_GAP;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_WIDTH(NuNode* node, uint16 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.preferredWidth = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_PREFERRED_WIDTH;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_MIN_GROW_WIDTH(NuNode* node, uint16 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.minGrowWidth = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_MIN_GROW_WIDTH;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_MAX_GROW_WIDTH(NuNode* node, uint16 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.maxGrowWidth = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_MAX_GROW_WIDTH;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_HEIGHT(NuNode* node, uint16 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.preferredHeight = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_PREFERRED_HEIGHT;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_MIN_GROW_HEIGHT(NuNode* node, uint16 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.minGrowHeight = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_MIN_GROW_HEIGHT;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_MAX_GROW_HEIGHT(NuNode* node, uint16 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.maxGrowHeight = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_MAX_GROW_HEIGHT;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_ALIGN_HORIZONTAL(NuNode* node, enum NuStyleAlignValue value)
{
    Node* nodeP = (Node*)node;
    switch(value) {
        case NU_STYLE_ALIGN_LEFT:
            nodeP->horizontalAlignment = 0;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_ALIGN_H;
            break;
        case NU_STYLE_ALIGN_CENTER:
            nodeP->horizontalAlignment = 1;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_ALIGN_H;
            break;
        case NU_STYLE_ALIGN_RIGHT:
            nodeP->horizontalAlignment = 2;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_ALIGN_H;
            break;
        default:
            break;
    }
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_ALIGN_VERTICAL(NuNode* node, enum NuStyleAlignValue value)
{
    Node* nodeP = (Node*)node;
    switch(value) {
        case NU_STYLE_ALIGN_TOP:
            nodeP->verticalAlignment = 0;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_ALIGN_V;
            break;
        case NU_STYLE_ALIGN_CENTER:
            nodeP->verticalAlignment = 1;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_ALIGN_V;
            break;
        case NU_STYLE_ALIGN_BOTTOM:
            nodeP->verticalAlignment = 2;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_ALIGN_V;
            break;
        default:
            break;
    }
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_TEXT_ALIGN_HORIZONTAL(NuNode* node, enum NuStyleAlignValue value)
{
    Node* nodeP = (Node*)node;
    switch(value) {
        case NU_STYLE_ALIGN_LEFT:
            nodeP->horizontalTextAlignment = 0;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_TEXT_ALIGN_H;
            break;
        case NU_STYLE_ALIGN_CENTER:
            nodeP->horizontalTextAlignment = 1;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_TEXT_ALIGN_H;
            break;
        case NU_STYLE_ALIGN_RIGHT:
            nodeP->horizontalTextAlignment = 2;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_TEXT_ALIGN_H;
            break;
        default:
            break;
    }
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_TEXT_ALIGN_VERTICAL(NuNode* node, enum NuStyleAlignValue value)
{
    Node* nodeP = (Node*)node;
    switch(value) {
        case NU_STYLE_ALIGN_TOP:
            nodeP->verticalTextAlignment = 0;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_TEXT_ALIGN_V;
            break;
        case NU_STYLE_ALIGN_CENTER:
            nodeP->verticalTextAlignment = 1;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_TEXT_ALIGN_V;
            break;
        case NU_STYLE_ALIGN_BOTTOM:
            nodeP->verticalTextAlignment = 2;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_TEXT_ALIGN_V;
            break;
        default:
            break;
    }
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_TOP(NuNode* node, uint16 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.top = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_TOP;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BOTTOM(NuNode* node, uint16 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.bottom = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BOTTOM;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_LEFT(NuNode* node, uint16 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.left = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_LEFT;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_RIGHT(NuNode* node, uint16 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.right = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_RIGHT;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BACKGROUND(NuNode* node, NuColor color)
{
    Node* nodeP = (Node*)node;
    nodeP->base.backgroundR = color.r;
    nodeP->base.backgroundG = color.g;
    nodeP->base.backgroundB = color.b;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BACKGROUND;
    nodeP->layoutFlags &= ~(HIDE_BACKGROUND);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BACKGROUND_NONE(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->layoutFlags |= HIDE_BACKGROUND;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_HIDE_BACKGROUND;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER_COLOR(NuNode* node, NuColor color)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderR = color.r;
    nodeP->base.borderG = color.g;
    nodeP->base.borderB = color.b;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BORDER_COLOUR;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_TEXT_COLOR(NuNode* node, NuColor color)
{
    Node* nodeP = (Node*)node;
    nodeP->textR = color.r;
    nodeP->textG = color.g;
    nodeP->textB = color.b;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_TEXT_COLOUR;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderTop = value;
    nodeP->base.borderBottom = value;
    nodeP->base.borderLeft = value;
    nodeP->base.borderRight = value;
    nodeP->overrideStyleFlags |= (
        PROPERTY_FLAG_BORDER_TOP |
        PROPERTY_FLAG_BORDER_BOTTOM |
        PROPERTY_FLAG_BORDER_LEFT |
        PROPERTY_FLAG_BORDER_RIGHT
    );
    nodeP->base.borderHairlineFlags &= ~(BORDER_TOP_HAIRLINE |
        BORDER_BOTTOM_HAIRLINE |
        BORDER_LEFT_HAIRLINE |
        BORDER_RIGHT_HAIRLINE);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER_HAIRLINE(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderTop = 1;
    nodeP->base.borderBottom = 1;
    nodeP->base.borderLeft = 1;
    nodeP->base.borderRight = 1;
    nodeP->overrideStyleFlags |= (
        PROPERTY_FLAG_BORDER_TOP |
        PROPERTY_FLAG_BORDER_BOTTOM |
        PROPERTY_FLAG_BORDER_LEFT |
        PROPERTY_FLAG_BORDER_RIGHT
    );
    nodeP->base.borderHairlineFlags |= (
        BORDER_TOP_HAIRLINE |
        BORDER_BOTTOM_HAIRLINE |
        BORDER_LEFT_HAIRLINE |
        BORDER_RIGHT_HAIRLINE
    );
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER_TOP(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderTop = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BORDER_TOP;
    nodeP->base.borderHairlineFlags &= ~(BORDER_TOP_HAIRLINE);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER_TOP_HAIRLINE(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderTop = 1;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BORDER_TOP;
    nodeP->base.borderHairlineFlags |= BORDER_TOP_HAIRLINE;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER_BOTTOM(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderBottom = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BORDER_BOTTOM;
    nodeP->base.borderHairlineFlags &= ~(BORDER_BOTTOM_HAIRLINE);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER_BOTTOM_HAIRLINE(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderBottom = 1;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BORDER_BOTTOM;
    nodeP->base.borderHairlineFlags |= BORDER_BOTTOM_HAIRLINE;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER_LEFT(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderLeft = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BORDER_LEFT;
    nodeP->base.borderHairlineFlags &= ~(BORDER_LEFT_HAIRLINE);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER_LEFT_HAIRLINE(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderLeft = 1;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BORDER_LEFT;
    nodeP->base.borderHairlineFlags |= BORDER_LEFT_HAIRLINE;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER_RIGHT(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderRight = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BORDER_RIGHT;
    nodeP->base.borderHairlineFlags &= ~(BORDER_RIGHT_HAIRLINE);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER_RIGHT_HAIRLINE(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderRight = 1;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BORDER_RIGHT;
    nodeP->base.borderHairlineFlags |= BORDER_RIGHT_HAIRLINE;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER_RADIUS(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderRadiusTl = value;
    nodeP->base.borderRadiusTr = value;
    nodeP->base.borderRadiusBl = value;
    nodeP->base.borderRadiusBr = value;
    nodeP->overrideStyleFlags |= (
        PROPERTY_FLAG_BORDER_RADIUS_TL |
        PROPERTY_FLAG_BORDER_RADIUS_TR |
        PROPERTY_FLAG_BORDER_RADIUS_BL |
        PROPERTY_FLAG_BORDER_RADIUS_BR
    );
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER_RADIUS_TOP_LEFT(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderRadiusTl = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BORDER_RADIUS_TL;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER_RADIUS_TOP_RIGHT(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderRadiusTr = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BORDER_RADIUS_TR;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER_RADIUS_BOTTOM_LEFT(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderRadiusBl = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BORDER_RADIUS_BL;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BORDER_RADIUS_BOTTOM_RIGHT(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.borderRadiusBr = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BORDER_RADIUS_BR;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_PADDING(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.padTop = value;
    nodeP->base.padBottom = value;
    nodeP->base.padLeft = value;
    nodeP->base.padRight = value;
    nodeP->overrideStyleFlags |= (
        PROPERTY_FLAG_PAD_TOP |
        PROPERTY_FLAG_PAD_BOTTOM |
        PROPERTY_FLAG_PAD_LEFT |
        PROPERTY_FLAG_PAD_RIGHT
    );
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_PADDING_TOP(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.padTop = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_PAD_TOP;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_PADDING_BOTTOM(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.padBottom = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_PAD_BOTTOM;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_PADDING_LEFT(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.padLeft = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_PAD_LEFT;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_PADDING_RIGHT(NuNode* node, uint8 value)
{
    Node* nodeP = (Node*)node;
    nodeP->base.padRight = value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_PAD_RIGHT;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_FONT(NuNode* node, const char* name)
{
    Node* nodeP = (Node*)node;
    void* foundFont = LinearStringmap_Get(&GUI.stylesheet.fontNameIndexMap, name);
    if (foundFont) {
        nodeP->fontIdx = *(uint8*)foundFont;
        nodeP->overrideStyleFlags |= PROPERTY_FLAG_FONT;
    }
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BOX_SHADOW(NuNode* node, int8 offsetX, int8 offsetY, uint8 blur, int8 spread, NuColor color)
{
    Node* nodeP = (Node*)node;
    nodeP->layoutFlags |= BOX_SHADOW;
    nodeP->base.boxShadowOffsetX = offsetX;
    nodeP->base.boxShadowOffsetY = offsetY;
    nodeP->base.boxShadowBlur = blur;
    nodeP->base.boxShadowSpread = spread;
    nodeP->base.boxShadowR = color.r;
    nodeP->base.boxShadowG = color.g;
    nodeP->base.boxShadowB = color.b;
    nodeP->base.boxShadowA = color.a;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BOX_SHADOW;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_BOX_SHADOW_NONE(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->layoutFlags &= ~(BOX_SHADOW);
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_BOX_SHADOW;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_IMAGE_SOURCE(NuImage* imageNode, const char* filepath)
{
    Node* nodeP = (Node*)imageNode;
    if (nodeP->type != NU_TYPE_IMAGE) return;
    int imageHandle = ImageResourceManager_ImageHandleFromFilepath(&GUI.imageResourceManager, filepath);

    // Decrement node reference count of previous style image (if there is one)
    if (nodeP->special.image.imageHandle != 0) {
        ImageResourceManager_DecrementImageNodeReferenceCount(&GUI.imageResourceManager, nodeP->special.image.imageHandle);
    }
    // Increment node reference count of image
    ImageResourceManager_IncrementImageNodeReferenceCount(&GUI.imageResourceManager, imageHandle);


    if (imageHandle == 0) imageHandle = ImageResourceManager_LoadImage(&GUI.imageResourceManager, &GUI.displayManager, filepath);
    nodeP->special.image.imageHandle = imageHandle;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_IMAGE;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_WIDTH_IMAGE_PIXELS(NuImage* imageNode)
{
    Node* nodeP = (Node*)imageNode;
    if (nodeP->type != NU_TYPE_IMAGE) return;
    nodeP->special.image.widthDimType = IMAGE_DIM_INTRINSIC_PIXELS;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_IMAGE_WIDTH_DIM;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_WIDTH_IMAGE_AUTHORED(NuImage* imageNode)
{
    Node* nodeP = (Node*)imageNode;
    if (nodeP->type != NU_TYPE_IMAGE) return;
    nodeP->special.image.widthDimType = IMAGE_DIM_INTRINSIC_AUTHORED;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_IMAGE_WIDTH_DIM;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_AUTHORED_SCALE(NuImage* imageNode, float value)
{
    Node* nodeP = (Node*)imageNode;
    if (nodeP->type != NU_TYPE_IMAGE) return;
    if (value < 1.0f) value = 1.0f;
    nodeP->special.image.inverseAuthoredScale = 1.0f / value;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_AUTHORED_SCALE;
}

_EXPORT void NU_SET_HEIGHT_IMAGE_PIXELS(NuImage* imageNode)
{
    Node* nodeP = (Node*)imageNode;
    if (nodeP->type != NU_TYPE_IMAGE) return;
    nodeP->special.image.heightDimType = IMAGE_DIM_INTRINSIC_PIXELS;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_IMAGE_HEIGHT_DIM;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_HEIGHT_IMAGE_AUTHORED(NuImage* imageNode)
{
    Node* nodeP = (Node*)imageNode;
    if (nodeP->type != NU_TYPE_IMAGE) return;
    nodeP->special.image.heightDimType = IMAGE_DIM_INTRINSIC_AUTHORED;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_IMAGE_HEIGHT_DIM;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_WIDTH_ASPECT(NuImage* imageNode)
{
    Node* nodeP = (Node*)imageNode;
    if (nodeP->type != NU_TYPE_IMAGE) return;

    nodeP->special.image.widthDimType = IMAGE_DIM_ASPECT;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_IMAGE_WIDTH_DIM;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_HEIGHT_ASPECT(NuImage* imageNode)
{
    Node* nodeP = (Node*)imageNode;
    if (nodeP->type != NU_TYPE_IMAGE) return;

    nodeP->special.image.heightDimType = IMAGE_DIM_ASPECT;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_IMAGE_HEIGHT_DIM;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_IMAGE_REPEAT(NuImage* imageNode, enum NuStyleImageRepeatValue value)
{
    Node* nodeP = (Node*)imageNode;
    if (nodeP->type != NU_TYPE_IMAGE) return;

    switch(value) {
        case NU_STYLE_IMAGE_REPEAT_NONE:
            nodeP->special.image.repeat = IMAGE_REPEAT_NONE;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_IMAGE_REPEAT;
            break;
        case NU_STYLE_IMAGE_REPEAT_HORIZONTAL:
            nodeP->special.image.repeat = IMAGE_REPEAT_HORIZONTAL;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_IMAGE_REPEAT;
            break;
        case NU_STYLE_IMAGE_REPEAT_VERTICAL:
            nodeP->special.image.repeat = IMAGE_REPEAT_VERTICAL;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_IMAGE_REPEAT;
            break;
        case NU_STYLE_IMAGE_REPEAT_BOTH:
            nodeP->special.image.repeat = IMAGE_REPEAT_BOTH;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_IMAGE_REPEAT;
            break;
    }
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_SET_IMAGE_FILTER(NuImage* imageNode, enum NuStyleImageFilterValue value)
{
    Node* nodeP = (Node*)imageNode;
    if (nodeP->type != NU_TYPE_IMAGE) return;

    switch(value) {
        case NU_STYLE_IMAGE_FILTER_LINEAR:
            nodeP->special.image.filter = IMAGE_FILTER_LINEAR;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_IMAGE_FILTER;
            break;
        case NU_STYLE_IMAGE_FILTER_NEAREST:
            nodeP->special.image.filter = IMAGE_FILTER_NEAREST;
            nodeP->overrideStyleFlags |= PROPERTY_FLAG_IMAGE_FILTER;
            break;
    }
    SetNodeWindowRepaint(nodeP);
}

// --------------------------------------------
// --- Node Style Remove Override Functions ---
// --------------------------------------------
_EXPORT void NU_INHERIT_DIR(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_LAYOUT_DIR);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_LAYOUT_DIR);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_GROW(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_GROW);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_GROW);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_OVERFLOW_VERTICAL(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_VERTICAL_SCROLL);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_VERTICAL_SCROLL);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_OVERFLOW_HORIZONTAL(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_HORIZONTAL_SCROLL);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_HORIZONTAL_SCROLL);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_POSITION(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_POSITION_ABSOLUTE);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_POSITION_ABSOLUTE);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_HIDE(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_HIDDEN);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_HIDDEN);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_IGNORE_MOUSE(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_IGNORE_MOUSE);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_IGNORE_MOUSE);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_GAP(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_GAP);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_GAP);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_WIDTH(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_PREFERRED_WIDTH);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_PREFERRED_WIDTH);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_MIN_WIDTH(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_MIN_GROW_WIDTH);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_MIN_GROW_WIDTH);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_MAX_WIDTH(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_MAX_GROW_WIDTH);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_MAX_GROW_WIDTH);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_HEIGHT(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_PREFERRED_HEIGHT);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_PREFERRED_HEIGHT);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_MIN_HEIGHT(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_MIN_GROW_HEIGHT);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_MIN_GROW_HEIGHT);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_MAX_HEIGHT(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_MAX_GROW_HEIGHT);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_MAX_GROW_HEIGHT);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_ALIGN_HORIZONTAL(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_ALIGN_H);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_ALIGN_H);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_ALIGN_VERTICAL(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_ALIGN_V);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_ALIGN_V);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_TEXT_ALIGN_HORIZONTAL(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_TEXT_ALIGN_H);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_TEXT_ALIGN_H);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_TEXT_ALIGN_VERTICAL(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_TEXT_ALIGN_V);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_TEXT_ALIGN_V);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_TOP(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_TOP);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_TOP);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_BOTTOM(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_BOTTOM);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BOTTOM);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_LEFT(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_LEFT);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_LEFT);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_RIGHT(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_RIGHT);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_RIGHT);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_BACKGROUND(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_BACKGROUND);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BACKGROUND);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_BACKGROUND_NONE(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_HIDE_BACKGROUND);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_HIDE_BACKGROUND);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_BORDER_COLOR(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_BORDER_COLOUR);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_COLOUR);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_TEXT_COLOR(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_TEXT_COLOUR);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_TEXT_COLOUR);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_BORDER(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(
        PROPERTY_FLAG_BORDER_TOP |
        PROPERTY_FLAG_BORDER_BOTTOM |
        PROPERTY_FLAG_BORDER_LEFT |
        PROPERTY_FLAG_BORDER_RIGHT
    );
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_TOP);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_BOTTOM);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_LEFT);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_RIGHT);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_BORDER_TOP(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_BORDER_TOP);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_TOP);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_BORDER_BOTTOM(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_BORDER_BOTTOM);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_BOTTOM);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_BORDER_LEFT(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_BORDER_LEFT);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_LEFT);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_BORDER_RIGHT(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_BORDER_RIGHT);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_RIGHT);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_BORDER_RADIUS(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(
        PROPERTY_FLAG_BORDER_RADIUS_TL |
        PROPERTY_FLAG_BORDER_RADIUS_TR |
        PROPERTY_FLAG_BORDER_RADIUS_BL |
        PROPERTY_FLAG_BORDER_RADIUS_BR
    );
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_RADIUS_TL);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_RADIUS_TR);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_RADIUS_BL);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_RADIUS_BR);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_BORDER_RADIUS_TOP_LEFT(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_BORDER_RADIUS_TL);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_RADIUS_TL);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_BORDER_RADIUS_TOP_RIGHT(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_BORDER_RADIUS_TR);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_RADIUS_TR);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_BORDER_RADIUS_BOTTOM_LEFT(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_BORDER_RADIUS_BL);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_RADIUS_BL);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_BORDER_RADIUS_BOTTOM_RIGHT(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_BORDER_RADIUS_BR);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BORDER_RADIUS_BR);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_PADDING(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(
        PROPERTY_FLAG_PAD_TOP |
        PROPERTY_FLAG_PAD_BOTTOM |
        PROPERTY_FLAG_PAD_LEFT |
        PROPERTY_FLAG_PAD_RIGHT
    );
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_PAD_TOP);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_PAD_BOTTOM);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_PAD_LEFT);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_PAD_RIGHT);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_PADDING_TOP(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_PAD_TOP);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_PAD_TOP);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_PADDING_BOTTOM(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_PAD_BOTTOM);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_PAD_BOTTOM);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_PADDING_LEFT(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_PAD_LEFT);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_PAD_LEFT);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_PADDING_RIGHT(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_PAD_RIGHT);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_PAD_RIGHT);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_FONT(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_FONT);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_FONT);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_BOX_SHADOW(NuNode* node)
{
    Node* nodeP = (Node*)node;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_BOX_SHADOW);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_BOX_SHADOW);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_IMAGE_SOURCE(NuImage* imageNode)
{
    Node* nodeP = (Node*)imageNode;
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_IMAGE); // no need to type check here -> stylesheet does that
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_IMAGE);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_IMAGE_WIDTH_DIM(NuImage* imageNode)
{
    Node* nodeP = (Node*)imageNode; // no need to type check here -> stylesheet does that
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_IMAGE_WIDTH_DIM);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_IMAGE_WIDTH_DIM);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_IMAGE_HEIGHT_DIM(NuImage* imageNode)
{
    Node* nodeP = (Node*)imageNode; // no need to type check here -> stylesheet does that
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_IMAGE_HEIGHT_DIM);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_IMAGE_HEIGHT_DIM);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_AUTHORED_SCALE(NuImage* imageNode)
{
    Node* nodeP = (Node*)imageNode; // no need to type check here -> stylesheet does that
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_AUTHORED_SCALE);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_AUTHORED_SCALE);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_IMAGE_REPEAT(NuImage* imageNode)
{
    Node* nodeP = (Node*)imageNode; // no need to type check here -> stylesheet does that
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_IMAGE_REPEAT);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_IMAGE_REPEAT);
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INHERIT_IMAGE_FILTER(NuImage* imageNode)
{
    Node* nodeP = (Node*)imageNode; // no need to type check here -> stylesheet does that
    nodeP->overrideStyleFlags &= ~(PROPERTY_FLAG_IMAGE_FILTER);
    Stylesheet_ApplyStyleAttributeToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP), PROPERTY_FLAG_IMAGE_FILTER);
    SetNodeWindowRepaint(nodeP);
}


// ------------------------------------
// --- Node Type Specific Functions ---
// ------------------------------------
_EXPORT void NU_WINDOW_SET_TITLE(NuWindow* window, const char* string)
{
    Node* nodeP = (Node*)(window);
    Window* win = Windows_Window(&GUI.displayManager.windows, nodeP->windowID);
    SDL_SetWindowTitle(win->sdlWin, string);
}

_EXPORT void NU_WINDOW_SET_FULLSCREEN(NuWindow* window)
{
    Node* nodeP = (Node*)(window);
    Window* win = Windows_Window(&GUI.displayManager.windows, nodeP->windowID);
    Uint32 flags = SDL_GetWindowFlags(win->sdlWin);
    if (flags & SDL_WINDOW_FULLSCREEN) return;
    SDL_SetWindowFullscreen(win->sdlWin, true);
    win->repaint = true;
}

_EXPORT void NU_WINDOW_SET_WINDOWED(NuWindow* window)
{
    Node* nodeP = (Node*)(window);
    Window* win = Windows_Window(&GUI.displayManager.windows, nodeP->windowID);
    Uint32 flags = SDL_GetWindowFlags(win->sdlWin);
    if (!(flags & SDL_WINDOW_FULLSCREEN)) return;
    SDL_SetWindowFullscreen(win->sdlWin, false);
    win->repaint = true;
}

_EXPORT void NU_BOX_SET_TEXT_CONTENT(NuBox* box, char* string)
{
    Node* nodeP = (Node*)box;
    nodeP->special.text.textContent = string;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_BUTTON_SET_TEXT_CONTENT(NuButton* button, char* string)
{
    Node* nodeP = (Node*)button;
    nodeP->special.text.textContent = string;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INPUT_SET_TEXT_CONTENT(NuNode* node, char* string)
{
    Node* nodeP = (Node*)(node);
    Font* font = Stylesheet_Get_Font(&GUI.stylesheet, nodeP->fontIdx);
    TextInput* textInput = Container_Get(&GUI.textInputs, nodeP->special.input.textInputHandle);
    InputText_SetText(textInput, nodeP, font, string);
    TriggerOnInputChangedEvent(nodeP, "");
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_INPUT_FOCUS(NuInput* input)
{
    Node* nodeP = (Node*)(input);

    Node* prevFocusedNode = GUI.focused_node;
    GUI.focused_node = nodeP;


    if (GUI.focused_node != prevFocusedNode)
    {
        // Defocus prev focused input node
        if (prevFocusedNode != NULL)
        {
            TextInput* textInput = Container_Get(&GUI.textInputs, prevFocusedNode->special.input.textInputHandle);
            InputText_Defocus(textInput);

            // Trigger defocus event
            TriggerOnInputDefocusEvent(prevFocusedNode);

            // Remove focus style prev focused node
            if (prevFocusedNode == GUI.hovered_node) {
                Stylesheet_ApplyStyleToNode(&GUI.stylesheet, GUI.focused_node, PSEUDO_HOVER);
            }
            else if (prevFocusedNode == GUI.mouse_down_node) {
                Stylesheet_ApplyStyleToNode(&GUI.stylesheet, GUI.focused_node, PSEUDO_PRESS);
            }
            else {
                Stylesheet_ApplyStyleToNode(&GUI.stylesheet, prevFocusedNode, PSEUDO_NONE);
            }
            SetNodeWindowRepaint(prevFocusedNode);
        }

        // Focus on input node
        Stylesheet_ApplyStyleToNode(&GUI.stylesheet, GUI.focused_node, PSEUDO_FOCUS);
        Font* font = Stylesheet_Get_Font(&GUI.stylesheet, GUI.focused_node->fontIdx);
        TextInput* textInput = Container_Get(&GUI.textInputs, GUI.focused_node->special.input.textInputHandle);
        InputText_MousePlaceCursor(textInput, GUI.focused_node, font, 1000000.0f, false);
        SDL_StartTextInput(DisplayManager_GetNodeSDLWindow(&GUI.displayManager, GUI.focused_node));
        SetNodeWindowRepaint(GUI.focused_node);

        // Defer offsets calculation
        textInput->updateOffsetsPostLayout = true;

        // Trigger focus event
        TriggerOnInputFocusEvent(nodeP);
    }
}

_EXPORT const char* NU_INPUT_GET_TEXT_CONTENT(const NuInput* input)
{
    Node* nodeP = (Node*)(input);
    TextInput* textInput = Container_Get(&GUI.textInputs, nodeP->special.input.textInputHandle);
    return textInput->buffer;
}


// ----------------------------
// --- Node Query Functions ---
// ----------------------------
_EXPORT bool NU_IS_SHOWN(const NuNode* node)
{
    Node* nodeP = (Node*)(node);
    return !(nodeP->layoutFlags & HIDDEN);
}

_EXPORT void NU_GROW_VERTICAL(NuNode* node)
{
    Node* nodeP = (Node*)(node);
    nodeP->layoutFlags |= GROW_VERTICAL;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_GROW;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_GROW_HORIZONTAL(NuNode* node)
{
    Node* nodeP = (Node*)(node);
    nodeP->layoutFlags |= GROW_HORIZONTAL;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_GROW;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_GROW_BOTH(NuNode* node)
{
    Node* nodeP = (Node*)(node);
    nodeP->layoutFlags |= GROW_VERTICAL;
    nodeP->layoutFlags |= GROW_HORIZONTAL;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_GROW;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_GROW_NONE(NuNode* node)
{
    Node* nodeP = (Node*)(node);
    nodeP->layoutFlags &= ~GROW_VERTICAL;
    nodeP->layoutFlags &= ~GROW_HORIZONTAL;
    nodeP->overrideStyleFlags |= PROPERTY_FLAG_GROW;
    SetNodeWindowRepaint(nodeP);
}

_EXPORT int NU_DOES_DESCEND(const NuNode* node, NuNode* ancestor)
{
    if (node == NULL || ancestor == NULL) return 0;
    Node* nodeP = (Node*)(node);
    Node* ancestorP = (Node*)(ancestor);
    Node* currP = nodeP->parent;
    while(currP != NULL) {
        if (currP == ancestorP) return 1;
        currP = currP->parent;
    }
    return 0;
}


// -----------------------------
// --- Node Getter Functions ---
// -----------------------------
_EXPORT NuWindow* NU_ROOT_NODE()
{
    return (NuWindow*)(GUI.tree.root);
}

_EXPORT NuNode* NU_HOVERED_NODE()
{
    return (NuNode*)(GUI.hovered_node);
}

_EXPORT NuNode* NU_NODE_WITH_ID(const char* id)
{
    int* indexGet = LinearStringmap_Get(&GUI.stylesheet.idIndexMap, id);
    if (indexGet) {
        int index = *indexGet;
        void* found = Hashmap_Get(&GUI.idStyleIndexToNodeMap, &index);
        if (found == NULL) return NULL;
        Node* node = *(Node**)found;
        return (NuNode*)(node);
    }
    return NULL;
}

_EXPORT NuNode* NU_FIRST_DESCENDENT_WITH_CLASS(const NuNode* node, const char* class)
{

    int* indexGet = LinearStringmap_Get(&GUI.stylesheet.classIndexMap, class);
    if (!indexGet) return NULL;

    Node* nodeP = (Node*)(node);
    NuNode* result = NULL;
    BreadthFirstSearch_Reset(&GUI.bfs, nodeP);
    Node* bfsNode;
    while(BreadthFirstSearch_Next(&GUI.bfs, &bfsNode)) {
        if (bfsNode->classStyleIndex == *indexGet) {
            result = (NuNode*)(bfsNode);
            break;
        }
    }
    return result;
}

_EXPORT NuNode* NU_FIRST_DESCENDENT_WITH_TYPE(const NuNode* node, uint8 type)
{
    Node* nodeP = (Node*)(node);
    NuNode* result = NULL;
    BreadthFirstSearch_Reset(&GUI.bfs, nodeP);
    Node* bfsNode;
    while(BreadthFirstSearch_Next(&GUI.bfs, &bfsNode)) {
        if (bfsNode->type == type) {
            result = (NuNode*)(bfsNode);
            break;
        }
    }
    return result;
}

// --------------------------------------
// --- Style Class Creation Functions ---
// --------------------------------------
_EXPORT int NU_CLASS_STYLE(const char* class)
{
    int32* classFound = LinearStringmap_Get(&GUI.stylesheet.classIndexMap, class);
    if (classFound) return *classFound;
    StyleItem* style = Array_PushEmptyZero(&GUI.stylesheet.items);
    style->hoverPseudoItemIndex = -1;
    style->pressPseudoItemIndex = -1;
    style->focusPseudoItemIndex = -1;
    int32 index = Array_Length(&GUI.stylesheet.items) - 1;
    LinearStringmap_Set(&GUI.stylesheet.classIndexMap, class, &index);
    return index;
}

_EXPORT int NU_CLASS_HOVER_STYLE(int classStyleID)
{
    if (Stylesheet_IsNotClassStyle(classStyleID)) return -1;
    StyleItem* classStyle = Array_Get(&GUI.stylesheet.items, classStyleID);
    if (classStyle->hoverPseudoItemIndex != -1) return classStyle->hoverPseudoItemIndex;

    StyleItem* pseudoStyle = Array_PushEmptyZero(&GUI.stylesheet.items);
    pseudoStyle->hoverPseudoItemIndex = -1;
    pseudoStyle->pressPseudoItemIndex = -1;
    pseudoStyle->focusPseudoItemIndex = -1;
    int32 index = Array_Length(&GUI.stylesheet.items) - 1;

    classStyle->hoverPseudoItemIndex = index;
    return index;
}

_EXPORT int NU_CLASS_PRESS_STYLE(int classStyleID)
{
    if (Stylesheet_IsNotClassStyle(classStyleID)) return -1;
    StyleItem* classStyle = Array_Get(&GUI.stylesheet.items, classStyleID);
    if (classStyle->pressPseudoItemIndex != -1) return classStyle->pressPseudoItemIndex;

    StyleItem* pseudoStyle = Array_PushEmptyZero(&GUI.stylesheet.items);
    pseudoStyle->hoverPseudoItemIndex = -1;
    pseudoStyle->pressPseudoItemIndex = -1;
    pseudoStyle->focusPseudoItemIndex = -1;
    int32 index = Array_Length(&GUI.stylesheet.items) - 1;

    classStyle->pressPseudoItemIndex = index;
    return index;
}

_EXPORT int NU_CLASS_FOCUS_STYLE(int classStyleID)
{
    if (Stylesheet_IsNotClassStyle(classStyleID)) return -1;
    StyleItem* classStyle = Array_Get(&GUI.stylesheet.items, classStyleID);
    if (classStyle->focusPseudoItemIndex != -1) return classStyle->focusPseudoItemIndex;

    StyleItem* pseudoStyle = Array_PushEmptyZero(&GUI.stylesheet.items);
    pseudoStyle->hoverPseudoItemIndex = -1;
    pseudoStyle->pressPseudoItemIndex = -1;
    pseudoStyle->focusPseudoItemIndex = -1;
    int32 index = Array_Length(&GUI.stylesheet.items) - 1;

    classStyle->focusPseudoItemIndex = index;
    return index;
}

_EXPORT void NU_STYLE_DIR(int styleID, enum NuStyleDirValue value)
{
    bool changed = false;
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    if (value == NU_STYLE_DIR_HORIZONTAL) {
        item->layoutFlags &= ~(LAYOUT_VERTICAL);
        item->propertyFlags |= PROPERTY_FLAG_LAYOUT_DIR;
        changed = true;
    }
    else {
        item->layoutFlags |= LAYOUT_VERTICAL;
        item->propertyFlags |= PROPERTY_FLAG_LAYOUT_DIR;
        changed = true;
    }
    GUI.reapplyStylesheet |= changed && (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_GROW(int styleID, enum NuStyleGrowValue value)
{
    bool changed = false;
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    switch(value) {
        case NU_STYLE_GROW_VERTICAL:
            item->layoutFlags |= (GROW_VERTICAL);
            item->layoutFlags &= ~(GROW_HORIZONTAL);
            item->propertyFlags |= PROPERTY_FLAG_GROW;
            changed = true;
            break;
        case NU_STYLE_GROW_HORIZONTAL:
            item->layoutFlags |= (GROW_HORIZONTAL);
            item->layoutFlags &= ~(GROW_VERTICAL);
            item->propertyFlags |= PROPERTY_FLAG_GROW;
            changed = true;
            break;
        case NU_STYLE_GROW_BOTH:
            item->layoutFlags |= (GROW_HORIZONTAL | GROW_VERTICAL);
            item->propertyFlags |= PROPERTY_FLAG_GROW;
            changed = true;
            break;
        case NU_STYLE_GROW_NONE:
            item->layoutFlags &= ~(GROW_HORIZONTAL | GROW_VERTICAL);
            item->propertyFlags |= PROPERTY_FLAG_GROW;
            changed = true;
            break;
    }
    GUI.reapplyStylesheet |= changed && (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_OVERFLOW_VERTICAL(int styleID, enum NuStyleOverflowVerticalValue value)
{
    bool changed = false;
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    switch(value) {
        case NU_STYLE_OVERFLOW_VERTICAL_SCROLL:
            item->layoutFlags |= OVERFLOW_VERTICAL_SCROLL;
            item->layoutFlags &= ~(OVERFLOW_VERTICAL_SCROLL_OVERLAY | OVERFLOW_VERTICAL_HIDDEN);
            item->propertyFlags |= PROPERTY_FLAG_VERTICAL_SCROLL;
            changed = true;
            break;
        case NU_STYLE_OVERFLOW_VERTICAL_SCROLL_OVERLAY:
            item->layoutFlags |= OVERFLOW_VERTICAL_SCROLL_OVERLAY;
            item->layoutFlags &= ~(OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_HIDDEN);
            item->propertyFlags |= PROPERTY_FLAG_VERTICAL_SCROLL;
            changed = true;
            break;
        case NU_STYLE_OVERFLOW_VERTICAL_HIDDEN:
            item->layoutFlags |= OVERFLOW_VERTICAL_HIDDEN;
            item->layoutFlags &= ~(OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_SCROLL_OVERLAY);
            item->propertyFlags |= PROPERTY_FLAG_VERTICAL_SCROLL;
            changed = true;
            break;
        case NU_STYLE_OVERFLOW_VERTICAL_VISIBLE:
            item->layoutFlags &= ~(OVERFLOW_VERTICAL_SCROLL | OVERFLOW_VERTICAL_SCROLL_OVERLAY | OVERFLOW_VERTICAL_HIDDEN);
            item->propertyFlags |= PROPERTY_FLAG_VERTICAL_SCROLL;
            changed = true;
            break;
    }
    GUI.reapplyStylesheet |= changed && (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_OVERFLOW_HORIZONTAL(int styleID, enum NuStyleOverflowHorizontalValue value)
{
    bool changed = false;
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    switch(value) {
        case NU_STYLE_OVERFLOW_HORIZONTAL_SCROLL:
            item->layoutFlags |= OVERFLOW_HORIZONTAL_SCROLL;
            item->layoutFlags &= ~(OVERFLOW_HORIZONTAL_SCROLL_OVERLAY | OVERFLOW_HORIZONTAL_HIDDEN);
            item->propertyFlags |= PROPERTY_FLAG_HORIZONTAL_SCROLL;
            break;
        case NU_STYLE_OVERFLOW_HORIZONTAL_SCROLL_OVERLAY:
            item->layoutFlags |= OVERFLOW_HORIZONTAL_SCROLL_OVERLAY;
            item->layoutFlags &= ~(OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_HIDDEN);
            item->propertyFlags |= PROPERTY_FLAG_HORIZONTAL_SCROLL;
            break;
        case NU_STYLE_OVERFLOW_HORIZONTAL_HIDDEN:
            item->layoutFlags |= OVERFLOW_HORIZONTAL_HIDDEN;
            item->layoutFlags &= ~(OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_SCROLL_OVERLAY);
            item->propertyFlags |= PROPERTY_FLAG_HORIZONTAL_SCROLL;
            break;
        case NU_STYLE_OVERFLOW_HORIZONTAL_VISIBLE:
            item->layoutFlags &= ~(OVERFLOW_HORIZONTAL_SCROLL | OVERFLOW_HORIZONTAL_SCROLL_OVERLAY | OVERFLOW_HORIZONTAL_HIDDEN);
            item->propertyFlags |= PROPERTY_FLAG_HORIZONTAL_SCROLL;
            break;
    }
    GUI.reapplyStylesheet |= changed && (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_POSITION(int styleID, enum NuStylePositionValue value)
{
    bool changed = false;
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    switch(value) {
        case NU_STYLE_POSITION_RELATIVE:
            item->layoutFlags &= ~(POSITION_ABSOLUTE);
            item->propertyFlags |= PROPERTY_FLAG_POSITION_ABSOLUTE;
            changed = true;
            break;
        case NU_STYLE_POSITION_ABSOLUTE:
            item->layoutFlags |= POSITION_ABSOLUTE;
            item->propertyFlags |= PROPERTY_FLAG_POSITION_ABSOLUTE;
            changed = true;
            break;
    }
    GUI.reapplyStylesheet |= changed && (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_HIDE(int styleID, bool value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    if (value) {
        item->layoutFlags |= HIDDEN;
        item->propertyFlags |= PROPERTY_FLAG_HIDDEN;
    }
    else {
        item->layoutFlags &= ~(HIDDEN);
        item->propertyFlags |= PROPERTY_FLAG_HIDDEN;
    }
    GUI.reapplyStylesheet || (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_IGNORE_MOUSE(int styleID, bool value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    if (value) {
        item->layoutFlags |= IGNORE_MOUSE;
        item->propertyFlags |= PROPERTY_FLAG_IGNORE_MOUSE;
    }
    else {
        item->layoutFlags &= ~(IGNORE_MOUSE);
        item->propertyFlags |= PROPERTY_FLAG_IGNORE_MOUSE;
    }
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_GAP(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->gap = value;
    item->propertyFlags |= PROPERTY_FLAG_GAP;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_WIDTH(int styleID, uint16 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->preferredWidth = value;
    item->propertyFlags |= PROPERTY_FLAG_PREFERRED_WIDTH;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_MIN_GROW_WIDTH(int styleID, uint16 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->minGrowWidth = value;
    item->propertyFlags |= PROPERTY_FLAG_MIN_GROW_WIDTH;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_MAX_GROW_WIDTH(int styleID, uint16 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->maxGrowWidth = value;
    item->propertyFlags |= PROPERTY_FLAG_MAX_GROW_WIDTH;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_HEIGHT(int styleID, uint16 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->layoutFlags &= ~(GROW_VERTICAL);
    item->preferredHeight = value;
    item->propertyFlags |= PROPERTY_FLAG_PREFERRED_HEIGHT;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_MIN_GROW_HEIGHT(int styleID, uint16 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->minGrowHeight = value;
    item->propertyFlags |= PROPERTY_FLAG_MIN_GROW_HEIGHT;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_MAX_GROW_HEIGHT(int styleID, uint16 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->maxGrowHeight = value;
    item->propertyFlags |= PROPERTY_FLAG_MAX_GROW_HEIGHT;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_ALIGN_HORIZONTAL(int styleID, enum NuStyleAlignValue value)
{
    bool changed = false;
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    switch(value) {
        case NU_STYLE_ALIGN_LEFT:
            item->horizontalAlignment = 0;
            item->propertyFlags |= PROPERTY_FLAG_ALIGN_H;
            changed = true;
            break;
        case NU_STYLE_ALIGN_CENTER:
            item->horizontalAlignment = 1;
            item->propertyFlags |= PROPERTY_FLAG_ALIGN_H;
            changed = true;
            break;
        case NU_STYLE_ALIGN_RIGHT:
            item->horizontalAlignment = 2;
            item->propertyFlags |= PROPERTY_FLAG_ALIGN_H;
            changed = true;
            break;
        default:
            break;
    }
    GUI.reapplyStylesheet |= changed && (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_ALIGN_VERTICAL(int styleID, enum NuStyleAlignValue value)
{
    bool changed = false;
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    switch(value) {
        case NU_STYLE_ALIGN_TOP:
            item->verticalAlignment = 0;
            item->propertyFlags |= PROPERTY_FLAG_ALIGN_V;
            changed = true;
            break;
        case NU_STYLE_ALIGN_CENTER:
            item->verticalAlignment = 1;
            item->propertyFlags |= PROPERTY_FLAG_ALIGN_V;
            changed = true;
            break;
        case NU_STYLE_ALIGN_BOTTOM:
            item->verticalAlignment = 2;
            item->propertyFlags |= PROPERTY_FLAG_ALIGN_V;
            changed = true;
            break;
        default:
            break;
    }
    GUI.reapplyStylesheet |= changed && (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_TEXT_ALIGN_HORIZONTAL(int styleID, enum NuStyleAlignValue value)
{
    bool changed = false;
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    switch(value) {
        case NU_STYLE_ALIGN_LEFT:
            item->horizontalTextAlignment = 0;
            item->propertyFlags |= PROPERTY_FLAG_TEXT_ALIGN_H;
            changed = true;
            break;
        case NU_STYLE_ALIGN_CENTER:
            item->horizontalTextAlignment = 1;
            item->propertyFlags |= PROPERTY_FLAG_TEXT_ALIGN_H;
            changed = true;
            break;
        case NU_STYLE_ALIGN_RIGHT:
            item->horizontalTextAlignment = 2;
            item->propertyFlags |= PROPERTY_FLAG_TEXT_ALIGN_H;
            changed = true;
            break;
        default:
            break;
    }
    GUI.reapplyStylesheet |= changed && (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_TEXT_ALIGN_VERTICAL(int styleID, enum NuStyleAlignValue value)
{
    bool changed = false;
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    switch(value) {
        case NU_STYLE_ALIGN_TOP:
            item->verticalTextAlignment = 0;
            item->propertyFlags |= PROPERTY_FLAG_TEXT_ALIGN_V;
            changed = true;
            break;
        case NU_STYLE_ALIGN_CENTER:
            item->verticalTextAlignment = 1;
            item->propertyFlags |= PROPERTY_FLAG_TEXT_ALIGN_V;
            changed = true;
            break;
        case NU_STYLE_ALIGN_BOTTOM:
            item->verticalTextAlignment = 2;
            item->propertyFlags |= PROPERTY_FLAG_TEXT_ALIGN_V;
            changed = true;
            break;
        default:
            break;
    }
    GUI.reapplyStylesheet |= changed && (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_TEXT_OVERFLOW_ELLIPSES(int styleID, bool value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    if (value) {
        item->layoutFlags |= TEXT_OVERFLOW_ELLIPSES;
        item->propertyFlags |= PROPERTY_FLAG_TEXT_OVERFLOW;
    }
    else {
        item->layoutFlags &= ~(TEXT_OVERFLOW_ELLIPSES);
    }
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_LEFT(int styleID, int16 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->propertyFlags |= PROPERTY_FLAG_LEFT;
    item->left = value;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_RIGHT(int styleID, int16 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->propertyFlags |= PROPERTY_FLAG_RIGHT;
    item->right = value;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_TOP(int styleID, int16 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->propertyFlags |= PROPERTY_FLAG_TOP;
    item->top = value;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BOTTOM(int styleID, int16 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->propertyFlags |= PROPERTY_FLAG_BOTTOM;
    item->bottom = value;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BACKGROUND(int styleID, NuColor color)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->backgroundR = color.r;
    item->backgroundG = color.g;
    item->backgroundB = color.b;
    item->propertyFlags |= PROPERTY_FLAG_BACKGROUND;
    item->propertyFlags &= ~(PROPERTY_FLAG_HIDE_BACKGROUND);
    item->propertyFlags &= ~(HIDE_BACKGROUND);
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BACKGROUND_NONE(int styleID)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->propertyFlags |= PROPERTY_FLAG_HIDE_BACKGROUND;
    item->layoutFlags |= HIDE_BACKGROUND;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER_COLOR(int styleID, NuColor color)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->borderR = color.r;
    item->borderG = color.g;
    item->borderB = color.b;
    item->propertyFlags |= PROPERTY_FLAG_BORDER_COLOUR;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_TEXT_COLOR(int styleID, NuColor color)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->textR = color.r;
    item->textG = color.g;
    item->textB = color.b;
    item->propertyFlags |= PROPERTY_FLAG_TEXT_COLOUR;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->borderTop = value;
    item->borderBottom = value;
    item->borderLeft = value;
    item->borderRight = value;
    item->propertyFlags |= (PROPERTY_FLAG_BORDER_TOP |
        PROPERTY_FLAG_BORDER_BOTTOM |
        PROPERTY_FLAG_BORDER_LEFT |
        PROPERTY_FLAG_BORDER_RIGHT);
    item->borderHairlineFlags &= ~(BORDER_TOP_HAIRLINE |
        BORDER_BOTTOM_HAIRLINE |
        BORDER_LEFT_HAIRLINE |
        BORDER_RIGHT_HAIRLINE);
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER_HAIRLINE(int styleID)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->borderTop = 1;
    item->borderBottom = 1;
    item->borderLeft = 1;
    item->borderRight = 1;
    item->propertyFlags |= (PROPERTY_FLAG_BORDER_TOP |
        PROPERTY_FLAG_BORDER_BOTTOM |
        PROPERTY_FLAG_BORDER_LEFT |
        PROPERTY_FLAG_BORDER_RIGHT);
    item->borderHairlineFlags |= (BORDER_TOP_HAIRLINE |
        BORDER_BOTTOM_HAIRLINE |
        BORDER_LEFT_HAIRLINE |
        BORDER_RIGHT_HAIRLINE);
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER_TOP(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->propertyFlags |= PROPERTY_FLAG_BORDER_TOP;
    item->borderTop = value;
    item->borderHairlineFlags &= ~(BORDER_TOP_HAIRLINE);
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER_TOP_HAIRLINE(int styleID)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->propertyFlags |= PROPERTY_FLAG_BORDER_TOP;
    item->borderTop = 1;
    item->borderHairlineFlags |= BORDER_TOP_HAIRLINE;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER_BOTTOM(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->propertyFlags |= PROPERTY_FLAG_BORDER_BOTTOM;
    item->borderBottom = value;
    item->borderHairlineFlags &= ~(BORDER_BOTTOM_HAIRLINE);   // FIXED: was BORDER_TOP_HAIRLINE
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER_BOTTOM_HAIRLINE(int styleID)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->propertyFlags |= PROPERTY_FLAG_BORDER_BOTTOM;
    item->borderBottom = 1;
    item->borderHairlineFlags |= BORDER_BOTTOM_HAIRLINE;      // FIXED: was BORDER_TOP_HAIRLINE
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER_LEFT(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->propertyFlags |= PROPERTY_FLAG_BORDER_LEFT;
    item->borderLeft = value;
    item->borderHairlineFlags &= ~(BORDER_LEFT_HAIRLINE);     // ADDED for consistency
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER_LEFT_HAIRLINE(int styleID)        // NEW
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->propertyFlags |= PROPERTY_FLAG_BORDER_LEFT;
    item->borderLeft = 1;
    item->borderHairlineFlags |= BORDER_LEFT_HAIRLINE;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER_RIGHT(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->propertyFlags |= PROPERTY_FLAG_BORDER_RIGHT;
    item->borderRight = value;
    item->borderHairlineFlags &= ~(BORDER_RIGHT_HAIRLINE);    // ADDED for consistency
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER_RIGHT_HAIRLINE(int styleID)       // NEW
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->propertyFlags |= PROPERTY_FLAG_BORDER_RIGHT;
    item->borderRight = 1;
    item->borderHairlineFlags |= BORDER_RIGHT_HAIRLINE;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER_RADIUS(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->borderRadiusTl = value;
    item->borderRadiusTr = value;
    item->borderRadiusBl = value;
    item->borderRadiusBr = value;
    item->propertyFlags |= (
        PROPERTY_FLAG_BORDER_RADIUS_TL |
        PROPERTY_FLAG_BORDER_RADIUS_TR |
        PROPERTY_FLAG_BORDER_RADIUS_BL |
        PROPERTY_FLAG_BORDER_RADIUS_BR
    );
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER_RADIUS_TOP_LEFT(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->borderRadiusTl = value;
    item->propertyFlags |= PROPERTY_FLAG_BORDER_RADIUS_TL;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER_RADIUS_TOP_RIGHT(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->borderRadiusTr = value;
    item->propertyFlags |= PROPERTY_FLAG_BORDER_RADIUS_TR;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER_RADIUS_BOTTOM_LEFT(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->borderRadiusBl = value;
    item->propertyFlags |= PROPERTY_FLAG_BORDER_RADIUS_BL;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BORDER_RADIUS_BOTTOM_RIGHT(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->borderRadiusBr = value;
    item->propertyFlags |= PROPERTY_FLAG_BORDER_RADIUS_BR;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_PADDING(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->padTop = value;
    item->padBottom = value;
    item->padLeft = value;
    item->padRight = value;
    item->propertyFlags |= PROPERTY_FLAG_PAD_TOP;
    item->propertyFlags |= PROPERTY_FLAG_PAD_BOTTOM;
    item->propertyFlags |= PROPERTY_FLAG_PAD_LEFT;
    item->propertyFlags |= PROPERTY_FLAG_PAD_RIGHT;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_PADDING_TOP(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->padTop = value;
    item->propertyFlags |= PROPERTY_FLAG_PAD_TOP;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_PADDING_BOTTOM(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->padBottom = value;
    item->propertyFlags |= PROPERTY_FLAG_PAD_BOTTOM;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_PADDING_LEFT(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->padRight = value;
    item->propertyFlags |= PROPERTY_FLAG_PAD_RIGHT;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_PADDING_RIGHT(int styleID, uint8 value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->padLeft = value;
    item->propertyFlags |= PROPERTY_FLAG_PAD_LEFT;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_FONT(int styleID, const char* name)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    void* foundFont = LinearStringmap_Get(&GUI.stylesheet.fontNameIndexMap, name);
    if (foundFont) {
        item->fontIdx = *(uint8*)foundFont;
        item->propertyFlags |= PROPERTY_FLAG_FONT;
    }
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BOX_SHADOW(int styleID, int8 offsetX, int8 offsetY, uint8 blur, int8 spread, NuColor color)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->layoutFlags |= BOX_SHADOW;
    item->boxShadowOffsetX = offsetX;
    item->boxShadowOffsetY = offsetY;
    item->boxShadowBlur = blur;
    item->boxShadowSpread = spread;
    item->boxShadowR = color.r;
    item->boxShadowG = color.g;
    item->boxShadowB = color.b;
    item->boxShadowA = color.a;
    item->propertyFlags |= PROPERTY_FLAG_BOX_SHADOW;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_BOX_SHADOW_NODE(int styleID)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->layoutFlags &= ~(BOX_SHADOW);
    item->propertyFlags |= PROPERTY_FLAG_BOX_SHADOW;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_IMAGE_SOURCE(int styleID, const char* filepath)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    int imageHandle = ImageResourceManager_ImageHandleFromFilepath(&GUI.imageResourceManager, filepath);

    // Decrement style reference count of previous style image (if there is one)
    if (item->imageHandle != 0) {
        ImageResourceManager_DecrementImageStyleReferenceCount(&GUI.imageResourceManager, item->imageHandle);
    }
    // Increment style reference count of image
    ImageResourceManager_IncrementImageStyleReferenceCount(&GUI.imageResourceManager, imageHandle);

    if (imageHandle == 0) imageHandle = ImageResourceManager_LoadImage(&GUI.imageResourceManager, &GUI.displayManager, filepath);
    item->imageHandle = imageHandle;
    item->propertyFlags |= PROPERTY_FLAG_IMAGE;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_WIDTH_IMAGE_PIXELS(int styleID)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->imageWidthDimType = IMAGE_DIM_INTRINSIC_PIXELS;
    item->propertyFlags |= PROPERTY_FLAG_IMAGE_WIDTH_DIM;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_WIDTH_IMAGE_AUTHORED(int styleID)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->imageWidthDimType = IMAGE_DIM_INTRINSIC_AUTHORED;
    item->propertyFlags |= PROPERTY_FLAG_IMAGE_WIDTH_DIM;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_AUTHORED_SCALE(int styleID, float value)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    if (value < 1.0f) value = 1.0f;
    item->imageInverseAuthoredScale = 1.0f / value;
    item->propertyFlags |= PROPERTY_FLAG_AUTHORED_SCALE;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_HEIGHT_IMAGE_PIXELS(int styleID)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->imageHeightDimType = IMAGE_DIM_INTRINSIC_PIXELS;
    item->propertyFlags |= PROPERTY_FLAG_IMAGE_HEIGHT_DIM;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_HEIGHT_IMAGE_AUTHORED(int styleID)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->imageHeightDimType = IMAGE_DIM_INTRINSIC_AUTHORED;
    item->propertyFlags |= PROPERTY_FLAG_IMAGE_HEIGHT_DIM;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_WIDTH_ASPECT(int styleID)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->imageWidthDimType = IMAGE_DIM_ASPECT;
    item->propertyFlags |= PROPERTY_FLAG_IMAGE_WIDTH_DIM;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_HEIGHT_ASPECT(int styleID)
{
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    item->imageHeightDimType = IMAGE_DIM_ASPECT;
    item->propertyFlags |= PROPERTY_FLAG_IMAGE_HEIGHT_DIM;
    GUI.reapplyStylesheet |= (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_IMAGE_REPEAT(int styleID, enum NuStyleImageRepeatValue value)
{
    bool changed = false;
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    switch(value) {
        case NU_STYLE_IMAGE_REPEAT_NONE:
            item->imageRepeat = IMAGE_REPEAT_NONE;
            item->propertyFlags |= PROPERTY_FLAG_IMAGE_REPEAT;
            changed = true;
            break;
        case NU_STYLE_IMAGE_REPEAT_HORIZONTAL:
            item->imageRepeat = IMAGE_REPEAT_HORIZONTAL;
            item->propertyFlags |= PROPERTY_FLAG_IMAGE_REPEAT;
            changed = true;
            break;
        case NU_STYLE_IMAGE_REPEAT_VERTICAL:
            item->imageRepeat = IMAGE_REPEAT_VERTICAL;
            item->propertyFlags |= PROPERTY_FLAG_IMAGE_REPEAT;
            changed = true;
            break;
        case NU_STYLE_IMAGE_REPEAT_BOTH:
            item->imageRepeat = IMAGE_REPEAT_BOTH;
            item->propertyFlags |= PROPERTY_FLAG_IMAGE_REPEAT;
            changed = true;
            break;
    }
    GUI.reapplyStylesheet |= changed && (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

_EXPORT void NU_STYLE_IMAGE_FILTER(int styleID, enum NuStyleImageFilterValue value)
{
    bool changed = false;
    StyleItem* item = Array_Get(&GUI.stylesheet.items, styleID);
    switch(value) {
        case NU_STYLE_IMAGE_FILTER_LINEAR:
            item->imageFilter = IMAGE_FILTER_LINEAR;
            item->propertyFlags |= PROPERTY_FLAG_IMAGE_FILTER;
            changed = true;
            break;
        case NU_STYLE_IMAGE_FILTER_NEAREST:
            item->imageFilter = IMAGE_FILTER_NEAREST;
            item->propertyFlags |= PROPERTY_FLAG_IMAGE_FILTER;
            changed = true;
            break;
    }
    GUI.reapplyStylesheet |= changed && (Stylesheet_IsNotClassStyle(styleID) || item->referenceCount > 0);
}

// ---------------------------------------
// --- Scrollbar Thumb Style Functions ---
// ---------------------------------------
// Helper
static inline void ScrollbarThumb_SetBaseValue(uint8_t* baseValue, uint8_t* hoverValue, uint8_t* pressValue, uint64_t flag, uint8_t value) {
    *baseValue = value;
    // Pseudo thumb styles must inherit from the base thumb style whatever they do not override
    if (!(GUI.stylesheet.scrollbarStyle.hoverThumb.styleFlags & flag)) {
        *hoverValue = value;
    }
    if (!(GUI.stylesheet.scrollbarStyle.pressThumb.styleFlags & flag)) {
        *pressValue = value;
    }
}

_EXPORT void NU_SCROLLBAR_THUMB_MIN_LENGTH(uint8_t value) {
    StylesheetScrollThumbStyle* baseThumb = &GUI.stylesheet.scrollbarStyle.baseThumb;
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbMinLength, &hoverThumb->thumbMinLength, &pressThumb->thumbMinLength, SCROLLBAR_THUMB_STYLE_FLAG_MIN_LENGTH, value);
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_HOVER_MIN_LENGTH(uint8_t value) {
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    hoverThumb->thumbMinLength = value;
    hoverThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_MIN_LENGTH;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_PRESS_MIN_LENGTH(uint8_t value) {
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    pressThumb->thumbMinLength = value;
    pressThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_MIN_LENGTH;
    GUI.reapplyStylesheet = true;
}
//---
_EXPORT void NU_SCROLLBAR_THUMB_THICKNESS(uint8_t value) {
    StylesheetScrollThumbStyle* baseThumb = &GUI.stylesheet.scrollbarStyle.baseThumb;
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbThickness, &hoverThumb->thumbThickness, &pressThumb->thumbThickness, SCROLLBAR_THUMB_STYLE_FLAG_THICKNESS, value);
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_HOVER_THICKNESS(uint8_t value) {
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    hoverThumb->thumbThickness = value;
    hoverThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_THICKNESS;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_PRESS_THICKNESS(uint8_t value) {
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    pressThumb->thumbThickness = value;
    pressThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_THICKNESS;
    GUI.reapplyStylesheet = true;
}
//---

_EXPORT void NU_SCROLLBAR_THUMB_BORDER(uint8_t value) {
    StylesheetScrollThumbStyle* baseThumb = &GUI.stylesheet.scrollbarStyle.baseThumb;
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderTop, &hoverThumb->thumbBorderTop, &pressThumb->thumbBorderTop, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_TOP, value);
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderBottom, &hoverThumb->thumbBorderBottom, &pressThumb->thumbBorderBottom, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_BOTTOM, value);
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderLeft, &hoverThumb->thumbBorderLeft, &pressThumb->thumbBorderLeft, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_LEFT, value);
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderRight, &hoverThumb->thumbBorderRight, &pressThumb->thumbBorderRight, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RIGHT, value);
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER(uint8_t value) {
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    hoverThumb->thumbBorderTop = value;
    hoverThumb->thumbBorderBottom = value;
    hoverThumb->thumbBorderLeft = value;
    hoverThumb->thumbBorderRight = value;
    hoverThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_TOP |
                              SCROLLBAR_THUMB_STYLE_FLAG_BORDER_BOTTOM |
                              SCROLLBAR_THUMB_STYLE_FLAG_BORDER_LEFT |
                              SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RIGHT;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER(uint8_t value) {
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    pressThumb->thumbBorderTop = value;
    pressThumb->thumbBorderBottom = value;
    pressThumb->thumbBorderLeft = value;
    pressThumb->thumbBorderRight = value;
    pressThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_TOP |
                              SCROLLBAR_THUMB_STYLE_FLAG_BORDER_BOTTOM |
                              SCROLLBAR_THUMB_STYLE_FLAG_BORDER_LEFT |
                              SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RIGHT;
    GUI.reapplyStylesheet = true;
}

//---

_EXPORT void NU_SCROLLBAR_THUMB_BORDER_TOP(uint8_t value) {
    StylesheetScrollThumbStyle* baseThumb = &GUI.stylesheet.scrollbarStyle.baseThumb;
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderTop, &hoverThumb->thumbBorderTop, &pressThumb->thumbBorderTop, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_TOP, value);
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_TOP(uint8_t value) {
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    hoverThumb->thumbBorderTop = value;
    hoverThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_TOP;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_TOP(uint8_t value) {
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    pressThumb->thumbBorderTop = value;
    pressThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_TOP;
    GUI.reapplyStylesheet = true;
}

//---

_EXPORT void NU_SCROLLBAR_THUMB_BORDER_BOTTOM(uint8_t value) {
    StylesheetScrollThumbStyle* baseThumb = &GUI.stylesheet.scrollbarStyle.baseThumb;
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderBottom, &hoverThumb->thumbBorderBottom, &pressThumb->thumbBorderBottom, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_BOTTOM, value);
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_BOTTOM(uint8_t value) {
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    hoverThumb->thumbBorderBottom = value;
    hoverThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_BOTTOM;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_BOTTOM(uint8_t value) {
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    pressThumb->thumbBorderBottom = value;
    pressThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_BOTTOM;
    GUI.reapplyStylesheet = true;
}

//---

_EXPORT void NU_SCROLLBAR_THUMB_BORDER_LEFT(uint8_t value) {
    StylesheetScrollThumbStyle* baseThumb = &GUI.stylesheet.scrollbarStyle.baseThumb;
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderLeft, &hoverThumb->thumbBorderLeft, &pressThumb->thumbBorderLeft, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_LEFT, value);
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_LEFT(uint8_t value) {
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    hoverThumb->thumbBorderLeft = value;
    hoverThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_LEFT;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_LEFT(uint8_t value) {
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    pressThumb->thumbBorderLeft = value;
    pressThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_LEFT;
    GUI.reapplyStylesheet = true;
}

//---


_EXPORT void NU_SCROLLBAR_THUMB_BORDER_RIGHT(uint8_t value) {
    StylesheetScrollThumbStyle* baseThumb = &GUI.stylesheet.scrollbarStyle.baseThumb;
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderRight, &hoverThumb->thumbBorderRight, &pressThumb->thumbBorderRight, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RIGHT, value);
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_RIGHT(uint8_t value) {
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    hoverThumb->thumbBorderRight = value;
    hoverThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RIGHT;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_RIGHT(uint8_t value) {
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    pressThumb->thumbBorderRight = value;
    pressThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RIGHT;
    GUI.reapplyStylesheet = true;
}

//---

_EXPORT void NU_SCROLLBAR_THUMB_BORDER_RADIUS(uint8_t value) {
    StylesheetScrollThumbStyle* baseThumb = &GUI.stylesheet.scrollbarStyle.baseThumb;
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderRadiusTl, &hoverThumb->thumbBorderRadiusTl, &pressThumb->thumbBorderRadiusTl, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_TL, value);
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderRadiusTr, &hoverThumb->thumbBorderRadiusTr, &pressThumb->thumbBorderRadiusTr, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_TR, value);
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderRadiusBl, &hoverThumb->thumbBorderRadiusBl, &pressThumb->thumbBorderRadiusBl, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_BL, value);
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderRadiusBr, &hoverThumb->thumbBorderRadiusBr, &pressThumb->thumbBorderRadiusBr, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_BR, value);
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_RADIUS(uint8_t value) {
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    hoverThumb->thumbBorderRadiusTl = value;
    hoverThumb->thumbBorderRadiusTr = value;
    hoverThumb->thumbBorderRadiusBl = value;
    hoverThumb->thumbBorderRadiusBr = value;
    hoverThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_TL |
                              SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_TR |
                              SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_BL |
                              SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_BR;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_RADIUS(uint8_t value) {
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    pressThumb->thumbBorderRadiusTl = value;
    pressThumb->thumbBorderRadiusTr = value;
    pressThumb->thumbBorderRadiusBl = value;
    pressThumb->thumbBorderRadiusBr = value;
    pressThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_TL |
                              SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_TR |
                              SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_BL |
                              SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_BR;
    GUI.reapplyStylesheet = true;
}

//---

_EXPORT void NU_SCROLLBAR_THUMB_BORDER_RADIUS_TOP_LEFT(uint8_t value) {
    StylesheetScrollThumbStyle* baseThumb = &GUI.stylesheet.scrollbarStyle.baseThumb;
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderRadiusTl, &hoverThumb->thumbBorderRadiusTl, &pressThumb->thumbBorderRadiusTl, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_TL, value);
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_RADIUS_TOP_LEFT(uint8_t value) {
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    hoverThumb->thumbBorderRadiusTl = value;
    hoverThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_TL;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_RADIUS_TOP_LEFT(uint8_t value) {
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    pressThumb->thumbBorderRadiusTl = value;
    pressThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_TL;
    GUI.reapplyStylesheet = true;
}

//---

_EXPORT void NU_SCROLLBAR_THUMB_BORDER_RADIUS_TOP_RIGHT(uint8_t value) {
    StylesheetScrollThumbStyle* baseThumb = &GUI.stylesheet.scrollbarStyle.baseThumb;
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderRadiusTr, &hoverThumb->thumbBorderRadiusTr, &pressThumb->thumbBorderRadiusTr, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_TR, value);
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_RADIUS_TOP_RIGHT(uint8_t value) {
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    hoverThumb->thumbBorderRadiusTr = value;
    hoverThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_TR;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_RADIUS_TOP_RIGHT(uint8_t value) {
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    pressThumb->thumbBorderRadiusTr = value;
    pressThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_TR;
    GUI.reapplyStylesheet = true;
}

//---

_EXPORT void NU_SCROLLBAR_THUMB_BORDER_RADIUS_BOTTOM_LEFT(uint8_t value) {
    StylesheetScrollThumbStyle* baseThumb = &GUI.stylesheet.scrollbarStyle.baseThumb;
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderRadiusBl, &hoverThumb->thumbBorderRadiusBl, &pressThumb->thumbBorderRadiusBl, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_BL, value);
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_RADIUS_BOTTOM_LEFT(uint8_t value) {
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    hoverThumb->thumbBorderRadiusBl = value;
    hoverThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_BL;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_RADIUS_BOTTOM_LEFT(uint8_t value) {
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    pressThumb->thumbBorderRadiusBl = value;
    pressThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_BL;
    GUI.reapplyStylesheet = true;
}

//---

_EXPORT void NU_SCROLLBAR_THUMB_BORDER_RADIUS_BOTTOM_RIGHT(uint8_t value) {
    StylesheetScrollThumbStyle* baseThumb = &GUI.stylesheet.scrollbarStyle.baseThumb;
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    ScrollbarThumb_SetBaseValue(&baseThumb->thumbBorderRadiusBr, &hoverThumb->thumbBorderRadiusBr, &pressThumb->thumbBorderRadiusBr, SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_BR, value);
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_RADIUS_BOTTOM_RIGHT(uint8_t value) {
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    hoverThumb->thumbBorderRadiusBr = value;
    hoverThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_BR;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_RADIUS_BOTTOM_RIGHT(uint8_t value) {
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    pressThumb->thumbBorderRadiusBr = value;
    pressThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_RADIUS_BR;
    GUI.reapplyStylesheet = true;
}

//---

_EXPORT void NU_SCROLLBAR_THUMB_BACKGROUND(NuColor color) {
    StylesheetScrollThumbStyle* baseThumb = &GUI.stylesheet.scrollbarStyle.baseThumb;
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    baseThumb->thumbBackgroundR = color.r;
    baseThumb->thumbBackgroundG = color.g;
    baseThumb->thumbBackgroundB = color.b;
    baseThumb->thumbBackgroundA = 255;

    if (!(hoverThumb->styleFlags & SCROLLBAR_THUMB_STYLE_FLAG_BACKGROUND)) {
        hoverThumb->thumbBackgroundR = color.r;
        hoverThumb->thumbBackgroundG = color.g;
        hoverThumb->thumbBackgroundB = color.b;
        hoverThumb->thumbBackgroundA = 255;
    }
    if (!(pressThumb->styleFlags & SCROLLBAR_THUMB_STYLE_FLAG_BACKGROUND)) {
        pressThumb->thumbBackgroundR = color.r;
        pressThumb->thumbBackgroundG = color.g;
        pressThumb->thumbBackgroundB = color.b;
        pressThumb->thumbBackgroundA = 255;
    }
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_HOVER_BACKGROUND(NuColor color) {
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    hoverThumb->thumbBackgroundR = color.r;
    hoverThumb->thumbBackgroundG = color.g;
    hoverThumb->thumbBackgroundB = color.b;
    hoverThumb->thumbBackgroundA = 255;
    hoverThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BACKGROUND;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_PRESS_BACKGROUND(NuColor color) {
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    pressThumb->thumbBackgroundR = color.r;
    pressThumb->thumbBackgroundG = color.g;
    pressThumb->thumbBackgroundB = color.b;
    pressThumb->thumbBackgroundA = 255;
    pressThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BACKGROUND;
    GUI.reapplyStylesheet = true;
}

//---

_EXPORT void NU_SCROLLBAR_THUMB_BORDER_COLOR(NuColor color) {
    StylesheetScrollThumbStyle* baseThumb = &GUI.stylesheet.scrollbarStyle.baseThumb;
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    baseThumb->thumbBorderR = color.r;
    baseThumb->thumbBorderG = color.g;
    baseThumb->thumbBorderB = color.b;
    baseThumb->thumbBorderA = 255;

    if (!(hoverThumb->styleFlags & SCROLLBAR_THUMB_STYLE_FLAG_BORDER_COLOUR)) {
        hoverThumb->thumbBorderR = color.r;
        hoverThumb->thumbBorderG = color.g;
        hoverThumb->thumbBorderB = color.b;
        hoverThumb->thumbBorderA = 255;
    }
    if (!(pressThumb->styleFlags & SCROLLBAR_THUMB_STYLE_FLAG_BORDER_COLOUR)) {
        pressThumb->thumbBorderR = color.r;
        pressThumb->thumbBorderG = color.g;
        pressThumb->thumbBorderB = color.b;
        hoverThumb->thumbBorderA = 255;
    }
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_HOVER_BORDER_COLOR(NuColor color) {
    StylesheetScrollThumbStyle* hoverThumb = &GUI.stylesheet.scrollbarStyle.hoverThumb;
    hoverThumb->thumbBorderR = color.r;
    hoverThumb->thumbBorderG = color.g;
    hoverThumb->thumbBorderB = color.b;
    hoverThumb->thumbBorderA = 255;
    hoverThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_COLOUR;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_THUMB_PRESS_BORDER_COLOR(NuColor color) {
    StylesheetScrollThumbStyle* pressThumb = &GUI.stylesheet.scrollbarStyle.pressThumb;
    pressThumb->thumbBorderR = color.r;
    pressThumb->thumbBorderG = color.g;
    pressThumb->thumbBorderB = color.b;
    pressThumb->thumbBorderA = 255;
    pressThumb->styleFlags |= SCROLLBAR_THUMB_STYLE_FLAG_BORDER_COLOUR;
    GUI.reapplyStylesheet = true;
}

//---

_EXPORT void NU_SCROLLBAR_TRACK_PADDING(uint8_t value) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackPadTop = value;
    track->trackPadBottom = value;
    track->trackPadLeft = value;
    track->trackPadRight = value;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_TRACK_PADDING_TOP(uint8_t value) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackPadTop = value;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_TRACK_PADDING_BOTTOM(uint8_t value) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackPadBottom = value;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_TRACK_PADDING_LEFT(uint8_t value) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackPadLeft = value;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_TRACK_PADDING_RIGHT(uint8_t value) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackPadRight = value;
    GUI.reapplyStylesheet = true;
}

//---

_EXPORT void NU_SCROLLBAR_TRACK_BORDER_TOP(uint8_t value) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackBorderTop = value;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_TRACK_BORDER_BOTTOM(uint8_t value) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackBorderBottom = value;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_TRACK_BORDER_LEFT(uint8_t value) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackBorderLeft = value;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_TRACK_BORDER_RIGHT(uint8_t value) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackBorderRight = value;
    GUI.reapplyStylesheet = true;
}

//---

_EXPORT void NU_SCROLLBAR_TRACK_BORDER_RADIUS(uint8_t value) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackBorderRadiusTl = value;
    track->trackBorderRadiusTr = value;
    track->trackBorderRadiusBl = value;
    track->trackBorderRadiusBr = value;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_TRACK_BORDER_RADIUS_TOP_LEFT(uint8_t value) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackBorderRadiusTl = value;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_TRACK_BORDER_RADIUS_TOP_RIGHT(uint8_t value) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackBorderRadiusTr = value;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_TRACK_BORDER_RADIUS_BOTTOM_LEFT(uint8_t value) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackBorderRadiusBl = value;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_TRACK_BORDER_RADIUS_BOTTOM_RIGHT(uint8_t value) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackBorderRadiusBr = value;
    GUI.reapplyStylesheet = true;
}

//---

_EXPORT void NU_SCROLLBAR_TRACK_BACKGROUND(NuColor color) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackBackgroundR = color.r;
    track->trackBackgroundG = color.g;
    track->trackBackgroundB = color.b;
    track->trackBackgroundA = color.a;
    GUI.reapplyStylesheet = true;
}

_EXPORT void NU_SCROLLBAR_TRACK_BORDER_COLOR(NuColor color) {
    Stylesheet_Scrollbar_Style* track = &GUI.stylesheet.scrollbarStyle;
    track->trackBorderR = color.r;
    track->trackBorderG = color.g;
    track->trackBorderB = color.b;
    track->trackBorderA = color.a;
    GUI.reapplyStylesheet = true;
}

// --------------------------
// --- Type Style Getters ---
// --------------------------
_EXPORT int NU_DEFAULT_STYLE()           { return 0; }

_EXPORT int NU_WINDOW_TYPE_STYLE()       { return Stylesheet_TagStyleItemIndex(NU_TYPE_WINDOW, PSEUDO_NONE); }
_EXPORT int NU_WINDOW_TYPE_HOVER_STYLE() { return Stylesheet_TagStyleItemIndex(NU_TYPE_WINDOW, PSEUDO_HOVER); }
_EXPORT int NU_WINDOW_TYPE_PRESS_STYLE() { return Stylesheet_TagStyleItemIndex(NU_TYPE_WINDOW, PSEUDO_PRESS); }

_EXPORT int NU_BOX_TYPE_STYLE()          { return Stylesheet_TagStyleItemIndex(NU_TYPE_BOX, PSEUDO_NONE); }
_EXPORT int NU_BOX_TYPE_HOVER_STYLE()    { return Stylesheet_TagStyleItemIndex(NU_TYPE_BOX, PSEUDO_HOVER); }
_EXPORT int NU_BOX_TYPE_PRESS_STYLE()    { return Stylesheet_TagStyleItemIndex(NU_TYPE_BOX, PSEUDO_PRESS); }

_EXPORT int NU_BUTTON_TYPE_STYLE()       { return Stylesheet_TagStyleItemIndex(NU_TYPE_BUTTON, PSEUDO_NONE); }
_EXPORT int NU_BUTTON_TYPE_HOVER_STYLE() { return Stylesheet_TagStyleItemIndex(NU_TYPE_BUTTON, PSEUDO_HOVER); }
_EXPORT int NU_BUTTON_TYPE_PRESS_STYLE() { return Stylesheet_TagStyleItemIndex(NU_TYPE_BUTTON, PSEUDO_PRESS); }

_EXPORT int NU_INPUT_TYPE_STYLE()        { return Stylesheet_TagStyleItemIndex(NU_TYPE_INPUT, PSEUDO_NONE); }
_EXPORT int NU_INPUT_TYPE_HOVER_STYLE()  { return Stylesheet_TagStyleItemIndex(NU_TYPE_INPUT, PSEUDO_HOVER); }
_EXPORT int NU_INPUT_TYPE_PRESS_STYLE()  { return Stylesheet_TagStyleItemIndex(NU_TYPE_INPUT, PSEUDO_PRESS); }
_EXPORT int NU_INPUT_TYPE_FOCUS_STYLE()  { return Stylesheet_TagStyleItemIndex(NU_TYPE_INPUT, PSEUDO_FOCUS); }

_EXPORT int NU_CANVAS_TYPE_STYLE()       { return Stylesheet_TagStyleItemIndex(NU_TYPE_CANVAS, PSEUDO_NONE); }
_EXPORT int NU_CANVAS_TYPE_HOVER_STYLE() { return Stylesheet_TagStyleItemIndex(NU_TYPE_CANVAS, PSEUDO_HOVER); }
_EXPORT int NU_CANVAS_TYPE_PRESS_STYLE() { return Stylesheet_TagStyleItemIndex(NU_TYPE_CANVAS, PSEUDO_PRESS); }

_EXPORT int NU_IMAGE_TYPE_STYLE()        { return Stylesheet_TagStyleItemIndex(NU_TYPE_IMAGE, PSEUDO_NONE); }
_EXPORT int NU_IMAGE_TYPE_HOVER_STYLE()  { return Stylesheet_TagStyleItemIndex(NU_TYPE_IMAGE, PSEUDO_HOVER); }
_EXPORT int NU_IMAGE_TYPE_PRESS_STYLE()  { return Stylesheet_TagStyleItemIndex(NU_TYPE_IMAGE, PSEUDO_PRESS); }

_EXPORT int NU_TABLE_TYPE_STYLE()        { return Stylesheet_TagStyleItemIndex(NU_TYPE_TABLE, PSEUDO_NONE); }
_EXPORT int NU_TABLE_TYPE_HOVER_STYLE()  { return Stylesheet_TagStyleItemIndex(NU_TYPE_TABLE, PSEUDO_HOVER); }
_EXPORT int NU_TABLE_TYPE_PRESS_STYLE()  { return Stylesheet_TagStyleItemIndex(NU_TYPE_TABLE, PSEUDO_PRESS); }

_EXPORT int NU_THEAD_TYPE_STYLE()        { return Stylesheet_TagStyleItemIndex(NU_TYPE_THEAD, PSEUDO_NONE); }
_EXPORT int NU_THEAD_TYPE_HOVER_STYLE()  { return Stylesheet_TagStyleItemIndex(NU_TYPE_THEAD, PSEUDO_HOVER); }
_EXPORT int NU_THEAD_TYPE_PRESS_STYLE()  { return Stylesheet_TagStyleItemIndex(NU_TYPE_THEAD, PSEUDO_PRESS); }

_EXPORT int NU_ROW_TYPE_STYLE()          { return Stylesheet_TagStyleItemIndex(NU_TYPE_ROW, PSEUDO_NONE); }
_EXPORT int NU_ROW_TYPE_HOVER_STYLE()    { return Stylesheet_TagStyleItemIndex(NU_TYPE_ROW, PSEUDO_HOVER); }
_EXPORT int NU_ROW_TYPE_PRESS_STYLE()    { return Stylesheet_TagStyleItemIndex(NU_TYPE_ROW, PSEUDO_PRESS); }

_EXPORT int NU_FRAME_TYPE_STYLE()        { return Stylesheet_TagStyleItemIndex(NU_TYPE_FRAME, PSEUDO_NONE); }
_EXPORT int NU_FRAME_TYPE_HOVER_STYLE()  { return Stylesheet_TagStyleItemIndex(NU_TYPE_FRAME, PSEUDO_HOVER); }
_EXPORT int NU_FRAME_TYPE_PRESS_STYLE()  { return Stylesheet_TagStyleItemIndex(NU_TYPE_FRAME, PSEUDO_PRESS); }

_EXPORT void NU_SET_CLASS(NuNode* node, const char* class)
{
    Node* nodeP = (Node*)(node);
    int* styleIndexGet = LinearStringmap_Get(&GUI.stylesheet.classIndexMap, class);
    if (styleIndexGet && nodeP->classStyleIndex != *styleIndexGet) {

        // Decrement reference counter of old item (if it exists)
        if (nodeP->classStyleIndex != -1) {
            StyleItem* oldItem = Array_Get(&GUI.stylesheet.items, nodeP->classStyleIndex);
            oldItem->referenceCount--;
        }

        // Increment reference counter of new item
        StyleItem* newItem = Array_Get(&GUI.stylesheet.items, *styleIndexGet);
        newItem->referenceCount++;

        nodeP->classStyleIndex = *styleIndexGet;

        // Update styling
        Stylesheet_ApplyStyleToNode(&GUI.stylesheet, nodeP, NODE_PSEUDO(nodeP));
        SetNodeWindowRepaint(nodeP);
    }
}

_EXPORT void NU_REMOVE_CLASS(NuNode* node)
{
    Node* nodeP = (Node*)(node);
    if (nodeP->classStyleIndex == -1) return;

    // Decrement reference counter of the style item
    StyleItem* newItem = Array_Get(&GUI.stylesheet.items, nodeP->classStyleIndex);
    newItem->referenceCount--;

    nodeP->classStyleIndex = -1;

    // Update styling
    if (nodeP == GUI.scroll_mouse_down_node) {
        Stylesheet_ApplyStyleToNode(&GUI.stylesheet, nodeP, PSEUDO_PRESS);
    } else if (nodeP == GUI.hovered_node) {
        Stylesheet_ApplyStyleToNode(&GUI.stylesheet, nodeP, PSEUDO_HOVER);
    } else if (nodeP == GUI.focused_node) {
        Stylesheet_ApplyStyleToNode(&GUI.stylesheet, nodeP, PSEUDO_FOCUS);
    } else {
        Stylesheet_ApplyStyleToNode(&GUI.stylesheet, nodeP, PSEUDO_NONE);
    }
    SetNodeWindowRepaint(nodeP);
}

_EXPORT void NU_LOAD_FONT(const char* name, int size, int weight, const char* filepathTTF)
{
    void* foundFont = LinearStringmap_Get(&GUI.stylesheet.fontNameIndexMap, name);
    if (!foundFont)
    {
        Font* createFont = Array_PushEmpty(&GUI.stylesheet.fonts);
        uint8 createFontIndex = Array_Length(&GUI.stylesheet.fonts) - 1;
        Font_Init(createFont, filepathTTF, size, weight);
        LinearStringmap_Set(&GUI.stylesheet.fontNameIndexMap, name, &createFontIndex);
    }
}

_EXPORT bool NU_UNLOAD_IMAGE(const char* filepath)
{
    int imageHandle = ImageResourceManager_LoadImage(&GUI.imageResourceManager, &GUI.displayManager, filepath);
    return ImageResourceManager_FreeImage(&GUI.imageResourceManager, &GUI.displayManager, imageHandle);
}

_EXPORT int NU_WIDGET(NuNode* widgetRoot,
    NuWidgetCreateCallback createCB,
    NuWidgetUpdateCallback updateCB,
    void* createCB_Args,
    void* updateCB_Args)
{
    // Widget already assigned to root
    if (((Node*)(widgetRoot))->widgetID != -1) return ((Node*)(widgetRoot))->widgetID;

    NU_Widget widget;
    widget.root = (Node*)(widgetRoot);
    widget.updateCB = updateCB;
    widget.updateCB_Args = updateCB_Args;
    int widgetID = Container_Add(&GUI.widgets, &widget);
    if (createCB) createCB(widgetRoot, widgetID, createCB_Args);

    return widgetID;
}

_EXPORT void NU_WIDGET_UPDATE(int widgetID)
{
    NU_Widget* widget = Container_Get(&GUI.widgets, widgetID);
    widget->updateCB((NuNode*)(widget), widget->updateCB_Args, NULL);
}

_EXPORT void NU_WIDGET_DELETE(int widgetID, bool deleteRoot)
{
    NU_Widget* widget = Container_Get(&GUI.widgets, widgetID);
    widget->root->widgetID = -1; // unassign
    if (deleteRoot) TreeDeleteNode(&GUI.tree, widget->root, NU_DissociateNode);
    Container_Remove(&GUI.widgets, widgetID);
}


// -----------------------------
// --- Canvas API functions ---
// -----------------------------
_EXPORT int NU_CANVAS_CTX(const NuCanvas* canvasNode)
{
    Node* node = (Node*)(canvasNode);
    if (node->type != NU_TYPE_CANVAS) return -1;

    // Already has a context -> return id
    if (node->special.canvas.ctxHandle != -1) return node->special.canvas.ctxHandle;

    // Create a context and return id
    NU_Canvas_Context ctx;
    Canvas_InitContext(node, &ctx, &GUI.displayManager, &GUI.imageResourceManager);
    int ctxId = Container_Add(&GUI.canvasContexts, &ctx);
    node->special.canvas.ctxHandle = ctxId;
    return ctxId;
}

_EXPORT void NU_CANVAS_CLEAR(int contextId)
{
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) {
        Canvas_ClearContext(ctx, &GUI.displayManager, &GUI.imageResourceManager);
        SetNodeWindowRepaint(ctx->node);
    }
}

_EXPORT float NU_CANVAS_WIDTH(int contextId)
{
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) {
        return ctx->canvasWidth;
    }
    return 0.0f;
}

_EXPORT float NU_CANVAS_HEIGHT(int contextId)
{
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) {
        return ctx->canvasHeight;
    }
    return 0.0f;
}

_EXPORT void NU_CANVAS_DRAW_BORDER_RECT(
    int contextId,
    float x, float y, float w, float h,
    float thickness,
    NuColor borderColor,
    NuColor fillColor)
{
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) {
        Canvas_DrawBorderRect(ctx, x, y, w, h, thickness, borderColor, fillColor);
        SetNodeWindowRepaint(ctx->node);
    }
}

_EXPORT void NU_CANVAS_DRAW_TRIANGLE(
    int contextId,
    float x1, float y1,
    float x2, float y2,
    float x3, float y3,
    float thickness,
    NuColor borderColor,
    NuColor fillColor)
{
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) {
        Canvas_DrawTriangle(ctx, x1, y1, x2, y2, x3, y3, thickness, borderColor, fillColor);
        SetNodeWindowRepaint(ctx->node);
    }
}

_EXPORT void NU_CANVAS_DRAW_VLINE(
    int contextId,
    float x, float y, float height,
    float thickness,
    NuColor color)
{
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) {
        Canvas_DrawVline(ctx, x, y, height, thickness, color);
        SetNodeWindowRepaint(ctx->node);
    }
}

_EXPORT void NU_CANVAS_DRAW_HLINE(
    int contextId,
    float x, float y, float width,
    float thickness,
    NuColor color)
{
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) {
        Canvas_DrawHline(ctx, x, y, width, thickness, color);
        SetNodeWindowRepaint(ctx->node);
    }
}

_EXPORT void NU_CANVAS_DRAW_LINE(
    int contextId,
    float x1, float y1,
    float x2, float y2,
    float thickness,
    NuColor color)
{
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) {
        Canvas_DrawLine(ctx, x1, y1, x2, y2, thickness, color);
        SetNodeWindowRepaint(ctx->node);
    }
}

_EXPORT void NU_CANVAS_DRAW_DASHED_LINE(
    int contextId,
    float x1, float y1,
    float x2, float y2,
    float thickness,
    uint8* dashPattern,
    uint32 dashPatternLen,
    NuColor color)
{
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) {
        Canvas_DrawDashedLine(
            ctx,
            x1, y1, x2, y2,
            thickness,
            dashPattern,
            dashPatternLen,
            color
        );
        SetNodeWindowRepaint(ctx->node);
    }
}

_EXPORT void NU_CANVAS_SET_FONT(int contextId, const char* fontName)
{
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) Canvas_SetFont(ctx, fontName);
}

_EXPORT void NU_CANVAS_DRAW_TEXT(
    int contextId,
    float x, float y, float wrapWidth,
    NuColor color, const char* string)
{
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) {
        CanvasTextLayer* layer = Array_Get(&ctx->textLayers, ctx->selectedTextLayerIdx);
        Font* font = Stylesheet_Get_Font(&GUI.stylesheet, layer->fontIdx);
        Canvas_DrawText(ctx, font, x, y, wrapWidth, color, string);
        SetNodeWindowRepaint(ctx->node);
    }
}

_EXPORT NuTextDimensions NU_CANVAS_TEXT_DIMENSIONS(
    int contextId,
    float wrapWidth,
    const char* string)
{
    NuTextDimensions textDims = { 0.0f, 0.0f };
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) {
        CanvasTextLayer* layer = Array_Get(&ctx->textLayers, ctx->selectedTextLayerIdx);
        Font* font = Stylesheet_Get_Font(&GUI.stylesheet, layer->fontIdx);
        textDims = Text_CalculateWrappedTextDimensions(font, string, wrapWidth);
    }
    return textDims;
}

_EXPORT void NU_CANVAS_DRAW_LEN_TEXT(
    int contextId,
    float x, float y,
    float wrapWidth,
    NuColor color,
    const char* string, size_t stringLen)
{
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) {
        CanvasTextLayer* layer = Array_Get(&ctx->textLayers, ctx->selectedTextLayerIdx);
        Font* font = Stylesheet_Get_Font(&GUI.stylesheet, layer->fontIdx);
        Canvas_DrawLengthText(ctx, font, x, y, wrapWidth, color, string, stringLen);
        SetNodeWindowRepaint(ctx->node);
    }
}

_EXPORT float NU_CANVAS_LEN_TEXT_HEIGHT(
    int contextId,
    float wrapWidth,
    const char* string,
    size_t stringLen)
{
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) {
        CanvasTextLayer* layer = Array_Get(&ctx->textLayers, ctx->selectedTextLayerIdx);
        Font* font = Stylesheet_Get_Font(&GUI.stylesheet, layer->fontIdx);
        NuTextDimensions dims = Text_CalculateWrappedLTextDimensions(font, string, stringLen, wrapWidth);
        return dims.height;
    }
    return 0.0f;
}

_EXPORT float NU_CANVAS_LEN_TEXT_WIDTH(
    int contextId,
    float wrapWidth,
    const char* string,
    size_t stringLen)
{
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) {
        CanvasTextLayer* layer = Array_Get(&ctx->textLayers, ctx->selectedTextLayerIdx);
        Font* font = Stylesheet_Get_Font(&GUI.stylesheet, layer->fontIdx);
        NuTextDimensions dims = Text_CalculateWrappedLTextDimensions(font, string, stringLen, wrapWidth);
        return dims.width;
    }
    return 0.0f;
}

_EXPORT float NU_CANVAS_TEXT_LINE_HEIGHT(int contextId)
{
    NU_Canvas_Context* ctx = Container_Get(&GUI.canvasContexts, contextId);
    if (ctx) {
        CanvasTextLayer* layer = Array_Get(&ctx->textLayers, ctx->selectedTextLayerIdx);
        Font* font = Stylesheet_Get_Font(&GUI.stylesheet, layer->fontIdx);
        return font->line_height;
    }
    return 0.0f;
}

_EXPORT bool NU_MOUSE_DOWN(NuMousecode mouseCode)
{
    SDL_MouseButtonFlags state = SDL_GetMouseState(NULL, NULL);
    return (state & SDL_BUTTON_MASK(mouseCode)) != 0;
}

_EXPORT bool NU_MOUSE_UP(NuMousecode mouseCode)
{
    SDL_MouseButtonFlags state = SDL_GetMouseState(NULL, NULL);
    return !((state & SDL_BUTTON_MASK(mouseCode)) != 0);
}

_EXPORT bool NU_MOUSE_PRESSED(NuMousecode mouseCode)
{
    SDL_MouseButtonFlags state = SDL_GetMouseState(NULL, NULL);
    return (state & SDL_BUTTON_MASK(mouseCode)) != 0;
}

_EXPORT bool NU_KEY_PRESSED(NuKeycode keycode)
{
    SDL_Scancode sc = SDL_GetScancodeFromKey((SDL_Keycode)keycode, NULL);
    return SDL_GetKeyboardState(NULL)[sc];
}

_EXPORT bool NU_GAMEPAD_PRESSED(uint8 gamepadIndex, NuGamepadcode gamepadcode)
{
    if (gamepadIndex > GUI.gamepadCapacity) return false;
    SDL_Gamepad* gamepad = GUI.gamepads[gamepadIndex];
    if (gamepad == NULL) return false;
    return SDL_GetGamepadButton(gamepad, (SDL_GamepadButton)gamepadcode);
}

_EXPORT void NU_GAMEPAD_L_STICK(uint8 gamepadIndex, float* x, float* y)
{
    if (gamepadIndex >= GUI.gamepadCapacity) return;
    SDL_Gamepad* gamepad = GUI.gamepads[gamepadIndex];
    if (gamepad == NULL) return;
    *x = (float)SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX) / 32768.0f;
    *y = -(float)SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY) / 32768.0f;
}

_EXPORT void NU_GAMEPAD_R_STICK(uint8 gamepadIndex, float* x, float* y)
{
    if (gamepadIndex >= GUI.gamepadCapacity) return;
    SDL_Gamepad* gamepad = GUI.gamepads[gamepadIndex];
    if (gamepad == NULL) return;
    *x = (float)SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHTX) / 32768.0f;
    *y = -(float)SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY) / 32768.0f;
}

_EXPORT float NU_GAMEPAD_L_TRIGGER(uint8 gamepadIndex)
{
    if (gamepadIndex >= GUI.gamepadCapacity) return 0.0f;
    SDL_Gamepad* gamepad = GUI.gamepads[gamepadIndex];
    if (gamepad == NULL) return 0.0f;
    return (float)SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.0f;
}

_EXPORT float NU_GAMEPAD_R_TRIGGER(uint8 gamepadIndex)
{
    if (gamepadIndex >= GUI.gamepadCapacity) return 0.0f;
    SDL_Gamepad* gamepad = GUI.gamepads[gamepadIndex];
    if (gamepad == NULL) return 0.0f;
    return (float)SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.0f;
}

_EXPORT bool NU_IS_KEY_PRESSED(NuKeycode keycode)
{
    SDL_Scancode sc = SDL_GetScancodeFromKey((SDL_Keycode)keycode, NULL);
    return SDL_GetKeyboardState(NULL)[sc];
}
