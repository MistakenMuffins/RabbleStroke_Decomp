#include "audio/events.h"
#include "cutscene/cutscene.h"
#include "cutscene/cutscene_sounds.h"
#include "globals.h"
#include "models/model.h"
#include "objects/object.h"
#include "objects/object_table.h"

// The sounds that play during the scenes of the cutscenes. The first number of a sound is when it starts, a second one when it ends.
// BUG (probably): two scenes are in the list twice, W_01_Bakura.01c04 and coop_02_Ison.0, and RS_cutsceneSoundsFind only finds the first ones. One name
// has Dantoonie for Dantooine.
CutsceneEvent cutscene_effect_0 = "EFFECT_CUTSCENE_0";

CutsceneEvent cutscene_effect_1 = "EFFECT_CUTSCENE_1";
CutsceneEvent cutscene_effect_2 = "EFFECT_CUTSCENE_2";
CutsceneEvent cutscene_effect_3 = "EFFECT_CUTSCENE_3";
CutsceneEvent cutscene_effect_4 = "EFFECT_CUTSCENE_4";
CutsceneEvent cutscene_effect_5 = "EFFECT_CUTSCENE_5";
CutsceneEvent cutscene_effect_6 = "EFFECT_CUTSCENE_6";
CutsceneEvent cutscene_effect_7 = "EFFECT_CUTSCENE_7";
CutsceneEvent cutscene_effect_8 = "EFFECT_CUTSCENE_8";
CutsceneEvent cutscene_effect_9 = "EFFECT_CUTSCENE_9";
CutsceneEvent cutscene_effect_10 = "EFFECT_CUTSCENE_10";
CutsceneEvent cutscene_effect_11 = "EFFECT_CUTSCENE_11";
CutsceneEvent cutscene_effect_12 = "EFFECT_CUTSCENE_12";
CutsceneEvent cutscene_effect_13 = "EFFECT_CUTSCENE_13";
CutsceneEvent cutscene_effect_14 = "EFFECT_CUTSCENE_14";
CutsceneEvent cutscene_effect_15 = "EFFECT_CUTSCENE_15";
CutsceneEvent cutscene_effect_16 = "EFFECT_CUTSCENE_16";
CutsceneEvent cutscene_effect_17 = "EFFECT_CUTSCENE_17";
CutsceneEvent cutscene_effect_18 = "EFFECT_CUTSCENE_18";
CutsceneEvent cutscene_effect_19 = "EFFECT_CUTSCENE_19";
CutsceneEvent cutscene_effect_20 = "EFFECT_CUTSCENE_20";
CutsceneEvent cutscene_effect_21 = "EFFECT_CUTSCENE_21";
CutsceneEvent cutscene_effect_23 = "EFFECT_CUTSCENE_23";
CutsceneEvent cutscene_effect_rs01 = "EFFECT_CUTSCENE_RS01";
CutsceneEvent cutscene_effect_rs02 = "EFFECT_CUTSCENE_RS02";
CutsceneEvent cutscene_effect_rs03 = "EFFECT_CUTSCENE_RS03";
CutsceneEvent cutscene_effect_rs04 = "EFFECT_CUTSCENE_RS04";
CutsceneEvent cutscene_effect_rs05 = "EFFECT_CUTSCENE_RS05";
CutsceneEvent cutscene_effect_rs06 = "EFFECT_CUTSCENE_RS06";
CutsceneEvent cutscene_effect_rs07 = "EFFECT_CUTSCENE_RS07";
CutsceneEvent cutscene_effect_rs08 = "EFFECT_CUTSCENE_RS08";
CutsceneEvent cutscene_effect_rs09 = "EFFECT_CUTSCENE_RS09";
CutsceneEvent cutscene_effect_rs10 = "EFFECT_CUTSCENE_RS10";
CutsceneEvent cutscene_effect_rs11 = "EFFECT_CUTSCENE_RS11";
CutsceneEvent cutscene_effect_rs12 = "EFFECT_CUTSCENE_RS12";
CutsceneEvent cutscene_effect_rs13 = "EFFECT_CUTSCENE_RS13";
CutsceneEvent cutscene_effect_rs14 = "EFFECT_CUTSCENE_RS14";
CutsceneEvent cutscene_effect_rs15 = "EFFECT_CUTSCENE_RS15";
CutsceneEvent cutscene_effect_rs16 = "EFFECT_CUTSCENE_RS16";
CutsceneEvent cutscene_effect_rs17 = "EFFECT_CUTSCENE_RS17";
CutsceneEvent cutscene_song_w05_s2_cs03 = "sng_cut_w05_s2_cs03";

