# The game's source files

Factor 5 built the game from about 712 source files. The program doesn't say where one ends and the next begins, but it shows it in many places: the functions of a file stand
together, and so do its constants, texts and class tables, in the same order as the files. Where we don't know what Factor 5 called a file, the table says "(our name)".

| Says | Files | Meaning |
|---|---|---|
| sure | 381 | The program shows where the file begins |
| likely | 258 | Everything fits, but nothing proves it |
| guess | 73 | The best place we found |

That the game matches proves the code, not the borders: a border at a wrong place would match, too. 710 of the files are one source here. Two are
two sources: `pre_Impostors.cpp`, because original assembly stands in its middle (`asm/RS_impostorChooseLevel.s`), and `heaps.cpp`, whose static initializer is in `system/fn_80005F48.cpp`.
Eight functions of `f5math.cpp`, for projections, the view of a camera and the rotation of a matrix, are left out here: [config/GLRE64/left_out.txt](../config/GLRE64/left_out.txt) says why.

The list has both programs: `vm.dol`, the game itself, from 7F200000 on, and at the end the game's code in `main.dol` (the loader, parts of sound, animation and drawing), from 80004000 on.
`heaps.cpp` is only a part of its file: dlmalloc stood in front of it in the same one, and is a library here. The libraries aren't in this list.

