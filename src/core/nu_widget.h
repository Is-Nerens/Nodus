#pragma once

typedef void (*NuWidgetCreateCallback)(NuNode* root, int widgetID, void* args);
typedef void (*NuWidgetUpdateCallback)(NuNode* root, void* args, NuEvent*);

typedef struct NU_Widget {
    Node* root;
    NuWidgetUpdateCallback updateCB;
    void* updateCB_Args;
} NU_Widget;
