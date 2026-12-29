#include "audio/audio.h"
#include "cutscene/cutscene.h"

// Prepares one of the lists of camera changes of a cutscene, and sets its first camera.
//
// values: the numbers that the cutscene's animation changes.
void RS_csCameraCutInit(CSCameraCut *cut, const CSCameraCutInfo *info, const unsigned char *values, CSCameraSet *sets, const CSCameraList *cameras)
{
    cut->info = info;
    cut->camera = (const int *)&values[info->value_offset];
    RS_csCameraCutUpdate(cut, sets, 0, cameras);
}

// Returns this camera of a cutscene, or the first one of the list if it is -1.
int RS_csCameraGetValid(int camera, const CSCameraList *cameras)
{
    return cameras->RS_getValid(camera);
}

// Gives a camera set the camera that the animation of the cutscene asks for now.
//
// is_heard: the sounds get to know that the picture jumps.
void RS_csCameraCutUpdate(CSCameraCut *cut, CSCameraSet *sets, int is_heard, const CSCameraList *cameras)
{
    if (cut->info->set != -1) {
        CSCameraSet *set = &sets[cut->info->set];
        int *camera = &set->camera;
        int old_camera = *camera;

        cameras->RS_findCamera(*cut->camera, camera);
        *camera = cameras->RS_getValid(*camera);
        if (old_camera != *camera && is_heard)
            RS_audioOnCameraCut(0);
    }
}

// Returns whether a camera set is about to get another camera, see RS_csCameraCutUpdate.
int RS_csCameraCutIsPending(CSCameraCut *cut, CSCameraSet *sets, const CSCameraList *cameras)
{
    if (cut->info->set != -1) {
        int old_camera = sets[cut->info->set].camera;
        int camera = cameras->RS_getValid(cameras->RS_getCamera(*cut->camera));

        if (old_camera != camera)
            return 1;
    }
    return 0;
}
