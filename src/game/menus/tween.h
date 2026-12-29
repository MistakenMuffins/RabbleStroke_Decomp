#ifndef TWEEN_H
#define TWEEN_H

// A number of the menus that changes from one value to another: a tween.
struct FElevelSelectFade {
    float from;
    float to;
    float position; // 0 to 1
    float speed; // 1 / how long it takes in seconds
    float delay; // in seconds, before it starts

    FElevelSelectFade()
    {
        from = to = 1.0f;
        position = 1.0f;
        speed = 0.0f;
        delay = 0.0f;
    }
};

extern "C" {

void RS_tweenStart(FElevelSelectFade *tween, float from, float to, float duration, float delay);
void RS_tweenGoTo(FElevelSelectFade *tween, float to, float duration, float delay); // starts it from where it is now
void RS_tweenUpdate(FElevelSelectFade *tween, float seconds); // goes on for so many seconds
float RS_tweenGetValue(const FElevelSelectFade *tween); // its value now

}

#endif
