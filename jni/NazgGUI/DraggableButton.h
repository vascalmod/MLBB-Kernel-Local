#ifndef NAZG_DRAGGABLE_BTN_H
#define NAZG_DRAGGABLE_BTN_H

#include "imgui.h"
#include "TouchHelper.h"
#include <limits>
#include <cmath>
#include "Preferences.h"

struct DraggableCircle {
    float radius;
    int touchDistance = INT_MAX;
    bool isGetTime;
    double touchStartTime;
    bool isDragging;
    bool touchHandled = false;
    bool uiSeqInit = false;
    uint32_t uiEventSeq = 0;
    double uiLastDrawTime = 0.0;
    int activeTid = INT_MIN;
    Vector2 lastScreenSize;
    char *name;
    Vector2 position;
    bool init;

    ImU32 normalColor = IM_COL32(255, 0, 0, 255);
    ImU32 textColor = IM_COL32(255, 255, 255, 255);
    ImU32 dragColor = IM_COL32(0, 255, 0, 255);
    ImU32 clickColor = IM_COL32(0, 0, 255, 255);
    Preferences &preferences = Preferences::Get();

    DraggableCircle(char *_name) : name(_name){
        std::pair<int, int> savedPos = preferences.get2<int, int>(name);
        if(savedPos.first != 0 && savedPos.second != 0)
            position = Vector2(savedPos.first, savedPos.second);
    }

    void setRadius(float r) { radius = (ImGui::GetIO().DisplaySize.x / 1640.0f) * r; }
    void setColor(ImU32 col) { normalColor = col; }
    void setTextColor(ImU32 col) { textColor = col; }
    void setDragColor(ImU32 col) { dragColor = col; }
    void setClickColor(ImU32 col) { clickColor = col; }

    void Init(const Vector2 &pos) {
        if(!init) {
            std::pair<int, int> savedPos = preferences.get2<int, int>(name);
            if(savedPos.first != 0 && savedPos.second != 0)
                position = Vector2(savedPos.first, savedPos.second);
            else if(savedPos.first == 0 && savedPos.second == 0) {
                position = pos;
            }
            init = true;
        }
    }

    void DrawStaticCircle(ImDrawList* drawList, const Vector2& screen, const char* label = NULL, std::function<void()> onClick = NULL) {
        if(lastScreenSize == Vector2::Zero()) {
            lastScreenSize = screen;
        }

        if(lastScreenSize != screen) {
            this->position.X *= screen.X / lastScreenSize.X;
            this->position.Y *= screen.Y / lastScreenSize.Y;
            lastScreenSize = screen;
        }
        
        if(this->position.X > screen.X || this->position.Y > screen.Y) {
            this->position.X *= screen.X / screen.Y;
            this->position.Y *= screen.Y / screen.X;
        }

        if (!uiSeqInit) {
            uiEventSeq = Touch_CurrentSeq();
            uiSeqInit = true;
        } else if (ImGui::GetTime() - uiLastDrawTime > 0.5) {
            uiEventSeq = Touch_CurrentSeq();
        }
        uiLastDrawTime = ImGui::GetTime();
        if (onClick != NULL) {
            UITouchEvent events[16];
            int count = Touch_ReadEvents(&uiEventSeq, events, 16);
            for (int i = 0; i < count; i++) {
                Vector2 touchPos = RotatePoint(Vector2((float)events[i].x, (float)events[i].y));
                if (events[i].type == EventType::TouchDown) {
                    if (events[i].tid >= 0 && Vector2::Distance(touchPos, this->position) <= this->radius)
                        activeTid = events[i].tid;
                } else if (events[i].type == EventType::TouchUp) {
                    if (events[i].tid >= 0 && events[i].tid == activeTid) {
                        if (Vector2::Distance(touchPos, this->position) <= this->radius)
                            onClick();
                        activeTid = INT_MIN;
                    }
                }
            }
        }

        drawList->AddCircleFilled(ImVec2(position.X, position.Y), radius, normalColor);
        if (label) {
            ImFont* font = ImGui::GetFont();
            ImVec2 textSize = font->CalcTextSizeA(radius * 0.7f, FLT_MAX, 0, label);
            drawList->AddText(font, radius * 0.7f,
                ImVec2(position.X - textSize.x / 2.0f,
                       position.Y - textSize.y / 2.0f),
                textColor, label);
        }
    }

    void DrawDraggableCircle(ImDrawList* drawList, const Vector2& screen, const char* label = NULL, std::function<void()> onClick = NULL) {
        
        ImU32 color = normalColor;
        MTouch touch = getTouch();
        switch (touch.type) {
            case EventType::TouchDown: {
                if(isDragging) {
                    Vector2 touchPos = RotatePoint(Vector2(touch.x, touch.y));
                    this->position = touchPos;
                    color = dragColor;
                    touchDistance = INT_MAX;
                } else {
                    if(touch.initialX != -1 && touch.initialY != -1) {
                        Vector2 initialTouchPos = RotatePoint(Vector2(touch.initialX, touch.initialY));
                        touchDistance = Vector2::Distance(initialTouchPos, this->position);
                        if(touchDistance <= this->radius){
                            color = clickColor;
                            if(!isGetTime) {
                                touchStartTime = ImGui::GetTime();
                                isGetTime = true;
                            }
                            if(ImGui::GetTime() - touchStartTime >= 1.0) {
                                isDragging = true;
                            }
                        }
                    }
                }
                break;
            }
            case EventType::TouchUp: {
                if(onClick != NULL && touchDistance <= this->radius){
                    onClick();
                    touchDistance = INT_MAX;
                }
                Vector2 touchPos = RotatePoint(Vector2((float)touch.x, (float)touch.y));
                if(isDragging)
                    preferences.set2(name, (int)touchPos.X, (int)touchPos.Y);
                isDragging = false;
                isGetTime = false;
                color = normalColor;
                break;
            }
            default:
            break;
        }

        if(lastScreenSize == Vector2::Zero()) {
            lastScreenSize = screen;
        }

        if(lastScreenSize != screen) {
            this->position.X *= screen.X / lastScreenSize.X;
            this->position.Y *= screen.Y / lastScreenSize.Y;
            lastScreenSize = screen;
        }
        
        if(this->position.X > screen.X || this->position.Y > screen.Y) {
            this->position.X *= screen.X / screen.Y;
            this->position.Y *= screen.Y / screen.X;
        }


        drawList->AddCircleFilled(ImVec2(position.X, position.Y), radius, color);
        if (label) {
            ImFont* font = ImGui::GetFont();
            ImVec2 textSize = font->CalcTextSizeA(radius * 0.7f, FLT_MAX, 0, label);
            drawList->AddText(font, radius * 0.7f,
                ImVec2(position.X - textSize.x / 2.0f,
                       position.Y - textSize.y / 2.0f),
                textColor, label);
        }
    }

    void setPosition(int x, int y) {
        position.X = x;
        position.Y = y;
    }
};

#endif