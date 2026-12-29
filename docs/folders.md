# The folders of src/game

"Ranges" are the addresses of each run of sources in the game's memory, from the first function to the end of the last one.
The column "Factor 5" has the folder that the files were in there, as far as we know; "our reading" marks what we only suppose.
Which of Factor 5's files each source is: [source_files.md](source_files.md).

| Folder | What it holds | Factor 5 | Sources | Headers | Ranges |
|---|---|---|---:|---:|---|
| main | The course of the game: start of the program, main loop, the game's state, lives and scores, saved games, memory card, profile, message boxes, license screen | main | 10 | 8 | 7F200000-7F200D9C, 7F20F4CC-7F20FFF0, 7F313058-7F319F84, 7F3EBBD4-7F3EFCE0, 80004000-800040BC, 8001575C-80015820 |
| menus | The main menu and all its pages: level choice, options, craft choice, music and pictures, transitions | frontend | 15 | 7 | 7F5CD308-7F5F644C |
| hud | What stands on the screen during a level: radar, target computer, captions, hints, counters, versus displays, the pause screen and its Game Boy Advance side | ui | 13 | 8 | 7F59D994-7F5BFD48 |
| ai | The AI base class (AI), AIMOVE and its kinds of movement, paths, roaming ships, turrets' AI, bots on foot, squads, spawners | ai, ai/bot | 30 | 6 | 7F4BAD64-7F4EAF84 |
| scripts | Commands and conditions of the levels' scripts, and what runs them | ai/cPunch and its commands (our reading) | 14 | 1 | 7F4EAF84-7F4F8148 |
| level_data | What a level file describes: the objects to make, areas, waypoints, spawners, point lights, wingmen | world (l3d, l3dGame, l3dLights, l3dRanges) | 4 | 5 | 7F338410-7F343FC8 |
| levels | One class for each level with its settings and events, and the base class of the levels | level, level/campaign, classic, cooperative, hangar, versus, test | 92 | 7 | 7F319F84-7F338410 |
| objects | The object classes that are neither a craft nor a character: the table of objects, scenery, doors, generators, turrets, cables, pieces, power-ups, credits and scrolling text, R3Object, WObject | objects, objects/levels, objects/multiplayer, part of frontend | 61 | 25 | 29 runs between 7F20FFF0 and 7F37C0B4, see below |
| vehicles | Craft and walkers that the game or the computer moves: APC to Y-wing, speeders, landers, cruisers, the ships in the hangar and in the craft selection | objects, objects/hangars | 50 | 18 | 27 runs between 7F22AC00 and 7F2FD598, see below |
| characters | Characters and small figures (OBJbloke), animals, droids, their hand weapons and capes, legs (leg IK) | objects/characters, part of objects | 44 | 11 | 25 runs between 7F23A780 and 7F2FB58C, see below |
| player | What all players share, players on foot, on animals and in the hangar; their settings, collision answers, aiming, controls, models | player | 28 | 15 | 7F3EFCE0-7F3F6014, 7F412B24-7F413488, 7F4176C8-7F41D0AC, 7F42B168-7F438250, 7F48E614-7F4BAD64 |
| player_craft | The players' craft, one class each: settings, controls, sounds, cockpit; from the A-wing to the last car | player (one file for each craft) | 34 | 7 | 7F438250-7F48E614 |
| weapons | Weapon base classes, lasers, bombs, rockets, grenades, light sabers, ion cannons, players' weapons | weapons | 24 | 8 | 7F2FD598-7F313058 |
| camera | Cameras and what moves and blends them, camera zones, the players' cameras and their managers, breadcrumbs | camera, player/playerCamera* | 10 | 5 | 7F3F6014-7F40A840, 7F41D0AC-7F42B168 |
| collision | Tests of lines, balls and volumes against the ground, models, tiles and rooms; what a moving object does when it hits; octree and quad trees | collision, player/collisionHandler, part of opkg | 14 | 10 | 7F212C70-7F22381C, 7F34EF44-7F34FA94, 7F413488-7F4176C8 |
| physics | Particles with springs, cloth, forces | physics | 16 | 2 | 7F40A840-7F412B24 |
| animation | Animation players, tracks, clips, curves | animation | 8 | 5 | 7F4F8148-7F4FE078, 800139BC-8001575C |
| models | Model files, instances, meshes, materials of a model, mini instances, shadows of volumes | opkg, olema | 13 | 11 | 7F22381C-7F229F80, 7F391FBC-7F39D3E0 |
| effects | All effects (fx*): explosions, smoke, sparks, contrails, engine glow, marks, weather, water spray, light glows | effects | 41 | 27 | 7F4FE078-7F598CE8 |
| particles | The particle system that the FXPDL effects are built on | effects (the PDL system) | 3 | 3 | 7F598CE8-7F59D994 |
| graphics | The renderer: views, viewports, color correction, display lists, the frames that wait for the TV, pictures of the depth buffer, impostors, side pictures | cgx, prerender, sx/rendering | 21 | 14 | 7F229F80-7F22AC00, 7F3A80A4-7F3B35D4, 80008D1C-8000B4A4 |
| shading | Materials, shaders, textures and their cache, lights, shadows, fog, glow; also fonts and the drawing of texts | sx, scm | 41 | 32 | 7F3B35D4-7F3B8EE0, 7F3BB894-7F3DF508, 7F3E26A4-7F3E2DC0, 7F3E3758-7F3E448C |
| sky | Skies, clouds, planets, lightning | world/skies | 15 | 3 | 7F37044C-7F37BFA0, 7F37C0B4-7F37D5B0 |
| landscape | The ground of the levels, its corners and textures, water | world/landscape2, sx/shaders (ground and water) | 12 | 4 | 7F34FA94-7F35BC98, 7F3B8EE0-7F3BB894, 7F3DF508-7F3E26A4 |
| vegetation | Trees, ferns, grass | world/vegetation | 9 | 4 | 7F3602B0-7F37044C |
| tiles | Levels that are put together from tiles, with their buildings | world/tile | 6 | 2 | 7F35BC98-7F3602B0 |
| portals | Rooms and the openings between them, lightmaps, projectors | world/portal | 12 | 3 | 7F39D3E0-7F3A80A4 |
| asteroids | Asteroid fields, streams and dust | world/asteroid | 4 | 2 | 7F343FC8-7F34EF44 |
| cutscene | Cutscenes: actors, cameras, sounds, playback, the scenes of the hangar | cutscene | 15 | 8 | 7F37DE2C-7F391FBC |
| movie | Movies: THP and DivX files, reading, pictures and sound | movie | 6 | 1 | 7F5F644C-7F5FA770 |
| audio | Music, events, voices, narrator, sounds with a place, atmosphere, the streams of speech and music | audio, events | 21 | 12 | 7F5BFD48-7F5CD308, 8000B4A4-80010B54 |
| arcade | The game's side of the three arcade games: controls, picture, records, sound | legacy | 3 | 1 | 7F5FA770-7F5FDD58 |
| data | Packages, bundles, packed files, the registry of settings, SHA-1, texture streaming | data | 6 | 9 | 7F3E2DC0-7F3E3758, 7F3E448C-7F3EBBD4, 80038934-80038C28 |
| system | Disc, resources, threads, memory and virtual memory, reset of the console, controllers, random numbers, Game Boy Advance link; growable arrays and lists | gsys | 15 | 24 | 7F200D9C-7F2071E4, 7F20F1B4-7F20F4CC, 7F37D5B0-7F37DE2C, 800040BC-800050C4, 80005F48-80005F70, 80005FBC-80008D1C |
| math | Vectors, matrices, quaternions, angles, curves, lines | math | 4 | 10 | 7F2071E4-7F20F1B4 |

