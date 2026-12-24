#include "rdParticleNearField.h"

#include <math.h>

static bool rdParticleNearField_IsFiniteVector(const rdVector3* pVec)
{
    return isfinite(pVec->x) && isfinite(pVec->y) && isfinite(pVec->z);
}

float J3DAPI rdParticleNearField_Wrap(const rdVector3* pFlake, const rdVector3* pCloudCentre,
    float cloudRadius, const rdVector3* pCameraPos, float boxSize, rdVector3* pOutPos)
{
    if ( !pOutPos )
    {
        return 1.0f;
    }

    if ( pFlake )
    {
        *pOutPos = *pFlake;
    }

    if ( !pFlake || !pCloudCentre || !pCameraPos )
    {
        return 1.0f;
    }

    if ( !isfinite(boxSize) || !(boxSize > 0.0f) || !isfinite(cloudRadius)
        || !rdParticleNearField_IsFiniteVector(pFlake)
        || !rdParticleNearField_IsFiniteVector(pCloudCentre)
        || !rdParticleNearField_IsFiniteVector(pCameraPos) )
    {
        return 1.0f;
    }

    float relX = pFlake->x - pCameraPos->x;
    float relY = pFlake->y - pCameraPos->y;
    float relZ = pFlake->z - pCameraPos->z;
    relX -= boxSize * floorf(relX / boxSize + 0.5f);
    relY -= boxSize * floorf(relY / boxSize + 0.5f);
    relZ -= boxSize * floorf(relZ / boxSize + 0.5f);

    rdVector3 drawnPos;
    drawnPos.x = pCameraPos->x + relX;
    drawnPos.y = pCameraPos->y + relY;
    drawnPos.z = pCameraPos->z + relZ;
    *pOutPos = drawnPos;

    float deltaX = drawnPos.x - pCloudCentre->x;
    float deltaY = drawnPos.y - pCloudCentre->y;
    float deltaZ = drawnPos.z - pCloudCentre->z;
    float distanceSq = deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ;
    if ( sqrtf(distanceSq) > cloudRadius )
    {
        return 0.0f;
    }

    float halfBox = boxSize * 0.5f;
    float edgeX = fabsf(relX) / halfBox;
    float edgeY = fabsf(relY) / halfBox;
    float edgeZ = fabsf(relZ) / halfBox;
    float edge = fmaxf(edgeX, fmaxf(edgeY, edgeZ));
    if ( edge > 1.0f )
    {
        edge = 1.0f;
    }

    float alpha = (1.0f - edge) * 4.0f;
    if ( alpha > 1.0f )
    {
        alpha = 1.0f;
    }
    else if ( alpha < 0.0f )
    {
        alpha = 0.0f;
    }
    return alpha;
}
