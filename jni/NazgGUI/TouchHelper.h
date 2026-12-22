#ifndef TOUCHHELPER_H
#define TOUCHHELPER_H

#include "Vector2.hpp"

struct TouchFinger
{
    int x = 0;
    int y = 0;
    bool isDown = false;
    int tid = -1;
};

enum class EventType : uint32_t {
    None,
    Move,
    TouchDown,
    TouchUp,
    KeyDown,
    KeyUp,
    Wheel
};

struct MTouch {
    EventType type;
    int initialX = -1;
    int initialY = -1;
    int x;
    int y;
    bool wasDown;
    int lastTrackID = 0;
};

struct UITouchEvent {
    EventType type;
    int tid;
    int x;
    int y;
};

MTouch getTouch();
uint32_t Touch_CurrentSeq();
int Touch_ReadEvents(uint32_t* seq, UITouchEvent* out, int maxOut);

Vector2 RotatePoint(Vector2 Rotate);
void Touch_Up();
bool Touch_Init(int screen_x, int screen_y, bool read_only);
void Touch_Close();
void Touch_Down(int x, int y);
void Touch_Move(int s, int x, int y);
// Extra channels: aim drag (slot 6) and skill taps (slot 7). Tap channel
// stays slot 9. Unique tracking IDs keep overlapping fingers distinct.
void Touch_Down2(float pixelX, float pixelY);
void Touch_Move2(float x, float y);
void Touch_Up2();
void setTouchOrientation(int orientation);
void setScreen(int x, int y);
const char* getTouchDevicePath();

#endif