| Begins at | File in `src/game/` | Factor 5's file | |
|---|---|---|---|
| 7F200000 | main/main.cpp | main/main.cpp | likely |
| 7F200D9C | system/gsysDebug.cpp | gsys/gsysDebug.cpp | guess |
| 7F200E78 | system/gsysDebugFont.cpp | gsys/gsysDebugFont.cpp | guess |
| 7F201280 | system/gsysDiskIO.cpp | gsys/gsysDiskIO.cpp | likely |
| 7F20192C | system/controllers.cpp | (our name) | likely |
| 7F202520 | system/gsysResource.cpp | gsys/gsysResource.cpp | guess |
| 7F203BE8 | system/stringTools.cpp | (our name) | guess |
| 7F20408C | system/gsysStream.cpp | gsys/gsysStream.cpp | likely |
| 7F206B74 | system/gsysThreads.cpp | gsys/gsysThreads.cpp | likely |
| 7F2071E4 | math/f5math.cpp | (our name) | likely |
| 7F20BCEC | math/f5math_Frustum.cpp | (our name) | likely |
| 7F20CABC | math/splineLine.cpp | (our name) | likely |
| 7F20D904 | math/st.cpp | main/st.cpp | likely |
| 7F20F1B4 | system/indexedList.cpp | main/indexedList.cpp | likely |
| 7F20F4CC | main/gameHub.cpp | main/gameHub.cpp | likely |
| 7F20FFF0 | objects/WObject.cpp | objects/WObject.cpp | guess |
| 7F212C70 | collision/treeData.cpp | collision/treeData.cpp | guess |
| 7F213C00 | collision/collisionObjects.cpp | (our name) | guess |
| 7F2192C8 | collision/collisions_BoxTests.cpp | collision/collisions_BoxTests.cpp | sure |
| 7F21A95C | collision/collision_Landscape2.cpp | collision/collision_Landscape2.cpp | likely |
| 7F21EF90 | collision/collision_Player.cpp | collision/collision_Player.cpp | likely |
| 7F21F454 | collision/collision_Portal.cpp | collision/collision_Portal.cpp | likely |
| 7F2202F8 | collision/collision_Tile.cpp | collision/collision_Tile.cpp | likely |
| 7F2227FC | collision/collision_Vegetation.cpp | collision/collision_Vegetation.cpp | sure |
| 7F223380 | collision/gjkBox.cpp | (our name) | likely |
| 7F223450 | collision/gjkCone.cpp | (our name) | sure |
| 7F2235A8 | collision/gjkCylinder.cpp | (our name) | sure |
| 7F223720 | collision/gjkSphere.cpp | (our name) | sure |
| 7F22381C | models/opkg.cpp | opkg/opkg.cpp | likely |
| 7F2293C4 | models/opkg_Shadows.cpp | opkg/opkg_Shadows.cpp | likely |
| 7F229788 | models/opkg_ShadowPool.cpp | opkg/opkg_ShadowPool.cpp | likely |
| 7F229F80 | graphics/image.cpp | main/image.cpp | likely |
| 7F22AC00 | vehicles/objAPC.cpp | objects/objAPC.cpp | sure |
| 7F22DD40 | vehicles/objATAT.cpp | objects/objATAT.cpp | sure |
| 7F231D04 | vehicles/objATATGun.cpp | objects/objATATGun.cpp | sure |
| 7F23218C | vehicles/objATPT.cpp | objects/objATPT.cpp | sure |
| 7F233C34 | vehicles/objATST.cpp | objects/objATST.cpp | sure |
| 7F235CA8 | objects/objAudio.cpp | objects/objAudio.cpp | sure |
| 7F236760 | vehicles/objAWing.cpp | objects/objAWing.cpp | sure |
| 7F2379A0 | objects/objBakuraMissileTower.cpp | objects/objBakuraMissileTower.cpp | sure |
| 7F238520 | objects/objBalloonCloth.cpp | objects/objBalloonCloth.cpp | sure |
| 7F23A780 | characters/objBantha.cpp | objects/characters/objBantha.cpp | sure |
| 7F23ADCC | objects/objBasicCable.cpp | objects/objBasicCable.cpp | sure |
| 7F23D544 | characters/objBattleDroid.cpp | objects/characters/objBattleDroid.cpp | likely |
| 7F23E330 | vehicles/objBlockadeRunner.cpp | objects/objBlockadeRunner.cpp | likely |
| 7F23F440 | characters/objBloke.cpp | objects/objBloke.cpp | sure |
| 7F24537C | characters/objBobaFett.cpp | (our name) | sure |
| 7F2454F0 | vehicles/objBWing.cpp | objects/objBWing.cpp | sure |
| 7F246A6C | characters/objC3PO.cpp | objects/characters/objC3PO.cpp | sure |
| 7F24716C | vehicles/objCalamariCruiser.cpp | objects/objCalamariCruiser.cpp | sure |
| 7F248678 | objects/objCapitalShip.cpp | (our name) | sure |
| 7F248768 | characters/objCharacter.cpp | objects/objCharacter.cpp | sure |
| 7F24DAEC | characters/objCharacterEwokSuperset.cpp | objects/characters/objCharacterEwokSuperset.cpp | sure |
| 7F24F2D0 | characters/objCharacterPickup.cpp | objects/objCharacterPickup.cpp | sure |
| 7F25077C | characters/objCharacterType1.cpp | (our name) | sure |
| 7F2516C0 | characters/objCharacterType2.cpp | objects/characters/objCharacterType2.cpp | sure |
| 7F253BA0 | characters/objCharacterType2LightSaber.cpp | objects/characters/objCharacterType2LightSaber.cpp | sure |
| 7F25461C | characters/objCharacterWeapon.cpp | objects/characters/objCharacterWeapon.cpp | sure |
| 7F25A11C | characters/objCharacterWeaponHarpoon.cpp | objects/characters/objCharacterWeaponHarpoon.cpp | sure |
| 7F25B180 | characters/objChewbacca.cpp | objects/characters/objChewbacca.cpp | sure |
| 7F25C75C | objects/objCloakingDevice.cpp | objects/objCloakingDevice.cpp | sure |
| 7F25D2B8 | vehicles/objCloudCar.cpp | objects/objCloudCar.cpp | sure |
| 7F25DFE8 | objects/objDsDeflectorTower.cpp | (our name) | sure |
| 7F25ED14 | objects/objCoop_04_MawExtras.cpp | objects/levels/objCoop_04_MawExtras.cpp | sure |
| 7F260DB4 | objects/objCoop_07_AcademyExtras.cpp | objects/levels/objCoop_07_AcademyExtras.cpp | sure |
| 7F263594 | objects/objCoop_08_BespinExtras.cpp | objects/levels/objCoop_08_BespinExtras.cpp | sure |
| 7F265DC0 | objects/objCoop_10_DS2Extras.cpp | objects/levels/objCoop_10_DS2Extras.cpp | sure |
| 7F267D60 | vehicles/objCraft.cpp | objects/objCraft.cpp | sure |
| 7F26C0B8 | vehicles/objCraftSelect.cpp | objects/objCraftSelect.cpp | sure |
| 7F273084 | objects/objCreditsScroller.cpp | objects/frontend/objCreditsScroller.cpp | sure |
| 7F27428C | characters/objDagobahBird.cpp | objects/characters/objDagobahBird.cpp | sure |
| 7F2748C0 | characters/objDagobahSpider.cpp | objects/characters/objDagobahSpider.cpp | sure |
| 7F274F54 | characters/objDarthVadar.cpp | objects/characters/objDarthVadar.cpp | sure |
| 7F275824 | objects/objDebris.cpp | objects/objDebris.cpp | sure |
| 7F2766D4 | objects/objDecomposeBase.cpp | objects/decomposed/objDecomposeBase.cpp | likely |
| 7F276F4C | objects/objDecomposeChild.cpp | (our name) | likely |
| 7F277180 | objects/objDoor.cpp | objects/objDoor.cpp | sure |
| 7F279884 | characters/objDroids.cpp | objects/characters/objDroids.cpp | sure |
| 7F27B288 | objects/objDSTrashCompactor.cpp | objects/objDSTrashCompactor.cpp | sure |
| 7F27BF08 | objects/objDummy.cpp | objects/objDummy.cpp | sure |
| 7F27C140 | objects/objE_02_HanExtras.cpp | objects/levels/objE_02_HanExtras.cpp | sure |
| 7F27D264 | objects/objElevatorPlatform.cpp | objects/objElevatorPlatform.cpp | sure |
| 7F27DD38 | objects/objEndorExtras.cpp | objects/objEndorExtras.cpp | sure |
| 7F2810CC | characters/objEwok.cpp | (our name) | sure |
| 7F2813A4 | objects/objFloatyForceObject.cpp | objects/objFloatyForceObject.cpp | sure |
| 7F282EFC | objects/objFlock.cpp | objects/objFlock.cpp | likely |
| 7F289388 | characters/objGamorreanGuard.cpp | objects/characters/objGamorreanGuard.cpp | likely |
| 7F289928 | objects/objGeneric.cpp | objects/objGeneric.cpp | sure |
| 7F28C1F8 | characters/objHan.cpp | objects/characters/objHan.cpp | likely |
| 7F28E3C4 | vehicles/objHangarCrafts.cpp | objects/hangars/objHangarCrafts.cpp | likely |
| 7F29478C | objects/objHangarStuff.cpp | objects/hangars/objHangarStuff.cpp | sure |
| 7F294B80 | objects/objHothExtras.cpp | objects/objHothExtras.cpp | likely |
| 7F2979F0 | vehicles/objImperialDrone.cpp | (our name) | likely |
| 7F298018 | vehicles/objImperialEscortCarrier.cpp | objects/objImperialEscortCarrier.cpp | sure |
| 7F29A5EC | vehicles/objImperialLandingShip.cpp | objects/objImperialLandingShip.cpp | sure |
| 7F29C618 | characters/objImperialOfficer.cpp | objects/characters/objImperialOfficer.cpp | likely |
| 7F29DFD8 | characters/objImperialScientist.cpp | (our name) | likely |
| 7F29E0F0 | vehicles/objImperialShuttle.cpp | objects/objImperialShuttle.cpp | sure |
| 7F29F65C | vehicles/objImperialShuttleGun.cpp | objects/objImperialShuttleGun.cpp | sure |
| 7F29FD24 | vehicles/objImperialSubmarine.cpp | objects/objImperialSubmarine.cpp | sure |
| 7F2A0EF4 | vehicles/objImperialTanker.cpp | objects/objImperialTanker.cpp | sure |
| 7F2A1740 | objects/objImperialTripodGun.cpp | objects/objImperialTripodGun.cpp | likely |
| 7F2A2A7C | characters/objInterrogatorDroid.cpp | objects/characters/objInterrogatorDroid.cpp | likely |
| 7F2A31E0 | vehicles/objJSF.cpp | objects/objJSF.cpp | sure |
| 7F2A3C58 | objects/objL_01_YavinExtras.cpp | objects/levels/objL_01_YavinExtras.cpp | sure |
| 7F2A4950 | objects/objL_03_RalltiirExtras.cpp | objects/levels/objL_03_RalltiirExtras.cpp | sure |
| 7F2A5794 | vehicles/objLander.cpp | objects/objLander.cpp | sure |
| 7F2A9688 | characters/objLando.cpp | objects/characters/objLando.cpp | sure |
| 7F2A9EBC | vehicles/objLandSpeeder.cpp | objects/objLandSpeeder.cpp | sure |
| 7F2AA44C | characters/objLeia.cpp | objects/characters/objLeia.cpp | likely |
| 7F2AC1AC | characters/objLukeCharacter.cpp | objects/objLukeCharacter.cpp | likely |
| 7F2ADE48 | vehicles/objMilleniumFalcon.cpp | objects/objMilleniumFalcon.cpp | sure |
| 7F2AF738 | vehicles/objMilleniumFalconGun.cpp | objects/objMilleniumFalconGun.cpp | sure |
| 7F2AFEE8 | vehicles/objMilleniumFalconMiniGun.cpp | objects/objMilleniumFalconMiniGun.cpp | sure |
| 7F2B051C | objects/objMultiPlayer.cpp | objects/multiplayer/objMultiPlayer.cpp | likely |
| 7F2B37E4 | objects/objNikto.cpp | (our name) | likely |
| 7F2B3984 | vehicles/objNSF.cpp | objects/objNSF.cpp | sure |
| 7F2B441C | vehicles/objProbeDroid.cpp | objects/objProbeDroid.cpp | sure |
| 7F2B6170 | characters/objQueequay.cpp | (our name) | sure |
| 7F2B6504 | objects/objRalltiirBomb.cpp | objects/objRalltiirBomb.cpp | likely |
| 7F2B7E68 | characters/objRebelAssaultTrooper.cpp | (our name) | likely |
| 7F2B80B0 | vehicles/objRebelCruiser.cpp | objects/objRebelCruiser.cpp | likely |
| 7F2B8EE8 | characters/objRebelHothTrooper.cpp | (our name) | likely |
| 7F2B8FF0 | characters/objRebelPilot.cpp | objects/characters/objRebelPilot.cpp | sure |
| 7F2B9848 | characters/objRebelSecurityTrooper.cpp | objects/characters/objRebelSecurityTrooper.cpp | sure |
| 7F2BA134 | vehicles/objRebelTransport.cpp | objects/objRebelTransport.cpp | sure |
| 7F2BC43C | vehicles/objRepublicGunship.cpp | objects/objRepublicGunship.cpp | sure |
| 7F2BDFDC | vehicles/objSailBarge.cpp | objects/objSailBarge.cpp | sure |
| 7F2BE4F8 | characters/objSarkli.cpp | objects/characters/objSarkli.cpp | sure |
| 7F2BEA78 | characters/objSarlaccPitMonster.cpp | objects/characters/objSarlaccPitMonster.cpp | sure |
| 7F2BEFF8 | objects/objScoutTrooper.cpp | (our name) | sure |
| 7F2BF2F0 | objects/objSeekerBall.cpp | objects/objSeekerBall.cpp | sure |
| 7F2BF744 | objects/objShieldGenerator.cpp | objects/objShieldGenerator.cpp | sure |
| 7F2C1E5C | objects/objSimple.cpp | objects/objSimple.cpp | sure |
| 7F2C31B4 | vehicles/objSkiff.cpp | objects/objSkiff.cpp | sure |
| 7F2C3E0C | vehicles/objSkyHopper.cpp | objects/objSkyHopper.cpp | sure |
| 7F2C4818 | vehicles/objSlave.cpp | objects/objSlave.cpp | sure |
| 7F2C5510 | vehicles/objSnowSpeeder.cpp | objects/objSnowSpeeder.cpp | sure |
| 7F2C6880 | characters/objSnowTrooper.cpp | objects/characters/objSnowTrooper.cpp | sure |
| 7F2C7A1C | objects/objSpaceStation.cpp | objects/objSpaceStation.cpp | sure |
| 7F2C96EC | vehicles/objSpeederBike.cpp | objects/objSpeederBike.cpp | sure |
| 7F2CB290 | vehicles/objStarDestroyer.cpp | objects/objStarDestroyer.cpp | sure |
| 7F2CE990 | objects/objStarWarsScroller.cpp | objects/frontend/objStarWarsScroller.cpp | likely |
| 7F2CFA54 | characters/objStormCommando.cpp | (our name) | likely |
| 7F2CFDDC | characters/objStormTrooper.cpp | (our name) | likely |
| 7F2D0048 | characters/objStormTrooperPad.cpp | (our name) | likely |
| 7F2D0468 | vehicles/objSwoopBike.cpp | objects/objSwoopBike.cpp | likely |
| 7F2D0A78 | objects/objDodonna.cpp | (our name) | likely |
| 7F2D0BB8 | characters/objTaunTaun.cpp | objects/characters/objTaunTaun.cpp | likely |
| 7F2D23B8 | objects/objTechUpgrade.cpp | objects/objTechUpgrade.cpp | likely |
| 7F2D4534 | vehicles/objTieBomber.cpp | objects/objTieBomber.cpp | likely |
| 7F2D5360 | vehicles/objTieFighter.cpp | objects/objTieFighter.cpp | sure |
| 7F2D6F88 | vehicles/objTieHunter.cpp | objects/objTieHunter.cpp | sure |
| 7F2D7E38 | vehicles/objTieInterceptor.cpp | objects/objTieInterceptor.cpp | likely |
| 7F2D8A74 | vehicles/objTieVader.cpp | objects/objTieVader.cpp | likely |
| 7F2D921C | objects/objTowCable.cpp | objects/objTowCable.cpp | sure |
| 7F2DE12C | objects/objTree.cpp | objects/objTree.cpp | sure |
| 7F2DF0FC | objects/objTripod.cpp | objects/objTripod.cpp | likely |
| 7F2E002C | characters/objTrooper.cpp | objects/characters/objTrooper.cpp | likely |
| 7F2E598C | characters/objTrooperWeapon.cpp | objects/characters/objTrooperWeapon.cpp | sure |
| 7F2E5BFC | objects/objTurret.cpp | objects/objTurret.cpp | sure |
| 7F2E71AC | objects/objTurretDeathStar.cpp | objects/objTurretDeathStar.cpp | sure |
| 7F2E855C | objects/objTurretTripod.cpp | objects/objTurretTripod.cpp | likely |
| 7F2EA584 | objects/objTurretWaterPlanet.cpp | objects/objTurretWaterPlanet.cpp | guess |
| 7F2EAD18 | objects/objTuskenRaider.cpp | (our name) | guess |
| 7F2EAE2C | objects/objTycho.cpp | (our name) | likely |
| 7F2EAF0C | objects/objVolumetricFog.cpp | objects/objVolumetricFog.cpp | sure |
| 7F2EBA38 | objects/objW_04_Gas.cpp | objects/levels/objW_04_Gas.cpp | sure |
| 7F2ED164 | objects/objW_05_FondorShipyards.cpp | objects/levels/objW_05_FondorShipyards.cpp | sure |
| 7F2EDB68 | vehicles/objWalker.cpp | objects/objWalker.cpp | sure |
| 7F2EEE10 | characters/objWedge.cpp | objects/characters/objWedge.cpp | likely |
| 7F2EF204 | objects/objWorldDummy.cpp | objects/objWorldDummy.cpp | likely |
| 7F2EF50C | vehicles/objXWing.cpp | objects/objXWing.cpp | likely |
| 7F2F0854 | characters/objYoda.cpp | objects/characters/objYoda.cpp | sure |
| 7F2F0EF4 | vehicles/objYWing.cpp | objects/objYWing.cpp | sure |
| 7F2F2094 | objects/objCutsceneMovie.cpp | (our name) | sure |
| 7F2F246C | objects/objWaterfall.cpp | objects/objWaterfall.cpp | sure |
| 7F2F3540 | vehicles/objRudisCar.cpp | objects/objRudisCar.cpp | sure |
| 7F2F419C | objects/cloth.cpp | objects/cloth.cpp | likely |
| 7F2F75D4 | objects/clothManager.cpp | objects/clothManager.cpp | guess |
| 7F2F7F58 | vehicles/flaps.cpp | objects/flaps.cpp | likely |
| 7F2F85C4 | characters/legIK.cpp | objects/characters/legIK.cpp | sure |
| 7F2FB58C | objects/R3Object.cpp | objects/R3Object.cpp | sure |
| 7F2FCE6C | objects/towCableTarget.cpp | (our name) | likely |
| 7F2FD168 | vehicles/wings.cpp | (our name) | likely |
| 7F2FD598 | weapons/wpnBasic.cpp | weapons/wpnBasic.cpp | likely |
| 7F2FE1C0 | weapons/wpnPlayerBase.cpp | (our name) | likely |
| 7F2FEA68 | weapons/wpnBomb.cpp | weapons/wpnBomb.cpp | sure |
| 7F300290 | weapons/wpnCtrlBomb.cpp | (our name) | likely |
| 7F30072C | weapons/wpnBombCtrlPlayer.cpp | weapons/wpnBombCtrlPlayer.cpp | likely |
| 7F300E40 | weapons/wpnGrenade.cpp | weapons/wpnGrenade.cpp | likely |
| 7F301B88 | weapons/wpnCtrlGrenade.cpp | (our name) | sure |
| 7F301F90 | weapons/wpnPlayerGrenade.cpp | (our name) | sure |
| 7F3026D0 | weapons/wpnPlayerIon.cpp | (our name) | sure |
| 7F302E20 | weapons/wpnLaser.cpp | weapons/wpnLaser.cpp | sure |
| 7F306660 | weapons/wpnLaserObject.cpp | weapons/wpnLaserObject.cpp | sure |
| 7F306950 | weapons/wpnCtrlLaser.cpp | (our name) | sure |
| 7F307358 | weapons/wpnPlayerLaser.cpp | (our name) | sure |
| 7F307FEC | weapons/wpnLightSaber.cpp | weapons/wpnLightSaber.cpp | sure |
| 7F308FE4 | weapons/wpnRocket.cpp | weapons/wpnRocket.cpp | sure |
| 7F30D188 | weapons/wpnRocketCtrl.cpp | weapons/wpnRocketCtrl.cpp | sure |
| 7F30DB98 | weapons/wpnRocketCtrlPlayer.cpp | weapons/wpnRocketCtrlPlayer.cpp | sure |
| 7F30EE70 | weapons/wpnPlayerShield.cpp | (our name) | sure |
| 7F30F15C | weapons/wpnStunGun.cpp | weapons/wpnStunGun.cpp | sure |
| 7F310674 | weapons/wpnCtrlStunGun.cpp | (our name) | sure |
| 7F310910 | weapons/wpnPlayerStunGun.cpp | (our name) | likely |
| 7F31119C | weapons/delayedShots.cpp | (our name) | likely |
| 7F3115DC | weapons/wpnSonicMine.cpp | weapons/wpnSonicMine.cpp | sure |
| 7F312EE4 | weapons/wpnSettings.cpp | weapons/wpnSettings.cpp | sure |
| 7F313058 | main/game.cpp | main/game.cpp | sure |
| 7F316154 | main/gameSettings.cpp | main/gameSettings.cpp | likely |
| 7F319AE4 | main/gameLives.cpp | (our name) | likely |
| 7F319F84 | levels/level.cpp | level/level.cpp | likely |
| 7F322A44 | levels/levelBonus.cpp | (our name) | likely |
| 7F322B90 | levels/levelCamp.cpp | (our name) | likely |
| 7F322D00 | levels/levelCoop.cpp | (our name) | likely |
| 7F322ED4 | levels/levelVersus.cpp | (our name) | sure |
| 7F3232D4 | levels/level_Frontend.cpp | level/level_Frontend.cpp | sure |
| 7F32422C | levels/level_B_01_DeathStarEscape.cpp | (our name) | sure |
| 7F3246A4 | levels/level_B_02_Hoth.cpp | (our name) | sure |
| 7F324ADC | levels/level_B_03_Bespin.cpp | (our name) | sure |
| 7F324EB0 | levels/level_B_04_Dagobah.cpp | (our name) | sure |
| 7F325160 | levels/level_B_05_SarlaccPit.cpp | (our name) | sure |
| 7F3253B8 | levels/level_B_06_Executor.cpp | (our name) | sure |
| 7F325A04 | levels/level_B_07_Endurance.cpp | (our name) | sure |
| 7F325C7C | levels/level_Training.cpp | level/campaign/level_Training.cpp | sure |
| 7F326A60 | levels/level_E_01_Luke.cpp | level/campaign/level_E_01_Luke.cpp | sure |
| 7F326FE8 | levels/level_E_02_Han.cpp | level/campaign/level_E_02_Han.cpp | sure |
| 7F32771C | levels/level_L_01_Yavin.cpp | (our name) | sure |
| 7F3283E4 | levels/level_L_02_Dantooine.cpp | (our name) | sure |
| 7F328920 | levels/level_L_03_Ralltiir.cpp | (our name) | sure |
| 7F328DC8 | levels/level_L_04_Ralltiir_Part2.cpp | (our name) | sure |
| 7F329234 | levels/level_L_06_Hoth.cpp | (our name) | sure |
| 7F329DF8 | levels/level_W_01_Bakura.cpp | level/campaign/level_W_01_Bakura.cpp | sure |
| 7F32A618 | levels/level_W_02_Ep2.cpp | level/campaign/level_W_02_Ep2.cpp | sure |
| 7F32A9A8 | levels/level_W_03_Omega3and4.cpp | (our name) | sure |
| 7F32B22C | levels/level_W_04_Omega4.cpp | (our name) | sure |
| 7F32B63C | levels/level_W_05_FondorShipyards.cpp | (our name) | sure |
| 7F32BE54 | levels/level_coop_01_DS1.cpp | (our name) | sure |
| 7F32C3F0 | levels/level_coop_02_Ison.cpp | (our name) | sure |
| 7F32C5A8 | levels/level_coop_03_Hoth.cpp | (our name) | sure |
| 7F32C7C0 | levels/level_coop_04_Maw.cpp | (our name) | sure |
| 7F32CA30 | levels/level_Coop_05_Razor.cpp | level/cooperative/level_Coop_05_Razor.cpp | sure |
| 7F32D20C | levels/level_coop_06_Kothlis.cpp | (our name) | sure |
| 7F32D504 | levels/level_coop_07_Academy.cpp | (our name) | sure |
| 7F32D9BC | levels/level_coop_08_Bespin.cpp | (our name) | sure |
| 7F32E054 | levels/level_coop_09_Endor.cpp | (our name) | sure |
| 7F32E8F4 | levels/level_Coop_10_DS2.cpp | level/cooperative/level_Coop_10_DS2.cpp | sure |
| 7F32ED38 | levels/level_coop_11_FalconGunner.cpp | (our name) | sure |
| 7F32EEF8 | levels/level_coop_12_Asteroids.cpp | (our name) | sure |
| 7F32F084 | levels/level_coop_15_Endurance.cpp | (our name) | sure |
| 7F32F338 | levels/level_Vs_DOG_F_DeathStar2.cpp | level/versus/level_Vs_DOG_F_DeathStar2.cpp | sure |
| 7F32F554 | levels/level_Vs_DOG_F_Asteroids.cpp | level/versus/level_Vs_DOG_F_Asteroids.cpp | sure |
| 7F32F6C0 | levels/level_vs_DOG_F_Bespin.cpp | (our name) | sure |
| 7F32F8A8 | levels/level_vs_DOG_F_Hoth.cpp | (our name) | sure |
| 7F32FACC | levels/level_vs_DOG_F_Ison.cpp | (our name) | sure |
| 7F32FC58 | levels/level_vs_DOG_F_EndorSpace.cpp | (our name) | sure |
| 7F32FE1C | levels/level_vs_RAC_F_DeathStarTrench.cpp | (our name) | sure |
| 7F32FFB4 | levels/level_Vs_RAC_S_EndorSurface.cpp | level/versus/level_Vs_RAC_S_EndorSurface.cpp | sure |
| 7F330358 | levels/level_vs_RAC_S_Tatooine.cpp | (our name) | sure |
| 7F3304E4 | levels/level_vs_RAM_F_Asteroids.cpp | (our name) | sure |
| 7F330674 | levels/level_vs_RAM_F_GasPlatform.cpp | (our name) | sure |
| 7F330858 | levels/level_vs_RAM_F_DeathStar.cpp | (our name) | sure |
| 7F3309E0 | levels/level_vs_RAM_F_Hoth.cpp | (our name) | sure |
| 7F330C08 | levels/level_vs_RAM_F_Kothlis.cpp | (our name) | sure |
| 7F330E98 | levels/level_Vs_RAM_S_Hoth.cpp | level/versus/level_Vs_RAM_S_Hoth.cpp | sure |
| 7F3310A0 | levels/level_Vs_RAM_W_Endor.cpp | level/versus/level_Vs_RAM_W_Endor.cpp | sure |
| 7F33148C | levels/level_vs_RAM_W_Tatooine.cpp | (our name) | sure |
| 7F331638 | levels/level_Vs_TAG_F_Asteroids.cpp | level/versus/level_Vs_TAG_F_Asteroids.cpp | sure |
| 7F3317A4 | levels/level_vs_TAG_F_Tatooine.cpp | (our name) | sure |
| 7F331910 | levels/level_vs_TAG_F_Academy.cpp | (our name) | sure |
| 7F331B90 | levels/level_vs_TAG_F_Kothlis.cpp | (our name) | sure |
| 7F331E20 | levels/level_vs_TAG_F_Maw.cpp | (our name) | sure |
| 7F331FD4 | levels/level_vs_TAG_S_Hoth.cpp | (our name) | sure |
| 7F33219C | levels/level_Test.cpp | level/test/level_Test.cpp | sure |
| 7F3329B4 | levels/levelTestAchim.cpp | (our name) | sure |
| 7F332B20 | levels/level_Test_E3_all.cpp | level/test/level_Test_E3_all.cpp | sure |
| 7F333308 | levels/level_Hangar.cpp | level/hangar/level_Hangar.cpp | likely |
| 7F335A98 | levels/level_Hangar_Calamari.cpp | level/hangar/level_Hangar_Calamari.cpp | likely |
| 7F335DD0 | levels/level_Hangar_Hoth.cpp | (our name) | sure |
| 7F336000 | levels/level_Hangar_Imperial.cpp | level/hangar/level_Hangar_Imperial.cpp | sure |
| 7F3363EC | levels/level_Hangar_Yavin.cpp | level/hangar/level_Hangar_Yavin.cpp | sure |
| 7F336714 | levels/level_Hangar_Text.cpp | level/hangar/level_Hangar_Text.cpp | sure |
| 7F33760C | levels/level_Arcade.cpp | (our name) | likely |
| 7F3379A4 | levels/levelImperialIndoorBonusCommon.cpp | (our name) | likely |
| 7F337AEC | levels/levelHit_B_02_Hoth.cpp | (our name) | sure |
| 7F337B38 | levels/levelHit_B_03_Bespin.cpp | (our name) | sure |
| 7F337B84 | levels/levelHit_B_04_Dagobah.cpp | (our name) | sure |
| 7F337BD0 | levels/levelHit_B_05_SarlaccPit.cpp | (our name) | sure |
| 7F337C1C | levels/levelHit_B_07_Endurance.cpp | (our name) | sure |
| 7F337C68 | levels/levelHit_coop_06_Kothlis.cpp | (our name) | sure |
| 7F337CA0 | levels/levelHit_E_01_Luke.cpp | (our name) | sure |
| 7F337CEC | levels/levelEndorCommon.cpp | (our name) | likely |
| 7F338000 | levels/levelHit_L_01_Yavin.cpp | (our name) | likely |
| 7F338068 | levels/levelHit_L_02_Dantooine.cpp | (our name) | sure |
| 7F3380A0 | levels/levelHit_L_03_Ralltiir.cpp | (our name) | sure |
| 7F33815C | levels/levelHit_L_04_Ralltiir_Part2.cpp | (our name) | sure |
| 7F3381A8 | levels/levelHit_L_06_Hoth.cpp | (our name) | sure |
| 7F3381F4 | levels/levelHit_RAM_F_Kothlis.cpp | (our name) | sure |
| 7F33822C | levels/levelHit_TAG_F_Kothlis.cpp | (our name) | sure |
| 7F338264 | levels/levelHit_W_01_Bakura.cpp | (our name) | sure |
| 7F3382AC | levels/levelHit_W_02_Ep2.cpp | (our name) | sure |
| 7F3382F8 | levels/levelHit_W_03_Omega3and4.cpp | (our name) | sure |
| 7F3383C4 | levels/levelHit_W_04_Omega4.cpp | (our name) | sure |
| 7F338410 | level_data/l3d.cpp | world/l3d.cpp | sure |
| 7F33B35C | level_data/l3dCreate.cpp | (our name) | likely |
| 7F342AA4 | level_data/l3dRanges.cpp | world/l3dRanges.cpp | guess |
| 7F343B54 | level_data/l3dLights.cpp | world/l3dLights.cpp | guess |
| 7F343FC8 | asteroids/asteroid.cpp | world/asteroid/asteroid.cpp | sure |
| 7F349B68 | asteroids/asteroidOctTree.cpp | world/asteroid/asteroidOctTree.cpp | likely |
| 7F34AD40 | asteroids/debris.cpp | world/debris/debris.cpp | likely |
| 7F34DD9C | asteroids/debrisStream.cpp | world/debris/debrisStream.cpp | likely |
| 7F34EF44 | collision/quadTreeStatic.cpp | (our name) | likely |
| 7F34FA94 | landscape/landscape2_CacheControl.cpp | world/landscape2/landscape2_CacheControl.cpp | likely |
| 7F3534F0 | landscape/landscape2_Data.cpp | world/landscape2/landscape2_Data.cpp | likely |
| 7F353E90 | landscape/landscape2_Lights.cpp | world/landscape2/landscape2_Lights.cpp | guess |
| 7F35480C | landscape/landscape2_ProjectedReflections.cpp | world/landscape2/landscape2_ProjectedReflections.cpp | guess |
| 7F354980 | landscape/landscape2_ProjectedShadows.cpp | world/landscape2/landscape2_ProjectedShadows.cpp | guess |
| 7F354B10 | landscape/landscape2_Render.cpp | world/landscape2/landscape2_Render.cpp | guess |
| 7F355C0C | landscape/landscape2_SendGeometry.cpp | world/landscape2/landscape2_SendGeometry.cpp | likely |
| 7F35616C | landscape/landscape2_VertexGeneration.cpp | world/landscape2/landscape2_VertexGeneration.cpp | likely |
| 7F3582FC | landscape/landscape2_Visibility.cpp | world/landscape2/landscape2_Visibility.cpp | likely |
| 7F35B1CC | landscape/landscape2_Water.cpp | world/landscape2/landscape2_Water.cpp | likely |
| 7F35BC98 | tiles/tile_BuildingLight.cpp | world/tile/tile_BuildingLight.cpp | likely |
| 7F35C09C | tiles/tile_Data.cpp | world/tile/tile_Data.cpp | guess |
| 7F35D510 | tiles/tile_Emboss.cpp | world/tile/tile_Emboss.cpp | guess |
| 7F35D694 | tiles/tile_Lights.cpp | world/tile/tile_Lights.cpp | likely |
| 7F35D84C | tiles/tile_Render.cpp | world/tile/tile_Render.cpp | likely |
| 7F35FE38 | tiles/tile_Shadows.cpp | world/tile/tile_Shadows.cpp | guess |
| 7F3602B0 | vegetation/vegetation_Cache.cpp | world/vegetation/vegetation_Cache.cpp | guess |
| 7F36050C | vegetation/vegetation_Data.cpp | world/vegetation/vegetation_Data.cpp | sure |
| 7F363734 | vegetation/vegetation_GX.cpp | world/vegetation/vegetation_GX.cpp | likely |
| 7F364910 | vegetation/vegetation_Interaction.cpp | world/vegetation/vegetation_Interaction.cpp | likely |
| 7F3654C8 | vegetation/vegetation_Occluder.cpp | world/vegetation/vegetation_Occluder.cpp | likely |
| 7F365FD4 | vegetation/vegetation_Render.cpp | world/vegetation/vegetation_Render.cpp | sure |
| 7F36AF6C | vegetation/vegetation_PosManager.cpp | world/vegetation/vegetation_PosManager.cpp | guess |
| 7F36CE5C | vegetation/vegetation_Render2.cpp | world/vegetation/vegetation_Render2.cpp | guess |
| 7F36FC68 | vegetation/vegetationModels.cpp | (our name) | likely |
| 7F37044C | sky/skyBakura.cpp | world/skies/skyBakura.cpp | likely |
| 7F3706B4 | sky/skyBasic.cpp | world/skies/skyBasic.cpp | likely |
| 7F377500 | sky/skyBespin.cpp | world/skies/skyBespin.cpp | sure |
| 7F3780D4 | sky/skyEndor.cpp | world/skies/skyEndor.cpp | sure |
| 7F3782F4 | sky/skyEndorSpace.cpp | world/skies/skyEndorSpace.cpp | sure |
| 7F378864 | sky/skyGas.cpp | world/skies/skyGas.cpp | likely |
| 7F3796EC | sky/skyGeneric.cpp | world/skies/skyGeneric.cpp | likely |
| 7F37A2C8 | sky/skyHoth.cpp | world/skies/skyHoth.cpp | sure |
| 7F37ABFC | sky/skyIson.cpp | world/skies/skyIson.cpp | sure |
| 7F37AFEC | sky/skyKothlis.cpp | world/skies/skyKothlis.cpp | sure |
| 7F37B4E0 | sky/skyMaw.cpp | world/skies/skyMaw.cpp | sure |
| 7F37BFA0 | objects/skyOrdMantell.cpp | world/skies/skyOrdMantell.cpp | sure |
| 7F37C0B4 | sky/skyPrefsbelt.cpp | world/skies/skyPrefsbelt.cpp | sure |
| 7F37C754 | sky/skyRalltiir.cpp | world/skies/skyRalltiir.cpp | likely |
| 7F37C8FC | sky/skySun.cpp | (our name) | likely |
| 7F37CAC0 | sky/skyYavin.cpp | world/skies/skyYavin.cpp | guess |
| 7F37D5B0 | system/gbaLink.cpp | (our name) | guess |
| 7F37DE2C | cutscene/csPlayer.cpp | cutscene/csPlayer.cpp | likely |
| 7F380AE0 | cutscene/csActor.cpp | (our name) | sure |
| 7F38111C | cutscene/csEvent.cpp | cutscene/csEvent.cpp | sure |
| 7F382068 | cutscene/csEventHandler.cpp | cutscene/csEventHandler.cpp | sure |
| 7F3856D4 | cutscene/csSequence.cpp | cutscene/csSequence.cpp | sure |
| 7F3859C0 | cutscene/csCameraList.cpp | (our name) | guess |
| 7F385C08 | cutscene/csCameraSet.cpp | cutscene/csCameraSet.cpp | sure |
| 7F387100 | cutscene/csObjGeneric.cpp | cutscene/csObjGeneric.cpp | sure |
| 7F38DF14 | cutscene/cSVFXprojection.cpp | (our name) | likely |
| 7F38E5D4 | cutscene/csLegacyVFX.cpp | cutscene/csLegacyVFX.cpp | likely |
| 7F38E750 | cutscene/csGameServices.cpp | (our name) | sure |
| 7F38F130 | cutscene/csSceneList.cpp | (our name) | guess |
| 7F38F1B8 | cutscene/csServices.cpp | cutscene/csServices.cpp | sure |
| 7F38F9D8 | cutscene/csHangarPlayer.cpp | cutscene/csHangarPlayer.cpp | sure |
| 7F3903F4 | cutscene/csHangarScenes.cpp | (our name) | sure |
| 7F391FBC | models/olema_AlphaSort.cpp | olema/olema_AlphaSort.cpp | sure |
| 7F3925CC | models/olema_Geom_Mtx.cpp | olema/olema_Geom_Mtx.cpp | sure |
| 7F393E38 | models/olema_Visibility.cpp | olema/olema_Visibility.cpp | likely |
| 7F39573C | models/olema_Geom.cpp | olema/olema_Geom.cpp | likely |
| 7F396BA4 | models/olema_Mini.cpp | olema/olema_Mini.cpp | likely |
| 7F397AF4 | models/olema_Relo.cpp | olema/olema_Relo.cpp | likely |
| 7F398EF0 | models/olema_Render.cpp | olema/olema_Render.cpp | likely |
| 7F39A288 | models/olema_VolumetricShadows.cpp | olema/olema_VolumetricShadows.cpp | likely |
| 7F39B1F8 | models/olema_BoneShadows.cpp | olema/olema_BoneShadows.cpp | sure |
| 7F39C044 | models/olema_SimpleShadows.cpp | olema/olema_SimpleShadows.cpp | sure |
| 7F39D3E0 | portals/portal_FX.cpp | world/portal/portal_FX.cpp | likely |
| 7F39ED94 | portals/portal_Lightmap.cpp | world/portal/portal_Lightmap.cpp | likely |
| 7F39FC08 | portals/portal_Lighting.cpp | world/portal/portal_Lighting.cpp | likely |
| 7F3A2248 | portals/portal_LightmapLoadBalancing.cpp | world/portal/portal_LightmapLoadBalancing.cpp | likely |
| 7F3A2F3C | portals/portal_Portals.cpp | world/portal/portal_Portals.cpp | likely |
| 7F3A36D0 | portals/portal_ProjectedShadows.cpp | world/portal/portal_ProjectedShadows.cpp | guess |
| 7F3A3AC4 | portals/portal_Projectors.cpp | world/portal/portal_Projectors.cpp | guess |
| 7F3A4BB0 | portals/portal_Render.cpp | world/portal/portal_Render.cpp | likely |
| 7F3A5AD4 | portals/portal_Sectors.cpp | world/portal/portal_Sectors.cpp | likely |
| 7F3A63F8 | portals/portal_Tree.cpp | world/portal/portal_Tree.cpp | likely |
| 7F3A74B0 | portals/portal_World.cpp | world/portal/portal_World.cpp | likely |
| 7F3A7D88 | portals/portalPath.cpp | (our name) | likely |
| 7F3A80A4 | graphics/rendering.cpp | rendering/rendering.cpp | sure |
| 7F3A93B4 | graphics/gx_Buffering.cpp | cgx/gx_Buffering.cpp | likely |
| 7F3AA1D0 | graphics/gx_CameraEdges.cpp | (our name) | guess |
| 7F3AA348 | graphics/gx_Camera.cpp | cgx/gx_Camera.cpp | guess |
| 7F3AB274 | graphics/gx_DebugDraw.cpp | cgx/gx_DebugDraw.cpp | guess |
| 7F3AB464 | graphics/gx_Device.cpp | cgx/gx_Device.cpp | guess |
| 7F3AB8A4 | graphics/gx_Layout.cpp | cgx/gx_Layout.cpp | likely |
| 7F3AC4FC | graphics/gx_Rastport.cpp | cgx/gx_Rastport.cpp | likely |
| 7F3AF7F8 | graphics/gx_Screen.cpp | cgx/gx_Screen.cpp | likely |
| 7F3B034C | graphics/gx_Viewport.cpp | cgx/gx_Viewport.cpp | likely |
| 7F3B0868 | graphics/ (2 files) | prerender/pre_Impostors.cpp | likely |
| 7F3B1924 | graphics/pre_ImpostorTexturePool.cpp | prerender/pre_ImpostorTexturePool.cpp | likely |
| 7F3B1DEC | graphics/pre_ModelLights.cpp | (our name) | likely |
| 7F3B20DC | graphics/pre_Sprite3D.cpp | prerender/pre_Sprite3D.cpp | likely |
| 7F3B35D4 | shading/shading.cpp | sx/shading.cpp | likely |
| 7F3B3FD8 | shading/shading_Blooming.cpp | sx/post/shading_Blooming.cpp | likely |
| 7F3B4A60 | shading/shading_Color.cpp | sx/utilities/shading_Color.cpp | guess |
| 7F3B5388 | shading/shading_Config.cpp | sx/rendering/shading_Config.cpp | guess |
| 7F3B5674 | shading/shading_Dither.cpp | (our name) | likely |
| 7F3B58D4 | shading/shading_EnvironmentmapGenerator.cpp | sx/reflections/shading_EnvironmentmapGenerator.cpp | likely |
| 7F3B649C | shading/shading_FeedbackTexture.cpp | (our name) | guess |
| 7F3B719C | shading/shading_FifoControl.cpp | sx/rendering/shading_FifoControl.cpp | guess |
| 7F3B7614 | shading/shading_FontRendering.cpp | sx/text/shading_FontRendering.cpp | likely |
| 7F3B7EF0 | shading/shading_FreeList.cpp | sx/utilities/shading_FreeList.cpp | likely |
| 7F3B82D8 | shading/shading_ModelTextures.cpp | (our name) | likely |
| 7F3B89D8 | shading/shading_KonstColors.cpp | sx/rendering/shading_KonstColors.cpp | likely |
| 7F3B8EE0 | landscape/shading_LandscapeShader.cpp | sx/landscape/shading_LandscapeShader.cpp | likely |
| 7F3BB894 | shading/shading_LayeredFog.cpp | sx/fog/shading_LayeredFog.cpp | likely |
| 7F3BD0C0 | shading/shading_LightGroups.cpp | sx/lights/shading_LightGroups.cpp | likely |
| 7F3BDAB4 | shading/shading_UtilityMaps.cpp | sx/utilities/shading_UtilityMaps.cpp | likely |
| 7F3BEEE4 | shading/shading_ColorRamp.cpp | (our name) | likely |
| 7F3BF19C | shading/shading_Lights.cpp | sx/lights/shading_Lights.cpp | likely |
| 7F3C06A4 | shading/shading_LightScattering.cpp | sx/lights/shading_LightScattering.cpp | likely |
| 7F3C2B74 | shading/shading_Math.cpp | sx/rendering/shading_Math.cpp | likely |
| 7F3C2D5C | shading/shading_MovieShaders.cpp | sx/rendering/shading_MovieShaders.cpp | likely |
| 7F3C3F04 | shading/shading_PlanarReflections.cpp | sx/reflections/shading_PlanarReflections.cpp | likely |
| 7F3C4840 | shading/shading_PostEffects.cpp | sx/post/shading_PostEffects.cpp | likely |
| 7F3C5E70 | shading/shading_PostInstance.cpp | sx/post/shading_PostInstance.cpp | likely |
| 7F3C74A0 | shading/shading_Projectors.cpp | sx/projectors/shading_Projectors.cpp | likely |
| 7F3C8668 | shading/shading_ProjectorsGlobal.cpp | sx/projectors/shading_ProjectorsGlobal.cpp | likely |
| 7F3C8E74 | shading/shading_ScreenOverlay.cpp | (our name) | likely |
| 7F3C975C | shading/shading_Shaders.cpp | sx/shaders/shading_Shaders.cpp | likely |
| 7F3D5654 | shading/shading_ShaderParts.cpp | (our name) | likely |
| 7F3D6430 | shading/shading_ShadersIndirect.cpp | sx/shaders/shading_ShadersIndirect.cpp | guess |
| 7F3D70F4 | shading/shading_Shadows.cpp | sx/shadows/shading_Shadows.cpp | guess |
| 7F3D75BC | shading/shading_ShadowsInstance.cpp | sx/shadows/shading_ShadowsInstance.cpp | likely |
| 7F3D849C | shading/shading_Specular.cpp | (our name) | likely |
| 7F3D87A4 | shading/shading_Text.cpp | sx/text/shading_Text.cpp | likely |
| 7F3DAA98 | shading/shading_TextureCache.cpp | sx/textures/shading_TextureCache.cpp | guess |
| 7F3DB6A8 | shading/shading_TexturePriorityList.cpp | sx/textures/shading_TexturePriorityList.cpp | guess |
| 7F3DBBD0 | shading/shading_TextureStreaming.cpp | sx/textures/shading_TextureStreaming.cpp | likely |
| 7F3DCF28 | shading/shading_MaterialTools.cpp | (our name) | likely |
| 7F3DD35C | shading/shading_VolumetricFog.cpp | sx/fog/shading_VolumetricFog.cpp | likely |
| 7F3DF508 | landscape/shading_WaterShaders.cpp | sx/landscape/shading_WaterShaders.cpp | guess |
| 7F3E26A4 | shading/shading_Wireframe.cpp | sx/utilities/shading_Wireframe.cpp | guess |
| 7F3E2BEC | shading/shading_Z.cpp | sx/rendering/shading_Z.cpp | guess |
| 7F3E2DC0 | data/usb_Registry.cpp | usb/usb_Registry.cpp | guess |
| 7F3E3758 | shading/textData.cpp | main/textData.cpp | likely |
| 7F3E448C | data/dataManager.cpp | data/dataManager.cpp | likely |
| 7F3E7BC0 | data/dataManager_Stream.cpp | data/dataManager_Stream.cpp | guess |
| 7F3E8660 | data/dataManager_Textures.cpp | data/dataManager_Textures.cpp | guess |
| 7F3EB0CC | data/dataManager_Bundles.cpp | data/dataManager_Bundles.cpp | likely |
| 7F3EBBD4 | main/memCardHandler.cpp | main/memCardHandler.cpp | sure |
| 7F3ED4C8 | main/messageBox.cpp | (our name) | sure |
| 7F3EF230 | main/licenseScreen.cpp | (our name) | sure |
| 7F3EFCE0 | player/mmlMisc.cpp | player/mmlMisc.cpp | sure |
| 7F3F4D34 | player/tagPoint.cpp | player/tagPoint.cpp | likely |
| 7F3F6014 | camera/camera.cpp | camera/camera.cpp | likely |
| 7F3F7750 | camera/cameraTrack.cpp | camera/cameraTrack.cpp | sure |
| 7F3F94E4 | camera/cameraFollow.cpp | camera/cameraFollow.cpp | sure |
| 7F3FFDCC | camera/cameraBlend.cpp | camera/cameraBlend.cpp | likely |
| 7F401E84 | camera/cameraViewport.cpp | camera/cameraViewport.cpp | guess |
| 7F40413C | camera/cameraManager.cpp | camera/cameraManager.cpp | likely |
| 7F405A50 | camera/cameraZone.cpp | camera/cameraZone.cpp | likely |
| 7F408FC8 | camera/breadcrumbs.cpp | (our name) | likely |
| 7F40A840 | physics/physicsCloth.cpp | physics/physicsCloth.cpp | likely |
| 7F40B8C4 | physics/physicsCollisionCylinder.cpp | physics/physicsCollisionCylinder.cpp | likely |
| 7F40CEE4 | physics/physicsCollisionGame.cpp | physics/physicsCollisionGame.cpp | likely |
| 7F40D47C | physics/physicsCollisionObject.cpp | physics/physicsCollisionObject.cpp | sure |
| 7F40DAA4 | physics/physicsCollisionPlane.cpp | physics/physicsCollisionPlane.cpp | sure |
| 7F40DE80 | physics/physicsCollisionSphere.cpp | physics/physicsCollisionSphere.cpp | likely |
| 7F40EF48 | physics/physicsForce.cpp | physics/physicsForce.cpp | likely |
| 7F40EFF4 | physics/physicsForceATAT.cpp | physics/physicsForceATAT.cpp | likely |
| 7F40F358 | physics/physicsForceDrag.cpp | physics/physicsForceDrag.cpp | likely |
| 7F40F4EC | physics/physicsForceGravity.cpp | physics/physicsForceGravity.cpp | likely |
| 7F40F664 | physics/physicsForceSphere.cpp | (our name) | sure |
| 7F40F8FC | physics/physicsForceSpring.cpp | physics/physicsForceSpring.cpp | sure |
| 7F4103D4 | physics/physicsForceWind.cpp | physics/physicsForceWind.cpp | sure |
| 7F410744 | physics/physicsLargeVector.cpp | physics/physicsLargeVector.cpp | sure |
| 7F410C24 | physics/physicsParticleSystem.cpp | physics/physicsParticleSystem.cpp | likely |
| 7F412434 | physics/physicsSymmetricMatrix.cpp | physics/physicsSymmetricMatrix.cpp | likely |
| 7F412B24 | player/rumble.cpp | (our name) | likely |
| 7F413488 | collision/collisionHandler.cpp | player/collisionHandler.cpp | likely |
| 7F4176C8 | player/playerInput.cpp | player/playerInput.cpp | likely |
| 7F4181E4 | player/playerControllerInfo.cpp | (our name) | sure |
| 7F419C54 | player/playerRumble.cpp | player/playerRumble.cpp | sure |
| 7F41A110 | player/playerConfig.cpp | player/playerConfig.cpp | sure |
| 7F41BBA8 | player/playerForce.cpp | player/playerForce.cpp | sure |
| 7F41D0AC | camera/playerCamera.cpp | player/playerCamera.cpp | sure |
| 7F423CD4 | camera/playerCameraManager.cpp | player/playerCameraManager.cpp | likely |
| 7F42B168 | player/playerCollisionHandler.cpp | player/playerCollisionHandler.cpp | likely |
| 7F42C1C8 | player/playerGunHandler.cpp | player/playerGunHandler.cpp | sure |
| 7F42D0B8 | player/player.cpp | player/player.cpp | sure |
| 7F433404 | player/playerStats.cpp | player/playerStats.cpp | sure |
| 7F434334 | player/playerState.cpp | player/playerState.cpp | sure |
| 7F437AA4 | player/playerChase.cpp | player/playerChase.cpp | sure |
| 7F438250 | player_craft/playerCraft.cpp | player/playerCraft.cpp | sure |
| 7F43ABA0 | player_craft/playerCraftAutopilot.cpp | player/playerCraftAutopilot.cpp | sure |
| 7F43E3DC | player_craft/playerCraftControls.cpp | player/playerCraftControls.cpp | sure |
| 7F440FE4 | player_craft/playerCraftPhysics.cpp | player/playerCraftPhysics.cpp | likely |
| 7F444178 | player_craft/playerCraftSwitch.cpp | player/playerCraftSwitch.cpp | likely |
| 7F445160 | player_craft/playerCraftCockpit.cpp | player/playerCraftCockpit.cpp | sure |
| 7F446A08 | player_craft/playerCraftHealth.cpp | (our name) | sure |
| 7F446F90 | player_craft/playerCraftXWing.cpp | player/playerCraftXWing.cpp | sure |
| 7F448EE8 | player_craft/playerCraftAWing.cpp | player/playerCraftAWing.cpp | sure |
| 7F44BBAC | player_craft/playerCraftBWing.cpp | player/playerCraftBWing.cpp | sure |
| 7F44E964 | player_craft/playerCraftCloudCar.cpp | player/playerCraftCloudCar.cpp | sure |
| 7F45011C | player_craft/playerCraftImperialShuttle.cpp | player/playerCraftImperialShuttle.cpp | sure |
| 7F452560 | player_craft/playerCraftImperialShuttleGun.cpp | player/playerCraftImperialShuttleGun.cpp | sure |
| 7F454BD4 | player_craft/playerCraftImperialTripodGun.cpp | player/playerCraftImperialTripodGun.cpp | sure |
| 7F456BDC | player_craft/playerCraftMilleniumFalcon.cpp | player/playerCraftMilleniumFalcon.cpp | sure |
| 7F45A100 | player_craft/playerCraftMilleniumFalconGun.cpp | player/playerCraftMilleniumFalconGun.cpp | sure |
| 7F45C534 | player_craft/playerCraftMilleniumFalconMiniGun.cpp | player/playerCraftMilleniumFalconMiniGun.cpp | sure |
| 7F45E5C8 | player_craft/playerCraftNSF.cpp | player/playerCraftNSF.cpp | sure |
| 7F45FDCC | player_craft/playerCraftSkyHopper.cpp | player/playerCraftSkyHopper.cpp | sure |
| 7F462574 | player_craft/playerCraftSlave.cpp | player/playerCraftSlave.cpp | sure |
| 7F464EEC | player_craft/playerCraftYWing.cpp | player/playerCraftYWing.cpp | sure |
| 7F466BBC | player_craft/playerCraftTieInterceptor.cpp | player/playerCraftTieInterceptor.cpp | sure |
| 7F46847C | player_craft/playerCraftTieBomber.cpp | player/playerCraftTieBomber.cpp | sure |
| 7F469C98 | player_craft/playerCraftTieHunter.cpp | player/playerCraftTieHunter.cpp | sure |
| 7F46BF44 | player_craft/playerCraftTieFighter.cpp | player/playerCraftTieFighter.cpp | sure |
| 7F46D62C | player_craft/playerCraftTieVader.cpp | player/playerCraftTieVader.cpp | sure |
| 7F46ECE8 | player_craft/playerCraftATATGun.cpp | player/playerCraftATATGun.cpp | sure |
| 7F4716E4 | player_craft/playerCraftATST.cpp | player/playerCraftATST.cpp | sure |
| 7F477460 | player_craft/playerCraftATPT.cpp | player/playerCraftATPT.cpp | sure |
| 7F47CECC | player_craft/playerCraftSnowSpeeder.cpp | player/playerCraftSnowSpeeder.cpp | sure |
| 7F4809F8 | player_craft/playerCraftSpeederBike.cpp | player/playerCraftSpeederBike.cpp | sure |
| 7F487AD0 | player_craft/playerCraftJSF.cpp | player/playerCraftJSF.cpp | sure |
| 7F489868 | player_craft/playerCraftLandSpeeder.cpp | player/playerCraftLandSpeeder.cpp | sure |
| 7F48C018 | player_craft/playerCraftRudi.cpp | player/playerCraftRudi.cpp | sure |
| 7F48E614 | player/playerActor.cpp | player/playerActor.cpp | sure |
| 7F490E64 | player/playerActorControls.cpp | player/playerActorControls.cpp | sure |
| 7F495F88 | player/playerActorPhysics.cpp | player/playerActorPhysics.cpp | sure |
| 7F49B7D8 | player/playerActorTargeting.cpp | player/playerActorTargeting.cpp | sure |
| 7F49CF34 | player/playerActorWeapons.cpp | player/playerActorWeapons.cpp | sure |
| 7F49F64C | player/playerActorDarthVader.cpp | player/playerActorDarthVader.cpp | sure |
| 7F4A124C | player/playerActorLuke.cpp | player/playerActorLuke.cpp | sure |
| 7F4AEB7C | player/playerConfigHan.cpp | (our name) | sure |
| 7F4AF008 | player/playerActorTaunTaun.cpp | player/playerActorTaunTaun.cpp | sure |
| 7F4B126C | player/playerManager.cpp | player/playerManager.cpp | guess |
| 7F4B1FEC | player/playerSpawn.cpp | (our name) | guess |
| 7F4B63C8 | player/playerModelManager.cpp | player/playerModelManager.cpp | likely |
| 7F4B70B4 | player/playerAiming.cpp | player/playerAiming.cpp | likely |
| 7F4B7604 | player/playerRider.cpp | player/playerRider.cpp | likely |
| 7F4BAD64 | ai/ai.cpp | ai/ai.cpp | sure |
| 7F4BDAB0 | ai/aiBot.cpp | ai/bot/aiBot.cpp | sure |
| 7F4C3DBC | ai/aiBotAttack.cpp | ai/bot/aiBotAttack.cpp | likely |
| 7F4C68AC | ai/aiBotEscort.cpp | ai/bot/aiBotEscort.cpp | likely |
| 7F4C6CCC | ai/aiBotGroup.cpp | ai/bot/aiBotGroup.cpp | likely |
| 7F4C8CEC | ai/aiBotGuard.cpp | (our name) | likely |
| 7F4C9390 | ai/aiBotMorale.cpp | ai/bot/aiBotMorale.cpp | likely |
| 7F4C9A64 | ai/aiBotObject.cpp | ai/Bot/aiBotObject.cpp | sure |
| 7F4C9C10 | ai/aiBotTargetting.cpp | ai/bot/aiBotTargetting.cpp | likely |
| 7F4CB488 | ai/aiBotWayPoint.cpp | ai/bot/aiBotWayPoint.cpp | likely |
| 7F4CC0F4 | ai/aiAttackWave.cpp | (our name) | likely |
| 7F4CC4A8 | ai/aiBotWingman.cpp | ai/bot/aiBotWingman.cpp | likely |
| 7F4CD5A4 | ai/aiCollisionsCharacter.cpp | ai/aiCollisionsCharacter.cpp | likely |
| 7F4CE7CC | ai/aiFire.cpp | ai/aiFire.cpp | sure |
| 7F4D09E4 | ai/aiMove.cpp | ai/aiMove.cpp | sure |
| 7F4D19D8 | ai/aiMoveFreeRoaming.cpp | ai/aiMoveFreeRoaming.cpp | sure |
| 7F4D917C | ai/aiMoveFreeRoamingAttack.cpp | ai/aiMoveFreeRoamingAttack.cpp | likely |
| 7F4DAC44 | ai/aiMoveFreeRoamingIdle.cpp | (our name) | likely |
| 7F4DACCC | ai/aiMoveFreeRoamingCharacterWingman.cpp | ai/aiMoveFreeRoamingCharacterWingman.cpp | sure |
| 7F4DAEFC | ai/aiMoveFreeRoamingCollisions.cpp | ai/aiMoveFreeRoamingCollisions.cpp | sure |
| 7F4DE970 | ai/aiMoveFreeRoamingGround.cpp | (our name) | likely |
| 7F4DED18 | ai/aiMoveFreeRoamingRoute.cpp | (our name) | likely |
| 7F4DFAA4 | ai/aiMoveFreeRoamingWingman.cpp | ai/aiMoveFreeRoamingWingman.cpp | sure |
| 7F4E01CC | ai/aiMoveFreeRoamingEndor.cpp | ai/aiMoveFreeRoamingEndor.cpp | sure |
| 7F4E2530 | ai/aiMoveFreeRoamingWayPoint.cpp | ai/aiMoveFreeRoamingWayPoint.cpp | sure |
| 7F4E2AE0 | ai/aiMoveSpline.cpp | ai/aiMoveSpline.cpp | likely |
| 7F4E5130 | ai/aiMain.cpp | ai/aiMain.cpp | likely |
| 7F4E7C64 | ai/aiMath.cpp | ai/aiMath.cpp | sure |
| 7F4E88A4 | ai/aiWayPoint.cpp | ai/aiWayPoint.cpp | sure |
| 7F4E9DF8 | ai/aiTurret.cpp | ai/aiTurret.cpp | likely |
| 7F4EAF84 | scripts/scriptCounters.cpp | (our name) | guess |
| 7F4EB164 | scripts/scriptPlayerStart.cpp | (our name) | guess |
| 7F4EB484 | scripts/scriptPlayerStart2.cpp | (our name) | guess |
| 7F4EB6A4 | scripts/scriptPlayerRestart.cpp | (our name) | guess |
| 7F4EB86C | scripts/scriptPlayerRestartPlaces.cpp | (our name) | guess |
| 7F4EBD18 | scripts/scriptPlayerPlace.cpp | (our name) | guess |
| 7F4EC064 | scripts/scriptPlayerCamera.cpp | (our name) | likely |
| 7F4EC758 | scripts/scriptCraftChange.cpp | (our name) | guess |
| 7F4ECE70 | scripts/scriptCraftConditions.cpp | (our name) | guess |
| 7F4ED084 | scripts/scriptPlayerCraft.cpp | (our name) | guess |
| 7F4ED430 | scripts/scriptPlayerEffects.cpp | (our name) | likely |
| 7F4ED790 | scripts/scriptObjects.cpp | (our name) | guess |
| 7F4F076C | scripts/unnamed_7F4F076C.cpp | (our name) | guess |
| 7F4F1BF4 | scripts/scriptMedals.cpp | (our name) | guess |
| 7F4F8148 | animation/animation.cpp | animation/animation.cpp | guess |
| 7F4FA4D0 | animation/AnimationDataMgr.cpp | animation/AnimationDataMgr.cpp | guess |
| 7F4FA8EC | animation/animationEvents.cpp | (our name) | guess |
| 7F4FAF20 | animation/ast.cpp | animation/ast.cpp | guess |
| 7F4FC05C | animation/astCore.cpp | animation/astCore.cpp | sure |
| 7F4FD3C4 | animation/simpleAnim.cpp | animation/simpleAnim.cpp | sure |
| 7F4FE078 | effects/fx.cpp | effects/fx.cpp | guess |
| 7F4FF940 | effects/fxUtilities.cpp | (our name) | guess |
| 7F4FFCD0 | effects/fxBattleDroid.cpp | effects/fxBattleDroid.cpp | likely |
| 7F501258 | effects/fxBlast.cpp | effects/fxBlast.cpp | likely |
| 7F501914 | effects/fxBlinkyLights.cpp | effects/fxBlinkyLights.cpp | sure |
| 7F503478 | effects/fxBreakingGlass.cpp | effects/fxBreakingGlass.cpp | sure |
| 7F5048F4 | effects/fxPortalHit.cpp | (our name) | likely |
| 7F504B1C | effects/fxConTrails.cpp | effects/fxConTrails.cpp | likely |
| 7F5082D8 | effects/fxCraft.cpp | effects/fxCraft.cpp | sure |
| 7F50AEEC | effects/fxCraftDust.cpp | effects/fxCraftDust.cpp | sure |
| 7F50DA58 | effects/fxCraftDamage.cpp | effects/fxCraftDamage.cpp | sure |
| 7F50DE9C | effects/fxDebris.cpp | effects/fxDebris.cpp | likely |
| 7F514814 | effects/fxDirt.cpp | effects/fxDirt.cpp | likely |
| 7F517068 | effects/fxDistort.cpp | effects/fxDistort.cpp | likely |
| 7F5178C0 | effects/fxElectricStuff.cpp | effects/fxElectricStuff.cpp | likely |
| 7F519FAC | effects/fxEventsData.cpp | (our name) | sure |
| 7F5645E4 | effects/fxEvents.cpp | effects/fxEvents.cpp | sure |
| 7F565620 | effects/fxExplosion.cpp | effects/fxExplosion.cpp | sure |
| 7F56EB24 | effects/fxExploStreaks.cpp | effects/fxExploStreaks.cpp | sure |
| 7F56FCD0 | effects/fxFlares.cpp | effects/fxFlares.cpp | likely |
| 7F570B44 | effects/fxFootprints.cpp | effects/fxFootprints.cpp | sure |
| 7F571588 | effects/fxGrass.cpp | effects/fxGrass.cpp | sure |
| 7F574710 | effects/fxIonSparks.cpp | effects/fxIonSparks.cpp | sure |
| 7F575DDC | effects/fxL3D.cpp | effects/fxL3D.cpp | sure |
| 7F5786B8 | effects/fxLeavesAndTrees.cpp | effects/fxLeavesAndTrees.cpp | likely |
| 7F579B70 | effects/fxLights.cpp | effects/fxLights.cpp | likely |
| 7F57A59C | effects/fxMarks.cpp | effects/fxMarks.cpp | likely |
| 7F57B4E8 | effects/fxMissiles.cpp | effects/fxMissiles.cpp | sure |
| 7F57D758 | effects/fxPlumeExplo.cpp | effects/fxPlumeExplo.cpp | sure |
| 7F57E0E0 | effects/fxRain.cpp | effects/fxRain.cpp | sure |
| 7F57E22C | effects/fxRain2.cpp | effects/fxRain2.cpp | likely |
| 7F57F058 | effects/fxShockwave.cpp | effects/fxShockwave.cpp | likely |
| 7F581244 | effects/fxSmoke.cpp | effects/fxSmoke.cpp | sure |
| 7F587AF0 | effects/fxSpaceStuff.cpp | effects/fxSpaceStuff.cpp | sure |
| 7F588A2C | effects/fxSparks.cpp | effects/fxSparks.cpp | sure |
| 7F58B91C | effects/fxSun.cpp | effects/fxSun.cpp | sure |
| 7F58BD50 | effects/fxTwister.cpp | (our name) | sure |
| 7F58E30C | effects/fxWater.cpp | effects/fxWater.cpp | sure |
| 7F592D3C | effects/fxWaterfallSpray.cpp | effects/fxWaterfallSpray.cpp | sure |
| 7F594A2C | effects/fxWaterWake.cpp | effects/fxWaterWake.cpp | sure |
| 7F5962D8 | effects/fxWorld.cpp | effects/fxWorld.cpp | sure |
| 7F598CE8 | particles/PDLDomains.cpp | pdlsys/PDLDomains.cpp | sure |
| 7F5998C4 | particles/PDLManager.cpp | pdlsys/PDLManager.cpp | sure |
| 7F59AB40 | particles/PDLSystem.cpp | pdlsys/PDLSystem.cpp | likely |
| 7F59D994 | hud/hudMain.cpp | (our name) | likely |
| 7F59DEC0 | hud/uiGameMain.cpp | ui/uiGameMain.cpp | likely |
| 7F59EBF8 | hud/uiGameBlooming.cpp | ui/uiGameBlooming.cpp | likely |
| 7F59F484 | hud/uiGameRadar.cpp | ui/uiGameRadar.cpp | sure |
| 7F5A4468 | hud/uiGameContext.cpp | ui/uiGameContext.cpp | sure |
| 7F5AA898 | hud/uiGameSecondary.cpp | ui/uiGameSecondary.cpp | sure |
| 7F5AC6AC | hud/uiGameCounters.cpp | (our name) | sure |
| 7F5ADA7C | hud/uiGameHealth.cpp | (our name) | sure |
| 7F5AFB80 | hud/uiGameTargetingComputer.cpp | ui/uiGameTargetingComputer.cpp | sure |
| 7F5B2D90 | hud/uiGameTargeting.cpp | ui/uiGameTargeting.cpp | sure |
| 7F5B65BC | hud/uiGameCommCross.cpp | ui/uiGameCommCross.cpp | sure |
| 7F5BA520 | hud/uiGamePause.cpp | ui/uiGamePause.cpp | sure |
| 7F5BEF00 | hud/uiSubtitles.cpp | ui/uiSubtitles.cpp | sure |
| 7F5BFD48 | audio/events_services.cpp | events/events_services.cpp | likely |
| 7F5C08C0 | audio/eventManager.cpp | (our name) | likely |
| 7F5C0EFC | audio/audio.cpp | audio/audio.cpp | sure |
| 7F5C2640 | audio/audioServices.cpp | audio/audioServices.cpp | likely |
| 7F5C2ED0 | audio/audioSongs.cpp | (our name) | likely |
| 7F5C320C | audio/audioLevel.cpp | (our name) | sure |
| 7F5C32A8 | audio/audioGroupStack.cpp | audio/audioGroupStack.cpp | guess |
| 7F5C39E0 | audio/audioSDM.cpp | audio/audioSDM.cpp | guess |
| 7F5C45C8 | audio/audioSongData.cpp | audio/audioSongData.cpp | likely |
| 7F5C4A98 | audio/audioAtmos.cpp | (our name) | sure |
| 7F5C526C | audio/audioEmitters.cpp | (our name) | likely |
| 7F5C5B70 | audio/audioListener.cpp | audio/audioListener.cpp | likely |
| 7F5C5F58 | audio/audioPortals.cpp | audio/audioPortals.cpp | likely |
| 7F5C77EC | audio/audioPause.cpp | (our name) | sure |
| 7F5C965C | audio/audioSimple.cpp | audio/audioSimple.cpp | guess |
| 7F5C98F4 | audio/audio_Music.cpp | audio/audio_Music.cpp | guess |
| 7F5CB0D8 | audio/audioEvents.cpp | audio/audioEvents.cpp | sure |
| 7F5CCE40 | audio/audioGallery.cpp | (our name) | sure |
| 7F5CD308 | menus/frontendObject.cpp | frontend/frontendObject.cpp | likely |
| 7F5CEB00 | menus/frontendCore_Data.cpp | frontend/frontendCore_Data.cpp | likely |
| 7F5CEE24 | menus/frontendCore_OrthoStateManager.cpp | frontend/frontendCore_OrthoStateManager.cpp | sure |
| 7F5E629C | menus/frontendCore_CoopStateManager.cpp | (our name) | sure |
| 7F5E6588 | menus/frontendCore_CampainStateManager.cpp | (our name) | sure |
| 7F5E6864 | menus/frontendCore_CreditsStateManager.cpp | (our name) | sure |
| 7F5E6A7C | menus/frontendCore_IntroStateManager.cpp | (our name) | likely |
| 7F5E6C84 | menus/frontendKnickKnacks.cpp | frontend/frontendKnickKnacks.cpp | likely |
| 7F5EB718 | menus/frontendWipe.cpp | frontend/frontendWipe.cpp | likely |
| 7F5EC190 | menus/frontend_LevelSelect.cpp | frontend/frontend_LevelSelect.cpp | likely |
| 7F5EFC8C | menus/frontend_LevelSelect_Projector.cpp | frontend/frontend_LevelSelect_Projector.cpp | likely |
| 7F5F2954 | menus/frontend_LevelSelect_Pilots.cpp | frontend/frontend_LevelSelect_Pilots.cpp | sure |
| 7F5F2CB0 | menus/frontend_LevelSelect_Crafts.cpp | frontend/frontend_LevelSelect_Crafts.cpp | sure |
| 7F5F3A80 | menus/frontend_LevelSelect_Text.cpp | frontend/frontend_LevelSelect_Text.cpp | sure |
| 7F5F5610 | menus/frontend_LevelSelect_Anims.cpp | frontend/frontend_LevelSelect_Anims.cpp | likely |
| 7F5F644C | movie/VIDAsyncDvdStream.cpp | movie/VIDAsyncDvdStream.cpp | likely |
| 7F5F7274 | movie/VIDAsyncDvdStreamDivX.cpp | movie/VIDAsyncDvdStreamDivX.cpp | likely |
| 7F5F7F68 | movie/VIDAsyncDvdStreamTHP.cpp | movie/VIDAsyncDvdStreamTHP.cpp | guess |
| 7F5F8B44 | movie/VIDPlayer.cpp | movie/VIDPlayer.cpp | guess |
| 7F5F92C4 | movie/VIDManager.cpp | (our name) | likely |
| 7F5F9CA4 | movie/VIDAudio.cpp | movie/VIDAudio.cpp | likely |
| 7F5FA770 | arcade/legacy_STUBS.cpp | legacy/legacy_STUBS.cpp | likely |
| 7F5FC524 | arcade/legacyVideo.cpp | (our name) | likely |
| 7F5FD5E8 | arcade/legacyAudio.cpp | (our name) | sure |
| 80004000 | main/mainBoot.cpp | main/mainBoot.cpp | likely |
| 800040BC | system/gsysMalloc.cpp | gsys/gsysMalloc.cpp | sure |
| 80005FBC | system/heaps.cpp | (our name) | sure |
| 8000634C | system/gsysVM.cpp | gsys/gsysVM.cpp | sure |
| 80008904 | system/consoleReset.cpp | (our name) | likely |
| 80008D1C | graphics/gx_BreakpointQueue.cpp | cgx/gx_BreakpointQueue.cpp | sure |
| 80009070 | graphics/gx_FrameQueue.cpp | cgx/gx_Buffering.cpp | sure |
| 8000A2D4 | graphics/gx_FlipperMemory.cpp | cgx/gx_FlipperMemory.cpp | sure |
| 8000ABB4 | graphics/gx_FrameBufferVisibility.cpp | cgx/gx_FrameBufferVisibility.cpp | sure |
| 8000B160 | graphics/gx_DepthPicture.cpp | (our name) | sure |
| 8000B4A4 | audio/audio_Stream.cpp | audio/audio_Stream.cpp | sure |
| 8000D85C | audio/audioVoice.cpp | audio/audioVoice.cpp | sure |
| 80010020 | audio/audio_VSmp.cpp | audio/audio_VSmp.cpp | sure |
| 800139BC | animation/olema_Anim.cpp | olema/olema_Anim.cpp | sure |
| 800147E0 | animation/olema_Anim_IK.cpp | olema/olema_Anim_IK.cpp | sure |
| 8001575C | main/programSettings.cpp | (our name) | likely |
| 80038934 | data/dataManager_Boot.cpp | data/dataManager_Boot.cpp | likely |
