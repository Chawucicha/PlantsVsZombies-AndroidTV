/*
 * Copyright (C) 2023-2026  PvZ TV Touch Team
 *
 * This file is part of PlantsVsZombies-AndroidTV.
 *
 * PlantsVsZombies-AndroidTV is free software: you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or (at your
 * option) any later version.
 *
 * PlantsVsZombies-AndroidTV is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General
 * Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * PlantsVsZombies-AndroidTV.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "PvZ/Lawn/System/ReanimationLawn.h"
#include "Homura/Logger.h"
#include "PvZ/GlobalVariable.h"
#include "PvZ/Lawn/Board/Plant.h"
#include "PvZ/Lawn/Board/Zombie.h"
#include "PvZ/Lawn/LawnApp.h"
#include "PvZ/SexyAppFramework/Graphics/Graphics.h"
#include "PvZ/SexyAppFramework/Graphics/MemoryImage.h"
#include "PvZ/TodLib/Common/TodCommon.h"
#include "PvZ/TodLib/Effect/Attachment.h"
#include "PvZ/TodLib/Effect/Reanimator.h"

#include <cstdio>

using namespace Sexy;

void ReanimatorCache::LoadCachedImages() {
    // 此时尚未加载AddonImages！不可在此处替换贴图们
    old_ReanimatorCache_LoadCachedImages(this);
}

void ReanimatorCache::UpdateReanimationForVariation(Reanimation *theReanim, DrawVariation theDrawVariation) {
    // 修复商店花盆不显示、修复花园花盆不显示、修复花园手套和推车预览不显示。原理就是Reanimation::Update。
    old_ReanimatorCache_UpdateReanimationForVariation(this, theReanim, theDrawVariation);
    // Reanimation_SetAnimRate(theReanim, 0.0f);
    theReanim->Update();
    // Reanimation_SetAnimRate(theReanim, tmp);
}

void ReanimatorCache::GetPlantImageSize(SeedType theSeedType, int &theOffsetX, int &theOffsetY, int &theWidth, int &theHeight) {
    theOffsetX = -20;
    theOffsetY = -20;
    theWidth = 120;
    theHeight = 120;

    if (theSeedType == SeedType::SEED_TALLNUT) {
        theOffsetY = -40;
        theHeight += 40;
    } else if (theSeedType == SeedType::SEED_MELONPULT || theSeedType == SeedType::SEED_WINTERMELON) {
        theOffsetX = -40;
        theWidth += 40;
    } else if (theSeedType == SeedType::SEED_COBCANNON || theSeedType == SeedType::SEED_COB_NEW) {
        theWidth += 80;
    }
}

void ReanimatorCache::ReanimatorCacheInitialize() {
    mApp = reinterpret_cast<LawnApp *>(Sexy::gSexyAppBase);
    for (int i = 0; i < SeedType::NUM_SEED_TYPES; i++)
        mPlantImages[i] = nullptr;
    for (int i = 0; i < LawnMowerType::NUM_MOWER_TYPES; i++)
        mLawnMowers[i] = nullptr;
    for (int i = 0; i < ZombieType::NUM_ZOMBIE_TYPES; i++)
        mZombieImages[i] = nullptr;

    for (int i = 0; i < EXTENDED_NUM_SEED_TYPES + 9; i++)
        msExtendedPlantImages[i] = nullptr;
    for (int i = 0; i < EXTENDED_NUM_ZOMBIE_TYPES - NUM_CACHED_ZOMBIE_TYPES + 8; i++)
        msExtendedZombieImages[i] = nullptr;
}

void ReanimatorCache::ReanimatorCacheDispose() {
    for (int i = 0; i < SeedType::NUM_SEED_TYPES; i++)
        delete mPlantImages[i];
    while (mImageVariationList.mSize > 0) {
        ReanimCacheImageVariation aImageVariation = mImageVariationList.RemoveHead();
        delete aImageVariation.mImage;
    }
    for (int i = 0; i < LawnMowerType::NUM_MOWER_TYPES; i++)
        delete mLawnMowers[i];
    for (int i = 0; i < ZombieType::NUM_ZOMBIE_TYPES; i++)
        delete mZombieImages[i];

    for (int i = 0; i < EXTENDED_NUM_SEED_TYPES + 9; i++)
        delete msExtendedPlantImages[i];
    for (int i = 0; i < EXTENDED_NUM_ZOMBIE_TYPES - NUM_CACHED_ZOMBIE_TYPES + 8; i++)
        delete msExtendedZombieImages[i];
}

void ReanimatorCache::DrawCachedPlant(Graphics *g, float thePosX, float thePosY, SeedType theSeedType, DrawVariation theDrawVariation) {
    if (theSeedType == SEED_NONE || theSeedType > NUM_SEED_TYPES)
        return;

    if (theDrawVariation == DrawVariation::VARIATION_IMITATER_LESS || theDrawVariation == DrawVariation::VARIATION_IMITATER || theDrawVariation == DrawVariation::VARIATION_NORMAL) {
        Image *aPlantImage = mPlantImages[theSeedType];
        if (aPlantImage == nullptr) {
            // [MOD] 紫卡（40..48）在 VS 选卡里没有预缓存，回退到原版实现让它现场生成
            if (theSeedType >= SeedType::SEED_MELONPULT + 1 && theSeedType < SeedType::NUM_SEED_TYPES) {
                old_ReanimatorCache_DrawCachedPlant(this, g, thePosX, thePosY, theSeedType, theDrawVariation);
            }
            return;
        }
        if (theDrawVariation == DrawVariation::VARIATION_IMITATER) {
            aPlantImage = FilterEffectGetImage(aPlantImage, FilterEffect::FILTEREFFECT_WASHED_OUT);
        } else if (theDrawVariation == DrawVariation::VARIATION_IMITATER_LESS) {
            aPlantImage = FilterEffectGetImage(aPlantImage, FilterEffect::FILTEREFFECT_LESS_WASHED_OUT);
        }
        int a = 0, b = 0, c = 0, d = 0;
        GetPlantImageSize(theSeedType, a, b, c, d);
        float xScaled = g->mScaleX;
        float yScaled = g->mScaleY;
        // 修复关闭3D加速后SeedPacket上不显示植物
        // if (Sexy_SexyAppBase_Is3DAccelerated(a1->mApp)) {
        TodDrawImageScaledF(g, aPlantImage, thePosX + xScaled * a, thePosY + yScaled * b, xScaled, yScaled);
        // } else {
        // if (xScaled == 1.0 && yScaled == 1.0) {
        // DrawImage(g, aPlantImage, thePosX + a, thePosY + b);
        // return;
        // }
        // }
    } else {
        old_ReanimatorCache_DrawCachedPlant(this, g, thePosX, thePosY, theSeedType, theDrawVariation);
    }
}

void ReanimatorCache::DrawCachedExtendedPlant(Graphics *g, float thePosX, float thePosY, SeedType theSeedType, DrawVariation theDrawVariation) {
    const bool aIsPurple = (theSeedType >= SeedType::SEED_MELONPULT + 1 && theSeedType < SeedType::NUM_SEED_TYPES);
    if (!aIsPurple && (theSeedType < SEED_ICEBERG_LETTUCE || theSeedType >= EXTENDED_NUM_SEEDS_IN_CHOOSER)) {
        return;
    }
    const int aCacheIndex = aIsPurple ? (EXTENDED_NUM_SEED_TYPES + (int(theSeedType) - (int(SeedType::SEED_MELONPULT) + 1)))
                                      : (int(theSeedType) - int(SEED_ICEBERG_LETTUCE));

    MemoryImage *aImage = nullptr;
    if (theDrawVariation != DrawVariation::VARIATION_NORMAL) {
        //        for (TodListNode<ReanimCacheImageVariation> *aNode = mImageVariationList.mHead; aNode != nullptr; aNode = aNode->mNext) {
        //            ReanimCacheImageVariation &aImageVariation = aNode->mValue;
        //            if (aImageVariation.mSeedType == theSeedType && aImageVariation.mDrawVariation == theDrawVariation) {
        //                aImage = aImageVariation.mImage;
        //                break;
        //            }
        //        }

        if (aImage == nullptr) {
            return;
            //            aImage = MakeCachedPlantFrame(theSeedType, theDrawVariation);
            //            ReanimCacheImageVariation aNewImageVariation;
            //            aNewImageVariation.mSeedType = theSeedType;
            //            aNewImageVariation.mDrawVariation = theDrawVariation;
            //            aNewImageVariation.mImage = aImage;
            //            mImageVariationList.AddHead(aNewImageVariation);
        }
    } else {
        aImage = msExtendedPlantImages[aCacheIndex];
        if (aImage == nullptr) {
            //            aImage = MakeCachedPlantFrame(theSeedType, DrawVariation::VARIATION_NORMAL);
            int aOffsetX, aOffsetY, aWidth, aHeight;
            GetPlantImageSize(theSeedType, aOffsetX, aOffsetY, aWidth, aHeight);
            MemoryImage *aMemoryImage = MakeBlankCanvasImage(aWidth, aHeight);
            Graphics aMemoryGraphics(aMemoryImage);
            aMemoryGraphics.SetLinearBlend(true);

            PlantDefinition &aPlantDef = GetPlantDefinition(theSeedType);
            if (theSeedType == SeedType::SEED_GATLING_NEW) {
                old_ReanimatorCache_DrawCachedPlant(this, &aMemoryGraphics, (float)(-aOffsetX), (float)(-aOffsetY), SeedType::SEED_GATLINGPEA, theDrawVariation);
            } else if (theSeedType == SeedType::SEED_TWIN_NEW) {
                old_ReanimatorCache_DrawCachedPlant(this, &aMemoryGraphics, (float)(-aOffsetX), (float)(-aOffsetY), SeedType::SEED_TWINSUNFLOWER, theDrawVariation);
            } else if (theSeedType == SeedType::SEED_COB_NEW) {
                const float aOldSX = aMemoryGraphics.mScaleX;
                const float aOldSY = aMemoryGraphics.mScaleY;
                aMemoryGraphics.mClipRect = Rect(0, 0, aWidth, aHeight);
                aMemoryGraphics.mScaleX = 0.5f;
                aMemoryGraphics.mScaleY = 0.5f;
                old_ReanimatorCache_DrawCachedPlant(this, &aMemoryGraphics, (float)(-aOffsetX), (float)(-aOffsetY) + 22.0f, SeedType::SEED_COBCANNON, theDrawVariation);
                aMemoryGraphics.mScaleX = aOldSX;
                aMemoryGraphics.mScaleY = aOldSY;
            } else if (theSeedType == SeedType::SEED_WINTER_NEW) {
                const float aOldSX = aMemoryGraphics.mScaleX;
                const float aOldSY = aMemoryGraphics.mScaleY;
                aMemoryGraphics.mClipRect = Rect(0, 0, aWidth, aHeight);
                aMemoryGraphics.mScaleX = 0.8f;
                aMemoryGraphics.mScaleY = 0.8f;
                old_ReanimatorCache_DrawCachedPlant(this, &aMemoryGraphics, (float)(-aOffsetX) + aWidth * 0.1f, (float)(-aOffsetY) + aHeight * 0.1f, SeedType::SEED_WINTERMELON, theDrawVariation);
                aMemoryGraphics.mScaleX = aOldSX;
                aMemoryGraphics.mScaleY = aOldSY;
            } else {
                DrawReanimatorFrame(&aMemoryGraphics, -aOffsetX, -aOffsetY, aPlantDef.mReanimationType, "anim_idle", theDrawVariation);
            }
            aImage = aMemoryImage;
            msExtendedPlantImages[aCacheIndex] = aImage;
        }
    }

    int aOffsetX, aOffsetY, aWidth, aHeight;
    GetPlantImageSize(theSeedType, aOffsetX, aOffsetY, aWidth, aHeight);
    if (!mApp->Is3DAccelerated() && g->mScaleX == 1.0f && g->mScaleY == 1.0f)
        g->DrawImage(aImage, thePosX + aOffsetX, thePosY + aOffsetY);
    else
        TodDrawImageScaledF(g, aImage, thePosX + (aOffsetX * g->mScaleX), thePosY + (aOffsetY * g->mScaleY), g->mScaleX, g->mScaleY);
}

void ReanimatorCache::DrawCachedZombie(Graphics *g, float thePosX, float thePosY, ZombieType theZombieType) {
    if (mZombieImages[theZombieType])
        TodDrawImageScaledF(g, mZombieImages[theZombieType], thePosX, thePosY, g->mScaleX, g->mScaleY);
}

void ReanimatorCache::DrawCachedRedEyeCard(Sexy::Graphics *g, float thePosX, float thePosY) {
    // 红眼巨人卡的独立卡面（不写进 mZombieImages，避免影响其它地方）
    static Sexy::MemoryImage *sRedEyeImage = nullptr;
    if (sRedEyeImage == nullptr) {
        sRedEyeImage = MakeCachedZombieFrame(ZombieType::ZOMBIE_REDEYE_GARGANTUAR);
    }
    if (sRedEyeImage == nullptr) {
        return;
    }
    const float aSX = g->mScaleX;
    const float aSY = g->mScaleY;
    g->mScaleX = aSX * 0.45f;
    g->mScaleY = aSY * 0.45f;
    TodDrawImageScaledF(g, sRedEyeImage, thePosX, thePosY - 6.0f, g->mScaleX, g->mScaleY);
    g->mScaleX = aSX;
    g->mScaleY = aSY;
}

void ReanimatorCache::DrawCachedZombieEnsure(Sexy::Graphics *g, float thePosX, float thePosY, ZombieType theZombieType) {
    // 卡面专用：私有缓存，绝不写共享的 mZombieImages
    static Sexy::MemoryImage *sCardImages[8] = {};
    int aSlot = (int)theZombieType % 8;
    if (sCardImages[aSlot] == nullptr) {
        sCardImages[aSlot] = MakeCachedZombieFrame(theZombieType);
    }
    if (sCardImages[aSlot] != nullptr) {
        TodDrawImageScaledF(g, sCardImages[aSlot], thePosX, thePosY, g->mScaleX, g->mScaleY);
    }
}

void ReanimatorCache::DrawRedEyeCardArt(Sexy::Graphics *g, float thePosX, float thePosY) {
    // 红眼卡的专属卡面：私有缓存，不碰 mZombieImages / 扩展缓存
    static Sexy::MemoryImage *sImage = nullptr;
    if (sImage == nullptr) {
        sImage = MakeCachedZombieFrame(ZombieType::ZOMBIE_REDEYE_GARGANTUAR);
    }
    if (sImage != nullptr) {
        const float aSX = g->mScaleX;
        const float aSY = g->mScaleY;
        g->mScaleX = aSX * 0.5f;
        g->mScaleY = aSY * 0.5f;
        TodDrawImageScaledF(g, sImage, thePosX, thePosY - 6.0f, g->mScaleX, g->mScaleY);
        g->mScaleX = aSX;
        g->mScaleY = aSY;
    }
}

void ReanimatorCache::DrawGarg2CardArt(Sexy::Graphics *g, float thePosX, float thePosY) {
    static Sexy::MemoryImage *sBody = nullptr;
    if (sBody == nullptr) {
        sBody = MakeCachedZombieFrame(ZombieType::ZOMBIE_GARGANTUAR);
    }
    if (sBody != nullptr) {
        const float aSX = g->mScaleX;
        const float aSY = g->mScaleY;
        g->mScaleX = aSX * 0.5f;
        g->mScaleY = aSY * 0.5f;
        TodDrawImageScaledF(g, sBody, thePosX, thePosY - 8.0f, g->mScaleX, g->mScaleY);
        g->mScaleX = aSX;
        g->mScaleY = aSY;
    }
}
void ReanimatorCache::DrawBoss3CardArt(Sexy::Graphics *g, float thePosX, float thePosY) {
    static Sexy::MemoryImage *sImage = nullptr;
    if (sImage == nullptr) {
        sImage = MakeCachedZombieFrame(ZombieType::ZOMBIE_BOSS);
    }
    if (sImage != nullptr) {
        const float aSX = g->mScaleX;
        const float aSY = g->mScaleY;
        g->mScaleX = aSX * 0.13f;
        g->mScaleY = aSY * 0.13f;
        TodDrawImageScaledF(g, sImage, thePosX, thePosY, g->mScaleX, g->mScaleY);
        g->mScaleX = aSX;
        g->mScaleY = aSY;
    }
}

void ReanimatorCache::DrawAirCardArt(Sexy::Graphics *g, float thePosX, float thePosY) {
    static Sexy::MemoryImage *sImage = nullptr;
    if (sImage == nullptr) {
        sImage = MakeCachedZombieFrame(ZombieType::ZOMBIE_NORMAL);
    }
    if (sImage != nullptr) {
        const float aSX = g->mScaleX;
        const float aSY = g->mScaleY;
        g->mScaleX = aSX * 0.8f;
        g->mScaleY = aSY * 0.8f;
        TodDrawImageScaledF(g, sImage, thePosX, thePosY, g->mScaleX, g->mScaleY);
        g->mScaleX = aSX;
        g->mScaleY = aSY;
    }
}

void ReanimatorCache::DrawDancerCardArt(Sexy::Graphics *g, float thePosX, float thePosY) {
    static Sexy::MemoryImage *sImage = nullptr;
    if (sImage == nullptr) {
        sImage = MakeCachedZombieFrame(ZombieType::ZOMBIE_BACKUP_DANCER);
    }
    if (sImage != nullptr) {
        const float aSX = g->mScaleX;
        const float aSY = g->mScaleY;
        g->mScaleX = aSX * 0.7f;
        g->mScaleY = aSY * 0.7f;
        TodDrawImageScaledF(g, sImage, thePosX - 9.0f, thePosY - 11.0f, g->mScaleX, g->mScaleY);
        g->mScaleX = aSX;
        g->mScaleY = aSY;
    }
}

void ReanimatorCache::DrawCachedBossZombie(Sexy::Graphics *g, float thePosX, float thePosY) {
    static Sexy::MemoryImage *sBossImage = nullptr;
    if (sBossImage == nullptr) {
        sBossImage = MakeCachedZombieFrame(ZombieType::ZOMBIE_BOSS);
    }
    if (sBossImage == nullptr) {
        return;
    }
    g->PushState();
    g->SetColorizeImages(false);
    g->SetColor(Color(255, 255, 255, 255));
    // 先把 640 图里的驾驶舱区域缩绘成一张 88x108 的卡面专用图（一次性），再按 44x54 画进卡槽
    static Sexy::MemoryImage *sCardImage = nullptr;
    if (sCardImage == nullptr) {
        sCardImage = MakeBlankCanvasImage(88, 108);
        Sexy::Graphics aCardGraphics(sCardImage);
        aCardGraphics.SetLinearBlend(true);
        TodDrawImageScaledF(&aCardGraphics, sBossImage, -11.0f, -16.5f, 0.275f, 0.275f);
    }
    TodDrawImageScaledF(g, sCardImage, thePosX + 3.0f, thePosY + 2.0f, 0.5f, 0.5f);
    g->PopState();
}

void ReanimatorCache::DrawCachedExtendedZombie(Sexy::Graphics *g, float thePosX, float thePosY, ZombieType theZombieType) {
    int aExtendedIndex = theZombieType - NUM_CACHED_ZOMBIE_TYPES;
    if (msExtendedZombieImages[aExtendedIndex] == nullptr)
        msExtendedZombieImages[aExtendedIndex] = MakeCachedZombieFrame(theZombieType);
    TodDrawImageScaledF(g, msExtendedZombieImages[aExtendedIndex], thePosX, thePosY, g->mScaleX, g->mScaleY);
}

MemoryImage *ReanimatorCache::MakeBlankMemoryImage(int theWidth, int theHeight) {
    MemoryImage *aImage = new MemoryImage();

    int aBitsCount = theWidth * theHeight;
    aImage->mBits = new unsigned long[aBitsCount + 1];
    aImage->mWidth = theWidth;
    aImage->mHeight = theHeight;
    aImage->mHasTrans = true;
    aImage->mHasAlpha = true;
    memset(aImage->mBits, 0, aBitsCount * 4);
    aImage->mBits[aBitsCount] = Sexy::MEMORYCHECK_ID;
    return aImage;
}

Sexy::MemoryImage *ReanimatorCache::MakeCachedZombieFrame(ZombieType theZombieType) {
    int maxWidth = 256;
    int maxHeight = 256;

    if (theZombieType == ZombieType::ZOMBIE_ZAMBONI) {
        maxWidth = 512;
    }
    if (theZombieType == ZombieType::ZOMBIE_BOSS) {
        maxWidth = 640;
        maxHeight = 640;
    }

    MemoryImage *aMemoryImage = MakeBlankCanvasImage(maxWidth, maxHeight);
    Graphics aMemoryGraphics(aMemoryImage);
    aMemoryGraphics.SetLinearBlend(true);

    ZombieType aUseZombieType = theZombieType;
    if (theZombieType == ZombieType::ZOMBIE_CACHED_POLEVAULTER_WITH_POLE) {
        aUseZombieType = ZombieType::ZOMBIE_POLEVAULTER;
    }
    ZombieDefinition &aZombieDef = GetZombieDefinition(aUseZombieType);

    float aPosX = 40.0f, aPosY = 40.0f;

    if (theZombieType >= ZombieType::NUM_CACHED_ZOMBIE_TYPES && theZombieType < EXTENDED_NUM_ZOMBIE_TYPES) {
        int aExtendedIndex = theZombieType - NUM_CACHED_ZOMBIE_TYPES;
        if (theZombieType == ZombieType::ZOMBIE_GIGA_POLEVAULTER) {
            Reanimation aReanim;
            aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
            aReanim.PlayReanim("anim_walk", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
            aReanim.AssignRenderGroupToPrefix("anim_pole1", RENDER_GROUP_HIDDEN);
            aReanim.AssignRenderGroupToPrefix("anim_pole2", RENDER_GROUP_HIDDEN);
            aReanim.AssignRenderGroupToPrefix("anim_pole3", RENDER_GROUP_HIDDEN);
            aReanim.Update();
            aReanim.Draw(&aMemoryGraphics);
        } else if (theZombieType == ZombieType::ZOMBIE_DOGWALKER) {
            Reanimation aReanim;
            aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
            aReanim.PlayReanim("anim_idle", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
            aReanim.AssignRenderGroupToTrack("Zombie_dogwalker_rope2_2", RENDER_GROUP_HIDDEN);
            aReanim.Update();
            aReanim.Draw(&aMemoryGraphics);
            Reanimation aDogeReanim;
            aDogeReanim.ReanimationInitializeType(aPosX - 40, aPosY, ReanimationType::REANIM_DOG);
            aDogeReanim.PlayReanim("anim_idle", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
            aDogeReanim.Update();
            aDogeReanim.Draw(&aMemoryGraphics);
        } else {
            if (Zombie::IsGargantuar(theZombieType)) {
                aPosY = 60.0f;
            }
            Reanimation aReanim;
            aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
            if (theZombieType == ZombieType::ZOMBIE_SKELETON) {
                aReanim.AssignRenderGroupToPrefix("anim_cone", RENDER_GROUP_HIDDEN);
            }
            aReanim.PlayReanim("anim_idle", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
            aReanim.Update();
            aReanim.Draw(&aMemoryGraphics);
        }
        msExtendedZombieImages[aExtendedIndex] = aMemoryImage;
        return aMemoryImage;
    }

    if (theZombieType == ZombieType::ZOMBIE_PEA_HEAD || theZombieType == ZombieType::ZOMBIE_GATLING_HEAD || theZombieType == ZombieType::ZOMBIE_SQUASH_HEAD) { // 为植物僵尸增加SeedPacket图标
        Reanimation aReanim;
        aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
        aReanim.mIsAttachment = true;
        aReanim.SetFramesForLayer("anim_idle");
        Zombie::SetupReanimLayers(&aReanim, aUseZombieType);
        aReanim.AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        aReanim.AssignRenderGroupToPrefix("anim_head2", RENDER_GROUP_HIDDEN);

        ReanimatorTrackInstance *aTrackInstance = aReanim.GetTrackInstanceByName("anim_head1");
        aTrackInstance->mImageOverride = IMAGE_BLANK;

        ReanimationType aHeadType;

        if (theZombieType == ZombieType::ZOMBIE_PEA_HEAD)
            aHeadType = ReanimationType::REANIM_PEASHOOTER;
        else if (theZombieType == ZombieType::ZOMBIE_GATLING_HEAD)
            aHeadType = ReanimationType::REANIM_GATLINGPEA;
        else // if (theZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)
            aHeadType = ReanimationType::REANIM_SQUASH;

        Reanimation *aHeadReanim = mApp->AddReanimation(0, 0, 0, aHeadType);
        if (theZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)
            aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
        else
            aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);

        AttachEffect *aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
        aReanim.mFrameBasePose = 0;

        if (theZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)
            TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 55.0f, -15.0f, 0.2f, -0.75f, 0.75f);
        else
            TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 65.0f, -5.0f, 0.2f, -1.0f, 1.0f);

        SexyTransform2D aOverlayMatrix;
        aReanim.GetAttachmentOverlayMatrix(aReanim.FindTrackIndex("anim_head1"), aOverlayMatrix);
        AttachmentUpdateAndSetMatrix(aTrackInstance->mAttachmentID, aOverlayMatrix);

        aReanim.Update();
        aReanim.Draw(&aMemoryGraphics);
        mZombieImages[theZombieType] = aMemoryImage;
    } else if (theZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD || theZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD || theZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD) {
        Reanimation aReanim;
        aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
        aReanim.mIsAttachment = true;
        aReanim.SetFramesForLayer("anim_idle");
        Zombie::SetupReanimLayers(&aReanim, aUseZombieType);
        aReanim.AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
        aReanim.AssignRenderGroupToPrefix("anim_head", RENDER_GROUP_HIDDEN);
        aReanim.AssignRenderGroupToPrefix("anim_head2", RENDER_GROUP_HIDDEN);
        aReanim.AssignRenderGroupToPrefix("Zombie_tie", RENDER_GROUP_HIDDEN);

        ReanimationType aHeadType;

        if (theZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD)
            aHeadType = ReanimationType::REANIM_WALLNUT;
        else if (theZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD)
            aHeadType = ReanimationType::REANIM_TALLNUT;
        else // if (theZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD)
            aHeadType = ReanimationType::REANIM_JALAPENO;

        Reanimation *aHeadReanim = mApp->AddReanimation(0, 0, 0, aHeadType);
        aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);

        ReanimatorTrackInstance *aTrackInstance = aReanim.GetTrackInstanceByName("Zombie_body");
        AttachEffect *aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
        aReanim.mFrameBasePose = 0;

        if (theZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD)
            TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 50.0f, 0.0f, 0.2f, -0.8f, 0.8f);
        else if (theZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD)
            TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 37.0f, 0.0f, 0.2f, -0.8f, 0.8f);
        else if (theZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD)
            TodScaleRotateTransformMatrix(aAttachEffect->mOffset, 55.0f, -5.0f, 0.2f, -1.0f, 1.0f);

        SexyTransform2D aOverlayMatrix;
        aReanim.GetAttachmentOverlayMatrix(aReanim.FindTrackIndex("Zombie_body"), aOverlayMatrix);
        AttachmentUpdateAndSetMatrix(aTrackInstance->mAttachmentID, aOverlayMatrix);

        aReanim.Update();
        aReanim.Draw(&aMemoryGraphics);
        mZombieImages[theZombieType] = aMemoryImage;
    } else if (aZombieDef.mReanimationType == ReanimationType::REANIM_ZOMBIE) {
        Reanimation aReanim;
        aReanim.ReanimationInitializeType(aPosX, aPosY, aZombieDef.mReanimationType);
        aReanim.SetFramesForLayer("anim_idle");
        Zombie::SetupReanimLayers(&aReanim, aUseZombieType);

        if (theZombieType == ZombieType::ZOMBIE_DOOR) {
            aReanim.AssignRenderGroupToTrack("anim_screendoor", RENDER_GROUP_NORMAL);
            aReanim.AssignRenderGroupToTrack("Zombie_outerarm_screendoor", RENDER_GROUP_NORMAL);
        } else if (theZombieType == ZombieType::ZOMBIE_TRASHCAN) {
            aReanim.AssignRenderGroupToTrack("anim_screendoor", RENDER_GROUP_NORMAL);
            aReanim.AssignRenderGroupToTrack("Zombie_outerarm_screendoor", RENDER_GROUP_NORMAL);
            aReanim.SetImageOverride("anim_screendoor", Sexy::IMAGE_REANIM_ZOMBIE_TRASHCAN1);
        } else if (theZombieType == ZombieType::ZOMBIE_FLAG) {
            Reanimation aReanimFlag;
            aReanimFlag.ReanimationInitializeType(aPosX, aPosY, ReanimationType::REANIM_ZOMBIE_FLAGPOLE);
            aReanimFlag.SetFramesForLayer("Zombie_flag");
            aReanimFlag.Update();
            aReanimFlag.Draw(&aMemoryGraphics);
        }
        aReanim.Update();
        aReanim.Draw(&aMemoryGraphics);
        mZombieImages[theZombieType] = aMemoryImage;
    } else if (aZombieDef.mReanimationType == ReanimationType::REANIM_BOSS) {
        Reanimation aReanim;
        aReanim.ReanimationInitializeType(-524.0f, -88.0f, aZombieDef.mReanimationType);
        aReanim.SetFramesForLayer("anim_head_idle");
        Reanimation aReanimDriver;
        aReanimDriver.ReanimationInitializeType(46.0f, 22.0f, ReanimationType::REANIM_BOSS_DRIVER);
        aReanimDriver.SetFramesForLayer("anim_idle");
        aReanim.Update();
        aReanim.Draw(&aMemoryGraphics);
        aReanimDriver.Update();
        aReanimDriver.Draw(&aMemoryGraphics);
        aReanim.AssignRenderGroupToTrack("boss_body1", RENDER_GROUP_HIDDEN);
        aReanim.AssignRenderGroupToTrack("boss_neck", RENDER_GROUP_HIDDEN);
        aReanim.AssignRenderGroupToTrack("boss_head2", RENDER_GROUP_HIDDEN);

        aReanim.Draw(&aMemoryGraphics);
        mZombieImages[theZombieType] = aMemoryImage;
    } else if (theZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR) { // 为红眼巨人增加SeedPacket图标
        Reanimation aReanim;
        aReanim.ReanimationInitializeType(aPosX, aPosY + 20, aZombieDef.mReanimationType);
        aReanim.SetFramesForLayer("anim_idle");
        Zombie::SetupReanimLayers(&aReanim, ZombieType::ZOMBIE_REDEYE_GARGANTUAR);
        aReanim.SetImageOverride("anim_head1", Sexy::IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD_REDEYE);
        aReanim.Update();
        aReanim.Draw(&aMemoryGraphics);
        mZombieImages[theZombieType] = aMemoryImage;
    } else {
        const char *aTrackName = "anim_idle";
        if (theZombieType == ZombieType::ZOMBIE_POGO) {
            aTrackName = "anim_pogo";
        } else if (theZombieType == ZombieType::ZOMBIE_CACHED_POLEVAULTER_WITH_POLE) {
            aTrackName = "anim_idle";
        } else if (theZombieType == ZombieType::ZOMBIE_POLEVAULTER) {
            aTrackName = "anim_walk";
        } else if (theZombieType == ZombieType::ZOMBIE_GARGANTUAR) {
            aPosY = 60.0f;
        } else if (theZombieType == ZombieType::ZOMBIE_ZAMBONI) {
            aPosX = 140.0f;
        }
        DrawReanimatorFrame(&aMemoryGraphics, aPosX, aPosY, aZombieDef.mReanimationType, aTrackName, DrawVariation::VARIATION_NORMAL);
        mZombieImages[theZombieType] = aMemoryImage;
    }

    return aMemoryImage;
}