CutsceneSound l_01_yavin_01c00_sounds[] = {
    CutsceneSound(&cutscene_effect_2, 135.0f),
};

CutsceneSound l_01_yavin_03c02_sounds[] = {
    CutsceneSound(&cutscene_effect_rs01, 128.0f, 208.0f),
};

CutsceneSound l_02_dantooine_01c01_sounds[] = {
    CutsceneSound(&cutscene_effect_rs16, 42.0f),
    CutsceneSound(&cutscene_effect_rs16, 215.0f),
};

CutsceneSound l_02_dantooine_01c03_sounds[] = {
    CutsceneSound(&cutscene_effect_10, 680.0f),
    CutsceneSound(&cutscene_effect_rs16, 1026.0f),
};

CutsceneSound l_02_dantooine_02c01_sounds[] = {
    CutsceneSound(&cutscene_effect_rs04, 45.0f),
};

CutsceneSound l_02_dantooine_03c01_sounds[] = {
    CutsceneSound(&cutscene_effect_6, 1150.0f),
};

CutsceneSound l_03_ralltiir_02c00_sounds[] = {
    CutsceneSound(&cutscene_effect_rs15, 1090.0f),
};

CutsceneSound l_03_ralltiir_02c01_sounds[] = {
    CutsceneSound(&cutscene_effect_rs01, 30.0f),
};

CutsceneSound l_03_ralltiir_02c02_sounds[] = {
    CutsceneSound(&cutscene_effect_rs01, 30.0f),
};

CutsceneSound l_03_ralltiir_02c04_sounds[] = {
    CutsceneSound(&cutscene_effect_rs01, 70.0f),
};

CutsceneSound l_03_ralltiir_01c00_sounds[] = {
    CutsceneSound(&cutscene_effect_13, 235.0f),
    CutsceneSound(&cutscene_effect_13, 255.0f),
    CutsceneSound(&cutscene_effect_13, 270.0f),
    CutsceneSound(&cutscene_effect_rs04, 300.0f),
};

CutsceneSound l_04_ralltiir_part2_01c00_sounds[] = {
    CutsceneSound(&cutscene_effect_rs03, 190.0f),
};

CutsceneSound l_04_ralltiir_part2_01c01_sounds[] = {
    CutsceneSound(&cutscene_effect_10, 180.0f),
};

CutsceneSound l_06_hoth_01c01_sounds[] = {
    CutsceneSound(&cutscene_effect_10, 140.0f),
};

CutsceneSound w_01_bakura_01c00_sounds[] = {
    CutsceneSound(&cutscene_effect_7, 22.0f),
};

CutsceneSound w_01_bakura_01c02_sounds[] = {
    CutsceneSound(&cutscene_effect_10, 130.0f),
};

CutsceneSound w_01_bakura_01c04_sounds[] = {
    CutsceneSound(&cutscene_effect_5, 20.0f),
    CutsceneSound(&cutscene_effect_10, 615.0f),
    CutsceneSound(&cutscene_effect_6, 700.0f),
};

CutsceneSound w_01_bakura_02c02_sounds[] = {
    CutsceneSound(&cutscene_effect_6, 470.0f),
};

CutsceneSound w_02_ep2_01c00_sounds[] = {
    CutsceneSound(&cutscene_effect_6, 315.0f),
    CutsceneSound(&cutscene_effect_6, 400.0f),
    CutsceneSound(&cutscene_effect_5, 525.0f),
};

CutsceneSound w_02_ep2_01c01_sounds[] = {
    CutsceneSound(&cutscene_effect_6, 168.0f),
};

CutsceneSound w_02_ep2_01c02_sounds[] = {
    CutsceneSound(&cutscene_effect_rs01, 55.0f, 135.0f),
};

