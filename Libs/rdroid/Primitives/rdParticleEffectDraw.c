#include "rdParticleEffectDraw.h"

#include <rdroid/Engine/rdCamera.h>
#include <rdroid/Engine/rdClip.h>
#include <rdroid/Engine/rdQClip.h>
#include <rdroid/Main/rdroid.h>
#include <rdroid/Math/rdMatrix.h>
#include <rdroid/Math/rdVector.h>
#include <rdroid/Primitives/rdParticleEffect.h>
#include <rdroid/Primitives/rdParticleNearField.h>
#include <rdroid/Raster/rdCache.h>

#include <sith/World/sithWorld.h>

#include <std/General/stdUtil.h>

#include <math.h>

static const rdVector2 rdParticleEffectDraw_aFaceTexVerts[4] = {
    { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f }
};

static bool rdParticleEffectDraw_bEnabled = false;

bool J3DAPI rdParticle_IsEffectEnabled(void)
{
    return rdParticleEffectDraw_bEnabled;
}

void J3DAPI rdParticle_SetEffectEnabled(bool bEnable)
{
    rdParticleEffectDraw_bEnabled = bEnable;
}

bool J3DAPI rdParticleEffect_IsActive(const rdParticle* pParticle)
{
    return rdParticleEffectDraw_bEnabled && pParticle
        && pParticle->bEffect && pParticle->secEffectLife > 0.0f;
}

float J3DAPI rdParticleEffect_GetDrawRadius(const rdParticle* pParticle)
{
    if ( !pParticle )
    {
        return 0.0f;
    }

    float radius = pParticle->radius;
    if ( !rdParticleEffect_IsActive(pParticle) )
    {
        return radius;
    }

    const rdParticleStyle* pStyle = &pParticle->effectStyle;
    float reach = rdParticleEffect_GetReach(pStyle, pParticle->secEffectAge);
    float maxFactor = pStyle->maxSize < pStyle->minSize ? pStyle->minSize : pStyle->maxSize;
    float maxCurve = pStyle->aSizeCurve[0];
    for ( size_t curveNum = 1; curveNum < STD_ARRAYLEN(pStyle->aSizeCurve); ++curveNum )
    {
        if ( pStyle->aSizeCurve[curveNum] > maxCurve )
        {
            maxCurve = pStyle->aSizeCurve[curveNum];
        }
    }

    float maxFlakeSize = fabsf(pParticle->size * maxFactor * maxCurve);
    float effectRadius = reach + maxFlakeSize * 0.70710678f;
    return effectRadius > radius ? effectRadius : radius;
}