Together 714 sources and 318 headers. 23 more headers, those that everything shares and what the game calls in the libraries, are in `include/`.
The folder `asm` has 37 more functions: those that were hand-written assembly in the original and certainly are the game's own.

## Objects, vehicles and characters by address

Factor 5 had one source file for each class here, in the order of the alphabet, so the folder changes often from one address to the next.

- objects: 7F20FFF0-7F212C70, 7F235CA8-7F236760, 7F2379A0-7F23A780, 7F23ADCC-7F23D544, 7F248678-7F248768, 7F25C75C-7F25D2B8, 7F25DFE8-7F267D60, 7F273084-7F27428C, 7F275824-7F279884, 7F27B288-7F2810CC, 7F2813A4-7F289388, 7F289928-7F28C1F8, 7F29478C-7F2979F0, 7F2A1740-7F2A2A7C, 7F2A3C58-7F2A5794, 7F2B051C-7F2B3984, 7F2B6504-7F2B7E68, 7F2BEFF8-7F2C31B4, 7F2C7A1C-7F2C96EC, 7F2CE990-7F2CFA54, 7F2D0A78-7F2D0BB8, 7F2D23B8-7F2D4534, 7F2D921C-7F2E002C, 7F2E5BFC-7F2EDB68, 7F2EF204-7F2EF50C, 7F2F2094-7F2F3540, 7F2F419C-7F2F7F58, 7F2FB58C-7F2FD168, 7F37BFA0-7F37C0B4
- vehicles: 7F22AC00-7F235CA8, 7F236760-7F2379A0, 7F23E330-7F23F440, 7F2454F0-7F246A6C, 7F24716C-7F248678, 7F25D2B8-7F25DFE8, 7F267D60-7F273084, 7F28E3C4-7F29478C, 7F2979F0-7F29C618, 7F29E0F0-7F2A1740, 7F2A31E0-7F2A3C58, 7F2A5794-7F2A9688, 7F2A9EBC-7F2AA44C, 7F2ADE48-7F2B051C, 7F2B3984-7F2B6170, 7F2B80B0-7F2B8EE8, 7F2BA134-7F2BE4F8, 7F2C31B4-7F2C6880, 7F2C96EC-7F2CE990, 7F2D0468-7F2D0A78, 7F2D4534-7F2D921C, 7F2EDB68-7F2EEE10, 7F2EF50C-7F2F0854, 7F2F0EF4-7F2F2094, 7F2F3540-7F2F419C, 7F2F7F58-7F2F85C4, 7F2FD168-7F2FD598
- characters: 7F23A780-7F23ADCC, 7F23D544-7F23E330, 7F23F440-7F2454F0, 7F246A6C-7F24716C, 7F248768-7F25C75C, 7F27428C-7F275824, 7F279884-7F27B288, 7F2810CC-7F2813A4, 7F289388-7F289928, 7F28C1F8-7F28E3C4, 7F29C618-7F29E0F0, 7F2A2A7C-7F2A31E0, 7F2A9688-7F2A9EBC, 7F2AA44C-7F2ADE48, 7F2B6170-7F2B6504, 7F2B7E68-7F2B80B0, 7F2B8EE8-7F2BA134, 7F2BE4F8-7F2BEFF8, 7F2C6880-7F2C7A1C, 7F2CFA54-7F2D0468, 7F2D0BB8-7F2D23B8, 7F2E002C-7F2E5BFC, 7F2EEE10-7F2EF204, 7F2F0854-7F2F0EF4, 7F2F85C4-7F2FB58C