CutsceneSound w_02_ep2_01c04_sounds[] = {
    CutsceneSound(&cutscene_effect_10, 60.0f),
    CutsceneSound(&cutscene_effect_rs06, 65.0f),
    CutsceneSound(&cutscene_effect_rs07, 140.0f),
    CutsceneSound(&cutscene_effect_rs01, 208.0f, 360.0f),
};

CutsceneSound w_02_ep2_02c00_sounds[] = {
    CutsceneSound(&cutscene_effect_rs05, 1.0f),
    CutsceneSound(&cutscene_effect_rs04, 190.0f),
};

CutsceneSound w_02_ep2_03c00_sounds[] = {
    CutsceneSound(&cutscene_effect_rs01, 80.0f, 220.0f),
};

CutsceneSound w_02_ep2_03c01_sounds[] = {
    CutsceneSound(&cutscene_effect_rs17, 65.0f),
    CutsceneSound(&cutscene_effect_6, 330.0f),
};

CutsceneSound w_03_omega3and4_02c00_sounds[] = {
    CutsceneSound(&cutscene_effect_10, 180.0f),
    CutsceneSound(&cutscene_effect_rs08, 140.0f),
    CutsceneSound(&cutscene_effect_rs08, 160.0f),
    CutsceneSound(&cutscene_effect_rs08, 190.0f),
    CutsceneSound(&cutscene_effect_rs08, 350.0f),
    CutsceneSound(&cutscene_effect_rs08, 390.0f),
    CutsceneSound(&cutscene_effect_rs08, 430.0f),
};

CutsceneSound w_03_omega3and4_02c01_sounds[] = {
    CutsceneSound(&cutscene_effect_10, 50.0f),
    CutsceneSound(&cutscene_effect_rs08, 40.0f),
    CutsceneSound(&cutscene_effect_rs08, 160.0f),
    CutsceneSound(&cutscene_effect_rs08, 240.0f),
    CutsceneSound(&cutscene_effect_6, 340.0f),
};

CutsceneSound w_04_omega4_01c01_sounds[] = {
    CutsceneSound(&cutscene_effect_rs03, 370.0f),
};

CutsceneSound w_04_omega4_01c02_sounds[] = {
    CutsceneSound(&cutscene_effect_rs12, 160.0f),
    CutsceneSound(&cutscene_effect_rs11, 190.0f),
    CutsceneSound(&cutscene_effect_rs10, 310.0f),
    CutsceneSound(&cutscene_effect_rs13, 410.0f),
    CutsceneSound(&cutscene_effect_rs14, 430.0f),
};

CutsceneSound w_04_omega4_01c03_sounds[] = {
    CutsceneSound(&cutscene_effect_rs01, 10.0f),
};

CutsceneSound w_04_omega4_01c04_sounds[] = {
    CutsceneSound(&cutscene_effect_rs08, 55.0f),
    CutsceneSound(&cutscene_effect_rs08, 130.0f),
    CutsceneSound(&cutscene_effect_rs08, 165.0f),
    CutsceneSound(&cutscene_effect_rs01, 230.0f),
    CutsceneSound(&cutscene_effect_rs08, 285.0f),
};

CutsceneSound w_04_omega4_01c07_sounds[] = {
    CutsceneSound(&cutscene_effect_10, 317.0f),
};

CutsceneSound w_05_fondor_shipyards_01c00_sounds[] = {
    CutsceneSound(&cutscene_effect_6, 360.0f),
    CutsceneSound(&cutscene_effect_5, 430.0f),
};

CutsceneSound w_05_fondor_shipyards_01c01_sounds[] = {
    CutsceneSound(&cutscene_effect_10, 80.0f),
    CutsceneSound(&cutscene_effect_5, 175.0f),
    CutsceneSound(&cutscene_effect_5, 430.0f),
};

CutsceneSound w_05_fondor_shipyards_01c02_sounds[] = {
    CutsceneSound(&cutscene_effect_5, 15.0f),
};

CutsceneSound w_05_fondor_shipyards_02c00_sounds[] = {
    CutsceneSound(&cutscene_effect_5, 40.0f),
};

