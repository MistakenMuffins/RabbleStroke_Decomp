#include "data/data_manager.h"
#include "main/game_state.h"
#include "shading/texts.h"

// Finds a package by its name. Returns its data, still packed, or 0; then size isn't set.
inline const u8 *RS_findBuiltIn(const BuiltInPackages *packages, const char *name, unsigned int *size)
{
    const u8 *bytes = (const u8 *)packages;
    const BuiltInPackage *entries = (const BuiltInPackage *)&bytes[packages->table_offset];
    unsigned int count = packages->table_size / sizeof(BuiltInPackage);

    for (unsigned int i = 0; i < count; i++) {
        if (RS_stringCompareNoCase(entries[i].name, name) == 0) {
            *size = entries[i].size;
            return &bytes[entries[i].offset];
        }
    }
    return 0;
}

extern "C" {

// Loads the packages that the program itself has: the texts of the chosen language, the font, for Japanese the other font, and the pictures of the
// license screen. Each is unpacked before the next one begins. At last the memory that they were in is freed.
void fn_80038934()
{
    BuiltInPackages *packages = (BuiltInPackages *)RS_memGetLinkedData();
    unsigned int size;
    const u8 *data;

    // Copies nothing: RS_memInit has already moved the packages there (MemorySystem::linked_data)
    RS_memCopy(packages, program_linked_data, 0);

    data = RS_findBuiltIn(packages, RS_gamehubGetLanguageCode(SETTING_LANGUAGE), &size);
    RS_packageLoadFromMemory(data, size, RS_gamehubGetLanguageCode(SETTING_LANGUAGE), 0, 0, 0);
    if (RS_gamehubGetLanguage(SETTING_LANGUAGE) == LANGUAGE_JAPANESE) {
        data = RS_findBuiltIn(packages, "font_jp", &size);
        RS_packageLoadFromMemory(data, size, "font_jp", 0, 0, 0);
    } else {
        data = RS_findBuiltIn(packages, "font", &size);
        RS_packageLoadFromMemory(data, size, "font", 0, 0, 0);
    }
    data = RS_findBuiltIn(packages, "legal", &size);
    RS_packageLoadFromMemory(data, size, "legal", 0, 0, 0);
    RS_memFree(packages);
}

}
