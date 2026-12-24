#include "sithParticleClouds.h"

#include <rdroid/Engine/rdCamera.h>
#include <rdroid/Math/rdMath.h>
#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>
#include <rdroid/Primitives/rdParticleEffectDraw.h>

#include <sith/Engine/sithRender.h>
#include <sith/World/sithThing.h>
#include <sith/World/sithWorld.h>

#include <math.h>

void sithParticleClouds_DrawUnseen(void)
{
    SithWorld* pWorld = sithWorld_g_pCurrentWorld;
    if ( !pWorld || !pWorld->aThings || !rdCamera_g_pCurCamera )
    {
        return;
    }

    rdMatrix34 cameraWorld;
    rdMatrix_InvertOrtho34(&cameraWorld, &rdCamera_g_pCurCamera->viewMatrix);
    const rdVector3 cameraPos = cameraWorld.dvec;

    const rdVector4 savedAmbient = rdCamera_g_pCurCamera->ambientLight;
    for ( size_t i = 0; i < pWorld->numThings; ++i )
    {
        SithThing* pThing = &pWorld->aThings[i];
        if ( pThing->type != SITH_THING_PARTICLE
            || (pThing->flags & (SITH_TF_DISABLED | SITH_TF_INVISIBLE | SITH_TF_DESTROYED)) != 0 )
        {
            continue;
        }
        if ( pThing->renderData.type != RD_THING_PARTICLE || !pThing->renderData.data.pParticle )
        {
            continue;
        }
        if ( !pThing->pInSector || sithRender_IsThingSectorVisible(pThing->pInSector) )
        {
            continue;
        }

        rdParticle* pParticle = pThing->renderData.data.pParticle;
        if ( !rdParticleEffect_IsActive(pParticle) || !(pParticle->effectStyle.nearBox > 0.0f) )
        {
            continue;
        }

        const float drawRadius = rdParticleEffect_GetDrawRadius(pParticle);
        const float centreX = pThing->pos.x - cameraPos.x;
        const float centreY = pThing->pos.y - cameraPos.y;
        const float centreZ = pThing->pos.z - cameraPos.z;
        if ( sqrtf(centreX * centreX + centreY * centreY + centreZ * centreZ) > drawRadius )
        {
            continue;
        }

        const SithSector* pSector = pThing->pInSector;
        rdVector4 sectorAmbientLight;
        rdVector_Add4(&sectorAmbientLight, &pSector->ambientLight, &pSector->extraLight);
        rdMath_ClampVector4Acc(&sectorAmbientLight, 0.0f, 1.0f);
        sectorAmbientLight.alpha = 0.0f;

        rdVector4 ambientLight = sectorAmbientLight;
        if ( (pThing->flags & SITH_TF_EMITLIGHT) != 0
            && !rdVector_IsZero3((rdVector3*)&pThing->light.color)
            && SITHRENDER_ISFLATLIGHT(pThing->light.color.alpha) )
        {
            rdVector_Add4(&ambientLight, &sectorAmbientLight, &pThing->light.color);
            rdMath_ClampVector4Acc(&ambientLight, 0.0f, 1.0f);
            ambientLight.alpha = sectorAmbientLight.alpha;
        }
        rdCamera_SetAmbientLight(rdCamera_g_pCurCamera, &ambientLight);

        const rdVector3 savedDvec = pThing->orient.dvec;
        const RdFrustumCull savedFrustumCull = pThing->renderData.frustumCull;
        pThing->orient.dvec = pThing->pos;
        pThing->renderData.frustumCull = RDFRUSTUMCULL_INSIDE;
        sithThing_Draw(pThing);
        pThing->orient.dvec = savedDvec;
        pThing->renderData.frustumCull = savedFrustumCull;
    }
    rdCamera_SetAmbientLight(rdCamera_g_pCurCamera, &savedAmbient);
}