int J3DAPI rdParticleEffect_Draw(const rdThing* pParticle, const rdMatrix34* pOrient)
{
    if ( !pParticle || !pParticle->data.pParticle || !pOrient )
    {
        return 0;
    }

    const rdParticle* prdParticle = pParticle->data.pParticle;
    const rdParticleStyle* pStyle = &prdParticle->effectStyle;
    const size_t count = rdParticleEffect_GetCount(pStyle, prdParticle->numVertices);

    const float nearBox = pStyle->nearBox; // Added: near-field wrap box edge size, 0 = off
    rdVector3 cameraPos = { 0.0f, 0.0f, 0.0f };
    if ( nearBox > 0.0f )
    {
        rdMatrix34 cameraWorld;
        rdMatrix_InvertOrtho34(&cameraWorld, &rdCamera_g_pCurCamera->viewMatrix);
        cameraPos = cameraWorld.dvec;
    }
    const float cloudRadius = pStyle->maxRadius < pStyle->minRadius
        ? pStyle->minRadius
        : pStyle->maxRadius;

    for ( size_t index = 0; index < count; ++index )
    {
        rdParticleState state;
        if ( !rdParticleEffect_Evaluate(pStyle, prdParticle->effectSeed, index,
            prdParticle->size, prdParticle->secEffectAge, prdParticle->secEffectLife, &state) )
        {
            continue;
        }

        rdVector3 worldPos;
        worldPos.x = pOrient->dvec.x + state.pos.x;
        worldPos.y = pOrient->dvec.y + state.pos.y;
        worldPos.z = pOrient->dvec.z + state.pos.z;

        // Added: wrap all but every fourth flake around the camera and fade at the box edge.
        float nearAlpha = 1.0f;
        if ( nearBox > 0.0f && index % 4u != 0u )
        {
            rdVector3 drawnPos;
            nearAlpha = rdParticleNearField_Wrap(&worldPos, &pOrient->dvec, cloudRadius,
                &cameraPos, nearBox, &drawnPos);
            if ( nearAlpha <= 0.0f )
            {
                continue;
            }
            worldPos = drawnPos;
        }

        rdVector3 viewPos;
        rdMatrix_TransformPoint34(&viewPos, &worldPos, &rdCamera_g_pCurCamera->viewMatrix);

        const float half = state.size * 0.5f;
        rdVector3 aFaceVerts[4];
        if ( state.angle == 0.0f )
        {
            aFaceVerts[0].x = viewPos.x - half;
            aFaceVerts[0].y = viewPos.y;
            aFaceVerts[0].z = viewPos.z - half;

            aFaceVerts[1].x = viewPos.x + half;
            aFaceVerts[1].y = viewPos.y;
            aFaceVerts[1].z = viewPos.z - half;

            aFaceVerts[2].x = viewPos.x + half;
            aFaceVerts[2].y = viewPos.y;
            aFaceVerts[2].z = viewPos.z + half;

            aFaceVerts[3].x = viewPos.x - half;
            aFaceVerts[3].y = viewPos.y;
            aFaceVerts[3].z = viewPos.z + half;
        }
        else
        {
            const float cosAngle = cosf(state.angle);
            const float sinAngle = sinf(state.angle);
            const rdVector2 aCorners[4] = {
                { -half, -half }, { half, -half }, { half, half }, { -half, half }
            };
            for ( size_t cornerNum = 0; cornerNum < STD_ARRAYLEN(aCorners); ++cornerNum )
            {
                float offsetX = aCorners[cornerNum].x;
                float offsetZ = aCorners[cornerNum].y;
                aFaceVerts[cornerNum].x = viewPos.x + offsetX * cosAngle - offsetZ * sinAngle;
                aFaceVerts[cornerNum].y = viewPos.y;
                aFaceVerts[cornerNum].z = viewPos.z + offsetX * sinAngle + offsetZ * cosAngle;
            }
        }

        size_t numVertsInFrustum = rdQClip_VerticesInFrustrum(rdCamera_g_pCurCamera->pFrustum,
            aFaceVerts, STD_ARRAYLEN(aFaceVerts));
        if ( numVertsInFrustum != STD_ARRAYLEN(aFaceVerts) )
        {
            continue;
        }

        rdCacheProcEntry* pPoly = rdCache_GetAlphaProcEntry();
        if ( !pPoly )
        {
            return 0;
        }

        rdClip_VerticesToPlane(pPoly, aFaceVerts, rdParticleEffectDraw_aFaceTexVerts,
            STD_ARRAYLEN(aFaceVerts));

        rdVector4 color = state.color;
        if ( prdParticle->lightningMode != RD_LIGHTING_NONE )
        {
            const rdVector4* pAmbient = &rdCamera_g_pCurCamera->ambientLight;
            color.red   *= pAmbient->red;
            color.green *= pAmbient->green;
            color.blue  *= pAmbient->blue;
        }
        color.alpha *= nearAlpha; // Added: apply the near-field fade to the flake alpha.

        rdVector4 intensity = { 1.0f, 1.0f, 1.0f, color.alpha };
        pPoly->aVertIntensities[0] = intensity;
        pPoly->aVertIntensities[1] = intensity;
        pPoly->aVertIntensities[2] = intensity;
        pPoly->aVertIntensities[3] = intensity;

        pPoly->extraLight.red   = color.red;
        pPoly->extraLight.green = color.green;
        pPoly->extraLight.blue  = color.blue;
        pPoly->extraLight.alpha = 1.0f;

        pPoly->lightingMode = RD_LIGHTING_LIT;
        pPoly->pMaterial    = prdParticle->pMaterial;
        pPoly->matCelNum    = prdParticle->aVertMatCelNums[index % prdParticle->numVertices];

        pPoly->flags = RD_FF_FOG_ENABLED | RD_FF_TEX_CLAMP_Y | RD_FF_TEX_CLAMP_X
            | RD_FF_TEX_TRANSLUCENT | RD_FF_ZWRITE_DISABLED;
        if ( !sithWorld_g_pCurrentWorld || !sithWorld_g_pCurrentWorld->fog.bEnabled )
        {
            pPoly->flags &= ~RD_FF_FOG_ENABLED;
        }

        rdCache_AddAlphaProcFace(STD_ARRAYLEN(aFaceVerts));
    }

    return 1;
}
