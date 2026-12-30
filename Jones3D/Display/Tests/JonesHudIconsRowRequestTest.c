// Added: the row picture request gating and a failed row pass that omits only its own items.
#include "JonesHudIconsRowTestSupport.h"

TEST_GROUP(JonesHudIconsRowRequest);

TEST_SETUP(JonesHudIconsRowRequest)
{
    JonesHudIconsRowTest_Setup();
}

TEST_TEAR_DOWN(JonesHudIconsRowRequest)
{
    JonesHudIconsRowTest_Teardown();
}

TEST(JonesHudIconsRowRequest, RowPicturesNeedARequestEachUpdate)
{
    JonesHudIconsRowTest_AddModel(JONESHUD_MENU_INVITEM_CHALK);
    JonesHudIconsRowTest_AddCarried(JONESHUD_MENU_INVITEM_CHALK, 47);

    JonesHudIcons_Request();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(0u, JonesHudIconsRowTest_numCollect);

    // Gaining an item without the row request makes no pass and collects nothing.
    JonesHudIcons_Update();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(0u, JonesHudIconsRowTest_numCollect);
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsRowTest_numReadHud);
    TEST_ASSERT_NULL(JonesHudIcons_Get(47));

    // One update with the request collects once and draws, even when requested twice.
    JonesHudIcons_RequestRow();
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsRowTest_numCollect);
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 1u, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(2u, JonesHudIconsRowTest_numReadHud);
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(JonesHudIcons_Get(47)));

    // Without another request the finished picture stays and nothing is collected.
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsRowTest_numCollect);
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 1u, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(JonesHudIcons_Get(47)));

    // Each requested update collects exactly once.
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(3u, JonesHudIconsRowTest_numCollect);
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 1u, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_STRING("", StdGeneralTest_GetDebugOutput());
}

TEST(JonesHudIconsRowRequest, FailedRowPassOmitsOnlyThatItemAndLaterGainsGetPictures)
{
    JonesHudIconsRowTest_AddModel(JONESHUD_MENU_INVITEM_CHALK);
    JonesHudIconsRowTest_AddModel(JONESHUD_MENU_INVITEM_IMP1);
    JonesHudIconsRowTest_AddCarried(JONESHUD_MENU_INVITEM_CHALK, 47);

    JonesHudIcons_Request();
    JonesHudIcons_Update();
    const JonesHudIconImage* pFists = JonesHudIcons_Get(SITHWEAPON_FISTS);
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(pFists));
    uint32_t clearX = 0, clearY = 0;
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_DecodeRect(pFists, &clearX, &clearY));
    JonesHudIconsRowTest_bClearRect = true;
    JonesHudIconsRowTest_clearX = clearX;
    JonesHudIconsRowTest_clearY = clearY;
    JonesHudIconsRowTest_clearWidth  = pFists->width;
    JonesHudIconsRowTest_clearHeight = pFists->height;

    // The row pass draws the chalk into a cleared cell, so no picture is produced.
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_NULL(JonesHudIcons_Get(47));
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(JonesHudIcons_Get(SITHWEAPON_FISTS)));

    const char* pLog = StdGeneralTest_GetDebugOutput();
    TEST_ASSERT_NOT_NULL(strstr(pLog, "47"));
    size_t newlines = 0;
    for ( const char* p = pLog; *p; ++p )
    {
        if ( *p == '\n' )
        {
            ++newlines;
        }
    }
    TEST_ASSERT_EQUAL_size_t(1u, newlines);

    // A later gained item still gets its picture; the failed item stays left out.
    JonesHudIconsRowTest_bClearRect = false;
    JonesHudIconsRowTest_AddCarried(JONESHUD_MENU_INVITEM_IMP1, 14);
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_NULL(JonesHudIcons_Get(47));
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(JonesHudIcons_Get(14)));
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(JonesHudIcons_Get(SITHWEAPON_FISTS)));
    size_t finalNewlines = 0;
    for ( const char* p = StdGeneralTest_GetDebugOutput(); *p; ++p )
    {
        if ( *p == '\n' )
        {
            ++finalNewlines;
        }
    }
    TEST_ASSERT_EQUAL_size_t(1u, finalNewlines);
}


TEST_GROUP_RUNNER(JonesHudIconsRowRequest)
{
    RUN_TEST_CASE(JonesHudIconsRowRequest, RowPicturesNeedARequestEachUpdate);
    RUN_TEST_CASE(JonesHudIconsRowRequest, FailedRowPassOmitsOnlyThatItemAndLaterGainsGetPictures);
}

static void JonesHudIconsRowRequestTest_RunAll(void)
{
    RUN_TEST_GROUP(JonesHudIconsRowRequest);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesHudIconsRowRequestTest_RunAll);
}
