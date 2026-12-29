#ifndef CUTSCENE_SOUNDS_H
#define CUTSCENE_SOUNDS_H

// The sounds that play during the scenes of the cutscenes.

// The name of a sound event, see RS_eventTurnOn. RS_cutsceneSoundsStaticInit sets all of them.
struct CutsceneEvent {
    const char *name;

    CutsceneEvent(const char *name) : name(name) {}
    operator const char *() const { return name; }
};

struct CutsceneSound {
    const CutsceneEvent *event;
    float start; // when it plays; if end is not after start: from start on
    float end;
    int is_off; // it does not play now

    CutsceneSound(const CutsceneEvent *event, float start, float end = -1.0f) : event(event), start(start), end(end), is_off(1) {}
};

struct CutsceneSounds {
    CutsceneSound *sounds;
    unsigned int count;
    const char *scene;

    CutsceneSounds(CutsceneSound *sounds, unsigned int count, const char *scene) : sounds(sounds), count(count), scene(scene) {}
};

enum { CUTSCENE_SOUNDS = 71 };

extern "C" {

extern CutsceneSounds cutscene_sounds[CUTSCENE_SOUNDS]; // their numbers start at 1; 0 stands for no scene

void RS_cutsceneSoundsStop(int number); // stops those that still play

}

#endif
