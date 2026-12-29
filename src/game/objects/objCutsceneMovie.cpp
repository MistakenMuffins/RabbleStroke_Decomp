
class type_info;
#pragma implementation "OBJcutsceneMovie"

#include "cutscene/cutscene.h"
#include "cutscene/cutscene_create.h"
#include "models/model.h"
#include "objects/object.h"
#include "player/player_config.h"
#include "shading/movie_screen.h"

// An event of a cutscene for its movie: opens it, or lets it begin.
//
// result: gets 1 if something was done with the event. Returns a CS_EVENT_..., see CSObjServices.
int OBJcutsceneMovie::RS_csSendEvent(const CSEventMessage *event, int *result)
{
    int state = CS_EVENT_OFF;

    switch (event->type) {
    case CUTEVENT_TYPE_videoPrepare: {
        const char *folder = "/Rogue3/";
        const char *ending = ".vid";
        int folder_length = RS_gsysStrlen(folder);
        int ending_length = RS_gsysStrlen(ending);
        int name_length = RS_gsysStrlen(movie_name);
        char path[folder_length + name_length + ending_length + 1];

        RS_gsysStrcpy(path, folder);
        RS_gsysStrcpy(path + folder_length, movie_name);
        RS_gsysStrcpy(path + folder_length + name_length, ending);
        RS_movieShadersStartMovie(path, MOVIE_PAUSED | MOVIE_WITHOUT_PICTURE_POOL);
        *result = 0;
        state = CS_EVENT_ON;
        break;
    }

    case CUTEVENT_TYPE_videoBegin:
        current_movie_screen->is_paused = 0;
        state = CS_EVENT_ON;
        *result = 0;
        break;

    default:
        state = RS_objCsGenericEventHandler(this, event, result);
        break;
    }
    return state;
}

OBJcsGeneric *OBJcutsceneMovie::RS_create(int type)
{
    return new OBJcutsceneMovie(type);
}

// Sets up an object of a cutscene that shows a movie. The name of the movie is what follows "mov" in the name of the model.
void OBJcutsceneMovie::RS_init(const struct CSObjectInfo *info, float *first_frame, float *last_frame)
{
    RS_csObjectInit(this, info, first_frame, last_frame);
    if (RS_stringCompareNoCase(info->model_name, "movDS2CoreBreech") == 0) {
        movie_name = new char[sizeof("capitalship")];
        RS_gsysStrcpy(movie_name, "capitalship");
    } else {
        int length = RS_gsysStrlen(info->model_name) - 3;

        movie_name = new char[length + 1];
        RS_gsysStrncpy(movie_name, &info->model_name[3], length);
        movie_name[length] = 0;
    }
}

// Removes an object of a cutscene that shows a movie, and closes the movie.
void OBJcutsceneMovie::RS_delete()
{
    RS_movieShadersStopMovie();
    delete[] movie_name;
    RS_csObjectDelete(this);
}

// Updates an object of a cutscene that shows a movie for one frame. When the movie is over, it is closed.
void OBJcutsceneMovie::RS_update()
{
    RS_csObjectUpdate(this);
    if (current_movie_screen->is_over)
        RS_movieShadersPrepareShutdown();
}

// Draws the movie of a cutscene that is an object: its model, in one pass only.
void OBJcutsceneMovie::RS_draw(int mode)
{
    if (mode == 1) {
        Matrix34 matrix;

        Mtx43ToMtxScaled(&transform, matrix);
        RS_modelInstanceSetOpacity(model_handle, 254);
        RS_modelInstanceDraw(model_handle, 0, 0, matrix, 0, 0.0f, 0);
    }
}
