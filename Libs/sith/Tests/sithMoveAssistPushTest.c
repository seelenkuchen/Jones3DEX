#include "sithMoveAssistTestSupport.h"

TEST_GROUP(sithMoveAssist);

TEST(sithMoveAssist, PushPullWidensAnglesAndPromptMatchesPress)
{
    const float aAngles[] = { 0.0f, 14.0f, 16.0f, 37.0f, 39.0f };
    for ( size_t i = 0; i < STD_ARRAYLEN(aAngles); ++i )
    {
        const float angle = aAngles[i];
        const int bOriginalAccepts = angle < 15.0f;
        const int bHelpAccepts = SITHMOVEASSIST_TEST_SUPPORTED && angle < 38.0f;

        sithMoveAssistTest_PreparePushScene(angle, 0.0f, 0.05f);
        sithMoveAssist_SetEnabled(0);
        const int bQueryOff = sithMoveAssistTest_QueryPushPull();
        sithMoveAssistTest_PreparePushScene(angle, 0.0f, 0.05f);
        const int bPressOff = sithMoveAssistTest_PressPushPull();
        TEST_ASSERT_EQUAL_INT(bOriginalAccepts, bQueryOff);
        TEST_ASSERT_EQUAL_INT(bQueryOff, bPressOff);

        sithMoveAssistTest_PreparePushScene(angle, 0.0f, 0.05f);
        sithMoveAssist_SetEnabled(1);
        const int bQueryOn = sithMoveAssistTest_QueryPushPull();
        sithMoveAssistTest_PreparePushScene(angle, 0.0f, 0.05f);
        const int bPressOn = sithMoveAssistTest_PressPushPull();
        TEST_ASSERT_EQUAL_INT(bOriginalAccepts || bHelpAccepts, bQueryOn);
        TEST_ASSERT_EQUAL_INT(bQueryOn, bPressOn);
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, PushPullUsesSnappedDirectionForTheLastDot)
{
    // Facing 37 degrees puts the original 15 degree cone out of reach. A block 14 degrees off
    // the snapped +y passes the 0.94 dot; one 37 degrees off does not.
    for ( int bWithWeapon = 0; bWithWeapon < 2; ++bWithWeapon )
    {
        sithMoveAssistTest_PreparePushScene(37.0f, 0.005f, 0.02f);
        if ( bWithWeapon )
        {
            PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_PISTOL;
            sithMoveAssistTest_player.curWeaponID = SITHWEAPON_PISTOL;
        }
        sithMoveAssist_SetEnabled(1);
        const int bAccepted = sithMoveAssistTest_QueryPushPull();
        TEST_ASSERT_EQUAL_INT(!bWithWeapon && SITHMOVEASSIST_TEST_SUPPORTED, bAccepted);

        sithMoveAssistTest_PreparePushScene(37.0f, 0.015f, 0.02f);
        sithMoveAssist_SetEnabled(1);
        TEST_ASSERT_EQUAL_INT(0, sithMoveAssistTest_QueryPushPull());
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}

TEST(sithMoveAssist, PushPullWeaponInHandStaysOff)
{
    for ( int bOption = 0; bOption < 2; ++bOption )
    {
        sithMoveAssistTest_PreparePushScene(0.0f, 0.0f, 0.05f);
        PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_PISTOL;
        sithMoveAssistTest_player.curWeaponID = SITHWEAPON_PISTOL;
        sithMoveAssist_SetEnabled(bOption);
        const int bQuery = sithMoveAssistTest_QueryPushPull();
        sithMoveAssistTest_PreparePushScene(0.0f, 0.0f, 0.05f);
        PLAYER->thingInfo.actorInfo.weaponInfo.curWeaponID = SITHWEAPON_PISTOL;
        sithMoveAssistTest_player.curWeaponID = SITHWEAPON_PISTOL;
        sithMoveAssist_SetEnabled(bOption);
        const int bPress = sithMoveAssistTest_PressPushPull();
        TEST_ASSERT_EQUAL_INT(0, bQuery);
        TEST_ASSERT_EQUAL_INT(bQuery, bPress);
    }
    sithMoveAssist_SetEnabled(J3D_QOL_VALUE(1, 0));
}