CutsceneSound w_05_fondor_shipyards_02c01_sounds[] = {
    CutsceneSound(&cutscene_effect_rs01, 20.0f),
};

CutsceneSound w_05_fondor_shipyards_02c03_sounds[] = {
    CutsceneSound(&cutscene_effect_5, 20.0f),
};

CutsceneSound e_02_han_02c00_sounds[] = {
    CutsceneSound(&cutscene_effect_12, 103.0f),
    CutsceneSound(&cutscene_effect_12, 108.0f),
    CutsceneSound(&cutscene_effect_12, 112.0f),
    CutsceneSound(&cutscene_effect_12, 116.0f),
    CutsceneSound(&cutscene_effect_13, 125.0f),
    CutsceneSound(&cutscene_effect_10, 142.0f),
};

CutsceneSound b_02_hoth_01c02_sounds[] = {
    CutsceneSound(&cutscene_effect_rs02, 40.0f, 230.0f),
};

CutsceneSound b_06_executor_01c02_sounds[] = {
    CutsceneSound(&cutscene_effect_rs01, 50.0f),
};

CutsceneSound b_06_executor_02c01_sounds[] = {
    CutsceneSound(&cutscene_effect_rs01, 60.0f, 200.0f),
    CutsceneSound(&cutscene_effect_rs09, 215.0f),
};

CutsceneSound b_06_executor_02c02_sounds[] = {
    CutsceneSound(&cutscene_effect_10, 14.0f),
    CutsceneSound(&cutscene_effect_10, 42.0f),
    CutsceneSound(&cutscene_effect_rs01, 60.0f),
    CutsceneSound(&cutscene_effect_10, 135.0f),
};

CutsceneSound coop_02_ison_01c00_sounds[] = {
    CutsceneSound(&cutscene_effect_5, 290.0f),
};

CutsceneSound coop_02_ison_01c03_sounds[] = {
    CutsceneSound(&cutscene_effect_rs01, 34.0f, 238.0f),
};

CutsceneSound coop_02_ison_0_sounds[] = {
    CutsceneSound(&cutscene_effect_6, 85.0f),
};

CutsceneSound coop_02_ison_0_unused_sounds[] = {
    CutsceneSound(&cutscene_effect_rs01, 60.0f, 300.0f),
};

CutsceneSound coop_06_kothlis_01c07_sounds[] = {
    CutsceneSound(&cutscene_effect_10, 70.0f),
};

CutsceneSound coop_12_asteroids_03c00_sounds[] = {
    CutsceneSound(&cutscene_effect_6, 460.0f),
};

CutsceneSound coop_15_endurance_01c00_sounds[] = {
    CutsceneSound(&cutscene_effect_rs01, 24.0f, 70.0f),
};

