// What the menus share: their texts and what was chosen in them.

#include "menus/frontend.h"
#include "shading/texts.h"
#include "levels/level_numbers.h"

// Makes two sets of texts for the menus, one for each of the two pages of the main menu, and finds the messages about missions and unlocked things. All texts
// are hidden at first. Japanese has a font of its own.
void RS_frontendCoreCreateTexts(FrontendCore *core)
{
    Font *font;

    if (RS_gamehubGetLanguage(SETTING_LANGUAGE) == LANGUAGE_JAPANESE)
        font = RS_fontFind("DFHSGothic-W7_19_400_N");
    else
        font = RS_fontFind("FranklinGotCdITC_24_400_N");
    for (int i = 0; i < 2; i++) {
        core->text_sets[i] = new TextImage[FRONTEND_TEXT_COUNT](-1, 1);
        core->texts = core->text_sets[i];
        for (int j = 0; j < FRONTEND_TEXT_COUNT; j++) {
            RS_textImageSetOpacity(&core->texts[j], 1.0f);
            RS_textImageSetSpacing(&core->texts[j], 0.0f, 0.0f);
            RS_textImageSetColor(&core->texts[j], TEXT_COLOR_COUNT - 1, 255, 255, 255, 255);
            RS_textImageSetVisible(&core->texts[j], 0);
            RS_textImageSetMatrix(&core->texts[j], 0);
            RS_textImageSetAlignment(&core->texts[j], TEXT_IMAGE_LEFT);
            RS_textImageSetFont(&core->texts[j], font);
        }
    }
    core->texts = core->text_sets[0];
    core->select_mission.text = RS_textFind("FrntEnd/rbr/SelMission");
    core->select_mission.x = 0.5f;
    core->select_mission.y = 1.0f / 6.0f;
    core->unlock_1.text = RS_textFind("FrntEnd/rbr/Unlock1");
    core->unlock_1.x = 0.5f;
    core->unlock_1.y = 1.0f / 3.0f;
    core->unlock_1_single.text = RS_textFind("FrntEnd/rbr/Unlock1Single");
    core->unlock_1_single.x = 0.5f;
    core->unlock_1_single.y = 1.0f / 3.0f;
    core->unlock_2.text = RS_textFind("FrntEnd/rbr/Unlock2");
    core->unlock_2.x = 0.5f;
    core->unlock_2.y = 1.0f / 3.0f;
    core->unlock_2_single.text = RS_textFind("FrntEnd/rbr/Unlock2Single");
    core->unlock_2_single.x = 0.5f;
    core->unlock_2_single.y = 1.0f / 3.0f;
    core->unlock_yes.text = RS_textFind("FrntEnd/rbr/UnlockYes");
    core->unlock_yes.x = 0.5f;
    core->unlock_yes.y = 1.0f / 3.0f;
}

// Constructor of what the menus share: nothing is chosen yet, and the main menu comes first.
FrontendCore::FrontendCore()
{
    flags &= FRONTEND_LEVEL_WON;
    texts = 0;
    level = LEVEL_NUMBER_FRONTEND;
    level_part = 0;
    next_menu = MENU_MAIN;
}

// Removes the texts of the menus.
void RS_frontendCoreFreeTexts(FrontendCore *core)
{
    delete[] core->text_sets[0];
    delete[] core->text_sets[1];
    core->texts = 0;
    core->text_sets[0] = 0;
    core->text_sets[1] = 0;
}

// Chooses which of the two sets of texts the menus use.
void RS_frontendCoreUseTextSet(FrontendCore *core, int set)
{
    core->texts = core->text_sets[set];
}