CutsceneSounds cutscene_sounds[CUTSCENE_SOUNDS] = {
    CutsceneSounds(l_01_yavin_01c00_sounds, 1, "L_01_Yavin.01c00"),
    CutsceneSounds(l_01_yavin_03c02_sounds, 1, "L_01_Yavin.03c02"),
    CutsceneSounds(l_02_dantooine_01c01_sounds, 2, "L_02_Dantoonie.01c01"),
    CutsceneSounds(l_02_dantooine_01c03_sounds, 2, "L_02_Dantooine.01c03"),
    CutsceneSounds(l_02_dantooine_02c01_sounds, 1, "L_02_Dantooine.02c01"),
    CutsceneSounds(l_02_dantooine_03c01_sounds, 1, "L_02_Dantooine.03c01"),
    CutsceneSounds(l_03_ralltiir_01c00_sounds, 4, "L_03_Ralltiir.01c00"),
    CutsceneSounds(l_03_ralltiir_02c00_sounds, 1, "L_03_Ralltiir.02c00"),
    CutsceneSounds(l_03_ralltiir_02c01_sounds, 1, "L_03_Ralltiir.02c01"),
    CutsceneSounds(l_03_ralltiir_02c02_sounds, 1, "L_03_Ralltiir.02c02"),
    CutsceneSounds(l_03_ralltiir_02c04_sounds, 1, "L_03_Ralltiir.02c04"),
    CutsceneSounds(l_04_ralltiir_part2_01c00_sounds, 1, "L_04_Ralltiir_Part2.01c00"),
    CutsceneSounds(l_04_ralltiir_part2_01c01_sounds, 1, "L_04_Ralltiir_Part2.01c01"),
    CutsceneSounds(l_06_hoth_01c01_sounds, 1, "L_06_Hoth.01c01"),
    CutsceneSounds(w_01_bakura_01c00_sounds, 1, "W_01_Bakura.01c00"),
    CutsceneSounds(w_01_bakura_01c02_sounds, 1, "W_01_Bakura.01c02"),
    CutsceneSounds(w_01_bakura_01c04_sounds, 3, "W_01_Bakura.01c04"),
    CutsceneSounds(w_01_bakura_02c02_sounds, 1, "W_01_Bakura.01c04"),
    CutsceneSounds(w_01_bakura_02c02_sounds, 1, "W_01_Bakura.02c02"),
    CutsceneSounds(w_01_bakura_02c02_sounds, 1, "W_01_Bakura.02c03"),
    CutsceneSounds(w_01_bakura_02c02_sounds, 1, "W_01_Bakura.02c04"),
    CutsceneSounds(w_02_ep2_01c00_sounds, 3, "W_02_Ep2.01c00"),
    CutsceneSounds(w_02_ep2_01c01_sounds, 1, "W_02_Ep2.01c01"),
    CutsceneSounds(w_02_ep2_01c02_sounds, 1, "W_02_Ep2.01c02"),
    CutsceneSounds(w_02_ep2_01c04_sounds, 4, "W_02_Ep2.01c04"),
    CutsceneSounds(w_02_ep2_02c00_sounds, 2, "W_02_Ep2.02c00"),
    CutsceneSounds(w_02_ep2_03c00_sounds, 1, "W_02_Ep2.03c00"),
    CutsceneSounds(w_02_ep2_03c01_sounds, 2, "W_02_Ep2.03c01"),
    CutsceneSounds(w_03_omega3and4_02c00_sounds, 7, "W_03_Omega3and4.02c00"),
    CutsceneSounds(w_03_omega3and4_02c01_sounds, 5, "W_03_Omega3and4.02c01"),
    CutsceneSounds(w_04_omega4_01c01_sounds, 1, "W_04_Omega4.01c01"),
    CutsceneSounds(w_04_omega4_01c02_sounds, 5, "W_04_Omega4.01c02"),
    CutsceneSounds(w_04_omega4_01c03_sounds, 1, "W_04_Omega4.01c03"),
    CutsceneSounds(w_04_omega4_01c04_sounds, 5, "W_04_Omega4.01c04"),
    CutsceneSounds(w_04_omega4_01c07_sounds, 1, "W_04_Omega4.01c07"),
    CutsceneSounds(w_04_omega4_01c01_sounds, 1, "W_04_Omega4.02c01"),
    CutsceneSounds(w_04_omega4_01c02_sounds, 5, "W_04_Omega4.02c02"),
    CutsceneSounds(w_04_omega4_01c03_sounds, 1, "W_04_Omega4.02c03"),
    CutsceneSounds(w_04_omega4_01c04_sounds, 5, "W_04_Omega4.02c04"),
    CutsceneSounds(w_04_omega4_01c07_sounds, 1, "W_04_Omega4.02c07"),
    CutsceneSounds(w_04_omega4_01c01_sounds, 1, "W_04_Omega4.03c01"),
    CutsceneSounds(w_04_omega4_01c02_sounds, 5, "W_04_Omega4.03c02"),
    CutsceneSounds(w_04_omega4_01c03_sounds, 1, "W_04_Omega4.03c03"),
    CutsceneSounds(w_04_omega4_01c04_sounds, 5, "W_04_Omega4.03c04"),
    CutsceneSounds(w_04_omega4_01c07_sounds, 1, "W_04_Omega4.03c07"),
    CutsceneSounds(w_04_omega4_01c01_sounds, 1, "W_04_Omega4.04c01"),
    CutsceneSounds(w_04_omega4_01c02_sounds, 5, "W_04_Omega4.04c02"),
    CutsceneSounds(w_04_omega4_01c03_sounds, 1, "W_04_Omega4.04c03"),
    CutsceneSounds(w_04_omega4_01c04_sounds, 5, "W_04_Omega4.04c04"),
    CutsceneSounds(w_04_omega4_01c07_sounds, 1, "W_04_Omega4.04c07"),
    CutsceneSounds(w_05_fondor_shipyards_01c00_sounds, 2, "W_05_FondorShipyards.01c00"),
    CutsceneSounds(w_05_fondor_shipyards_01c01_sounds, 3, "W_05_FondorShipyards.01c01"),
    CutsceneSounds(w_05_fondor_shipyards_01c02_sounds, 1, "W_05_FondorShipyards.01c02"),
    CutsceneSounds(w_05_fondor_shipyards_02c00_sounds, 1, "W_05_FondorShipyards.02c00"),
    CutsceneSounds(w_05_fondor_shipyards_02c01_sounds, 1, "W_05_FondorShipyards.02c01"),
    CutsceneSounds(w_05_fondor_shipyards_02c03_sounds, 1, "W_05_FondorShipyards.02c03"),
    CutsceneSounds(w_05_fondor_shipyards_02c01_sounds, 1, "W_05_FondorShipyards.03c00"),
    CutsceneSounds(w_05_fondor_shipyards_02c03_sounds, 1, "W_05_FondorShipyards.03c02"),
    CutsceneSounds(e_02_han_02c00_sounds, 6, "E_02_Han.02c00"),
    CutsceneSounds(e_02_han_02c00_sounds, 6, "E_02_Han.03c01"),
    CutsceneSounds(b_02_hoth_01c02_sounds, 1, "B_02_Hoth.01c02"),
    CutsceneSounds(b_06_executor_01c02_sounds, 1, "B_06_Executor.01c02"),
    CutsceneSounds(b_06_executor_02c01_sounds, 2, "B_06_Executor.02c01"),
    CutsceneSounds(b_06_executor_02c02_sounds, 4, "B_06_Executor.02c02"),
    CutsceneSounds(coop_02_ison_01c00_sounds, 1, "coop_02_Ison.01c00"),
    CutsceneSounds(coop_02_ison_01c03_sounds, 1, "coop_02_Ison.01c03"),
    CutsceneSounds(coop_02_ison_0_sounds, 1, "coop_02_Ison.0"),
    CutsceneSounds(coop_02_ison_0_unused_sounds, 1, "coop_02_Ison.0"),
    CutsceneSounds(coop_06_kothlis_01c07_sounds, 1, "coop_06_Kothlis.01c07"),
    CutsceneSounds(coop_12_asteroids_03c00_sounds, 1, "coop_12_Asteroids.03c00"),
    CutsceneSounds(coop_15_endurance_01c00_sounds, 1, "coop_15_Endurance.01c00"),
};

// Makes the camera sets of a scene in the hangar, and what changes their cameras.
void RS_csHangarSceneCreateCameras(CSHangarScene *scene)
{
    AnimState *animation = RS_modelInstanceGetAnimation(scene->model);
    scene->camera_header = scene->scene->RS_getCameras();
    const CSCameraSetInfo *info = scene->camera_header->RS_getSets(scene->scene);

    if (info->set_count) {
        scene->camera_sets = new CSCameraSet[info->set_count];
        for (unsigned int i = 0; i < info->set_count; i++)
            RS_csCameraSetInit(&scene->camera_sets[i], scene->actor, scene->scene->actor_count, i, scene->scene);
        if (info->cut_count) {
            scene->camera_cuts = new CSCameraCut[info->cut_count];
            for (unsigned int i = 0; i < info->cut_count; i++)
                RS_csCameraCutInit(&scene->camera_cuts[i], &info->cuts[i], RS_animGetTrackValues(animation, 0), scene->camera_sets, scene->camera_header);
        } else {
            for (unsigned int i = 0; i < info->set_count; i++)
                scene->camera_sets[i].camera = RS_csCameraGetValid(scene->camera_sets[i].camera, scene->camera_header);
            scene->camera_cuts = 0;
        }
    } else {
        scene->camera_cuts = 0;
        scene->camera_sets = 0;
    }
}

// Plays the scene of a player in the hangar further. Returns 0 when it is over or he has skipped it.
int RS_csHangarSceneUpdate(CSHangarScene *scene, int player, float seconds)
{
    unsigned int i;

    RS_modelInstanceSetTrackFrame(scene->model, 0, scene->frame);
    RS_modelInstanceUpdatePose(scene->model);
    AnimState *animation = RS_modelInstanceGetAnimation(scene->model);
    RS_csActorUpdate(scene->actor, animation, scene->model, seconds);
    RS_objectUpdateAllOfType(GRP_CUTSCENE_CHILD_OBJ, seconds);
    if (scene->camera_cuts) {
        const CSCameraSetInfo *info = scene->camera_header->RS_getSets(scene->scene);
        for (i = 0; i < info->cut_count; i++)
            RS_csCameraCutUpdate(&scene->camera_cuts[i], scene->camera_sets, i == 0, scene->camera_header);
    }
    if (scene->camera_sets) {
        const CSCameraSetInfo *info = scene->camera_header->RS_getSets(scene->scene);
        for (i = 0; i < info->set_count; i++)
            RS_csPlayerUpdateSceneLight(&scene->camera_sets[i], seconds);
    }

    float frames = seconds * 24.0f;
    float next_frame = scene->frame + frames;
    if (!(next_frame <= scene->range.last_frame))
        next_frame = scene->range.last_frame;
    RS_modelInstanceSetTrackFrame(scene->model, 0, next_frame);
    scene->frame += frames;
    if (!(scene->frame <= scene->range.last_frame)) {
        scene->frame = scene->range.last_frame;
        current_game->cutscenes.is_cutscene_skipped = 0;
        scene->is_over = true;
    }
    if ((current_game->controllers >> player & 1) && RS_csPlayerSkipPressed(player))
        scene->is_over = true;
    return !scene->is_over;
}

// Marks the sounds of a scene as off.
static inline void RS_setSoundsOff(unsigned int number)
{
    CutsceneSounds *sounds = &cutscene_sounds[number - 1];

    for (unsigned int i = 0; i < sounds->count; i++)
        sounds->sounds[i].is_off = 1;
}

// Finds the sounds of a scene by its name, and marks them all as off. Returns their number, or 0 if the scene has none.
int RS_cutsceneSoundsFind(const char *scene)
{
    for (unsigned int i = 0; i < CUTSCENE_SOUNDS; i++) {
        if (RS_stringCompareNoCase(scene, cutscene_sounds[i].scene) == 0) {
            unsigned int number = i + 1;

            RS_setSoundsOff(number);
            return number;
        }
    }
    return 0;
}

static inline int RS_isSoundOff(const CutsceneSound *sound, float time)
{
    if (sound->end > sound->start)
        return time < sound->start || time >= sound->end ? 1 : 0;
    return time < sound->start;
}

// Starts and stops the sounds of a scene; time: since the scene began.
void RS_cutsceneSoundsUpdate(int number, float time)
{
    if (number) {
        CutsceneSounds *sounds = &cutscene_sounds[number - 1];
        CutsceneSound *all = sounds->sounds;
        for (unsigned int i = 0; i < sounds->count; i++) {
            CutsceneSound *sound = &all[i];
            int is_off = RS_isSoundOff(sound, time);
            if (is_off != sound->is_off) {
                if (!is_off)
                    RS_eventTurnOn(*sound->event);
                else
                    RS_eventTurnOff(*sound->event);
            }
            sound->is_off = is_off;
        }
    }
}

// Stops the sounds of a scene that still play.
void RS_cutsceneSoundsStop(int number)
{
    if (number) {
        CutsceneSounds *sounds = &cutscene_sounds[number - 1];
        CutsceneSound *all = sounds->sounds;
        for (unsigned int i = 0; i < sounds->count; i++) {
            CutsceneSound *sound = &all[i];
            if (!sound->is_off) {
                sound->is_off = 1;
                RS_eventTurnOff(*sound->event);
            }
        }
    }
}
