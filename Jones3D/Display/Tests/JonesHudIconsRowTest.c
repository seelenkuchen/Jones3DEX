// Added: the icon maker's carried row items: further 6 x 3 passes on demand, more than 18
// items, item gains and losses, a missing model, menu-id lookup for shared inventory ids,
// invalidation while a further pass is pending and the unchanged fixed set.
#include "JonesHudIconsRowTestSupport.h"

TEST_GROUP(JonesHudIconsRow);

TEST_SETUP(JonesHudIconsRow)
{
    JonesHudIconsRowTest_Setup();
}

TEST_TEAR_DOWN(JonesHudIconsRow)
{
    JonesHudIconsRowTest_Teardown();
}

TEST(JonesHudIconsRow, FixedSetIdsDoNotCollide)
{
    for ( size_t i = 0; i < JONESHUDICONS_NUM; ++i )
    {
        for ( size_t j = i + 1u; j < JONESHUDICONS_NUM; ++j )
        {
            TEST_ASSERT_NOT_EQUAL(JonesHudIcons_aTypes[i].inventoryId,
                JonesHudIcons_aTypes[j].inventoryId);
            TEST_ASSERT_NOT_EQUAL(JonesHudIcons_aTypes[i].menuId,
                JonesHudIcons_aTypes[j].menuId);
        }
    }
}

TEST(JonesHudIconsRow, FixedSetStaysByteIdenticalWithRowItemsCarried)
{
    JonesHudIcons_Request();
    JonesHudIcons_Update();
    const JonesHudIconImage* pFists = JonesHudIcons_Get(SITHWEAPON_FISTS);
    const JonesHudIconImage* pZippo = JonesHudIcons_Get(SITHWEAPON_ZIPPO);
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(pFists));
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(pZippo));
    const uint32_t fistsW = pFists->width, fistsH = pFists->height;
    const uint32_t zippoW = pZippo->width, zippoH = pZippo->height;
    uint8_t* pFistsPixels = (uint8_t*)malloc((size_t)fistsW * fistsH * 4u);
    uint8_t* pZippoPixels = (uint8_t*)malloc((size_t)zippoW * zippoH * 4u);
    TEST_ASSERT_NOT_NULL(pFistsPixels);
    TEST_ASSERT_NOT_NULL(pZippoPixels);
    memcpy(pFistsPixels, pFists->pPixels, (size_t)fistsW * fistsH * 4u);
    memcpy(pZippoPixels, pZippo->pPixels, (size_t)zippoW * zippoH * 4u);

    JonesHudIcons_Invalidate();
    JonesHudIconsRowTest_AddModel(JONESHUD_MENU_INVITEM_CHALK);
    JonesHudIconsRowTest_AddCarried(JONESHUD_MENU_INVITEM_CHALK, 47);
    JonesHudIcons_Update();

    pFists = JonesHudIcons_Get(SITHWEAPON_FISTS);
    pZippo = JonesHudIcons_Get(SITHWEAPON_ZIPPO);
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(pFists));
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(pZippo));
    TEST_ASSERT_EQUAL_UINT32(fistsW, pFists->width);
    TEST_ASSERT_EQUAL_UINT32(fistsH, pFists->height);
    TEST_ASSERT_EQUAL_UINT32(zippoW, pZippo->width);
    TEST_ASSERT_EQUAL_UINT32(zippoH, pZippo->height);
    TEST_ASSERT_EQUAL_MEMORY(pFistsPixels, pFists->pPixels, (size_t)fistsW * fistsH * 4u);
    TEST_ASSERT_EQUAL_MEMORY(pZippoPixels, pZippo->pPixels, (size_t)zippoW * zippoH * 4u);
    free(pFistsPixels);
    free(pZippoPixels);
}

TEST(JonesHudIconsRow, CarriedRowItemsGetFurtherPassesAndMenuLookup)
{
    JonesHudIconsRowTest_AddModel(JONESHUD_MENU_INVITEM_CHALK);
    JonesHudIconsRowTest_AddModel(JONESHUD_MENU_INVITEM_IMP1);
    JonesHudIconsRowTest_SetCarried(0, JONESHUD_MENU_INVITEM_ZIPPO, SITHWEAPON_ZIPPO);
    JonesHudIconsRowTest_SetCarried(1, JONESHUD_MENU_INVITEM_CHALK, 47);
    JonesHudIconsRowTest_SetCarried(2, JONESHUD_MENU_INVITEM_IMP1, 14);

    const uint32_t generation = JonesHudIcons_GetGeneration();
    JonesHudIcons_Request();
    JonesHudIcons_Update();

    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM, JonesHudIconsRowTest_numFetchIcon);
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsRowTest_numReadHud);
    TEST_ASSERT_EQUAL_UINT32(generation + 1u, JonesHudIcons_GetGeneration());
    TEST_ASSERT_NULL(JonesHudIcons_Get(47));
    TEST_ASSERT_NULL(JonesHudIcons_Get(14));
    // The lighter is in the fixed set; the menu lookup returns that same image.
    TEST_ASSERT_EQUAL_PTR(JonesHudIcons_Get(SITHWEAPON_ZIPPO),
        JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_ZIPPO));
    TEST_ASSERT_NOT_NULL(JonesHudIcons_GetByMenuId(JONESHUD_MENU_WEAP_GLOVES));

    // One further pass on the next frame covers both extra carried row items.
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(2u, JonesHudIconsRowTest_numReadHud);
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 3u, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 3u, JonesHudIconsRowTest_numFetchIcon);
    TEST_ASSERT_EQUAL_UINT32(generation + 2u, JonesHudIcons_GetGeneration());
    TEST_ASSERT_EQUAL_INT(JONESHUD_MENU_INVITEM_CHALK,
        JonesHudIconsRowTest_aFetchedMenus[JONESHUDICONS_NUM]);
    TEST_ASSERT_EQUAL_INT(JONESHUD_MENU_INVITEM_IMP1,
        JonesHudIconsRowTest_aFetchedMenus[JONESHUDICONS_NUM + 1u]);
    TEST_ASSERT_EQUAL_INT(JONESHUD_MENU_TREASURE_CHEST,
        JonesHudIconsRowTest_aFetchedMenus[JONESHUDICONS_NUM + 2u]);
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(JonesHudIcons_Get(47)));
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(JonesHudIcons_Get(14)));
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(
        JonesHudIcons_GetByMenuId(JONESHUD_MENU_TREASURE_CHEST)));
    TEST_ASSERT_EQUAL_PTR(JonesHudIcons_Get(47),
        JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_CHALK));
    TEST_ASSERT_EQUAL_PTR(JonesHudIcons_Get(14),
        JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_IMP1));

    // Nothing more to do while the carried set is unchanged.
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(2u, JonesHudIconsRowTest_numReadHud);
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 3u, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_UINT32(generation + 2u, JonesHudIcons_GetGeneration());
    TEST_ASSERT_EQUAL_STRING("", StdGeneralTest_GetDebugOutput());
}

TEST(JonesHudIconsRow, MoreThanEighteenRowItemsNeedOnePassPerFrame)
{
    for ( int i = 0; i < 25; ++i )
    {
        const int menuId = JONESHUD_MENU_INVITEM_CHALK + i;
        JonesHudIconsRowTest_AddModel(menuId);
        JonesHudIconsRowTest_AddCarried(menuId, 110 + i);
    }

    const uint32_t generation = JonesHudIcons_GetGeneration();
    JonesHudIcons_Request();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsRowTest_numReadHud);

    // First row pass: 18 more items, leaving 7 pending until the next frame.
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 18u, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(2u, JonesHudIconsRowTest_numReadHud);
    TEST_ASSERT_EQUAL_UINT32(generation + 2u, JonesHudIcons_GetGeneration());
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(
        JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_CHALK)));
    TEST_ASSERT_NULL(JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_CHALK + 18));
    TEST_ASSERT_NULL(JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_CHALK + 24));

    // Second row pass: the remaining 7 items and the treasure chest.
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 26u, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(3u, JonesHudIconsRowTest_numReadHud);
    TEST_ASSERT_EQUAL_UINT32(generation + 3u, JonesHudIcons_GetGeneration());
    for ( int i = 0; i < 25; ++i )
    {
        TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(
            JonesHudIcons_Get(110 + i)));
        TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(
            JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_CHALK + i)));
    }
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(
        JonesHudIcons_GetByMenuId(JONESHUD_MENU_TREASURE_CHEST)));

    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 26u, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(3u, JonesHudIconsRowTest_numReadHud);
    TEST_ASSERT_EQUAL_UINT32(generation + 3u, JonesHudIcons_GetGeneration());
    TEST_ASSERT_EQUAL_STRING("", StdGeneralTest_GetDebugOutput());
}

TEST(JonesHudIconsRow, ItemGainedAndLostUpdatesTheSetOnDemand)
{
    JonesHudIconsRowTest_AddModel(JONESHUD_MENU_INVITEM_CHALK);
    JonesHudIconsRowTest_AddModel(JONESHUD_MENU_INVITEM_IMP1);
    JonesHudIconsRowTest_AddCarried(JONESHUD_MENU_INVITEM_CHALK, 47);
    JonesHudIconsRowTest_AddCarried(JONESHUD_MENU_INVITEM_IMP1, 14);

    JonesHudIcons_Request();
    JonesHudIcons_Update();
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(JonesHudIcons_Get(47)));
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(JonesHudIcons_Get(14)));
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 3u, JonesHudIconsRowTest_numDraw);
    const size_t drawAfterPass = JonesHudIconsRowTest_numDraw;
    const size_t readAfterPass = JonesHudIconsRowTest_numReadHud;
    const uint32_t generationAfterPass = JonesHudIcons_GetGeneration();

    // Losing an item drops its image without a new bake.
    JonesHudIconsRowTest_aCarried[0] = JonesHudIconsRowTest_aCarried[1];
    JonesHudIconsRowTest_numCarried = 1;
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_NULL(JonesHudIcons_Get(47));
    TEST_ASSERT_NULL(JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_CHALK));
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(JonesHudIcons_Get(14)));
    TEST_ASSERT_EQUAL_size_t(drawAfterPass, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(readAfterPass, JonesHudIconsRowTest_numReadHud);
    TEST_ASSERT_EQUAL_UINT32(generationAfterPass + 1u, JonesHudIcons_GetGeneration());

    // Gaining it again makes one further pass for it.
    JonesHudIconsRowTest_SetCarried(1, JONESHUD_MENU_INVITEM_CHALK, 47);
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(JonesHudIcons_Get(47)));
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(JonesHudIcons_Get(14)));
    TEST_ASSERT_EQUAL_size_t(drawAfterPass + 1u, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(readAfterPass + 1u, JonesHudIconsRowTest_numReadHud);
    TEST_ASSERT_EQUAL_UINT32(generationAfterPass + 2u, JonesHudIcons_GetGeneration());
    TEST_ASSERT_EQUAL_STRING("", StdGeneralTest_GetDebugOutput());
}

TEST(JonesHudIconsRow, OneMissingModelLeavesOnlyThatItemOut)
{
    JonesHudIconsRowTest_AddModel(JONESHUD_MENU_INVITEM_CHALK);
    JonesHudIconsRowTest_AddModel(JONESHUD_MENU_INVITEM_IMP1);
    JonesHudIconsRowTest_missingMenu = JONESHUD_MENU_INVITEM_IMP1;
    JonesHudIconsRowTest_AddCarried(JONESHUD_MENU_INVITEM_CHALK, 47);
    JonesHudIconsRowTest_AddCarried(JONESHUD_MENU_INVITEM_IMP1, 14);

    JonesHudIcons_Request();
    JonesHudIcons_Update();
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();

    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 2u, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(JonesHudIcons_Get(47)));
    TEST_ASSERT_NULL(JonesHudIcons_Get(14));
    TEST_ASSERT_NULL(JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_IMP1));

    const char* pLog = StdGeneralTest_GetDebugOutput();
    TEST_ASSERT_NOT_NULL(strstr(pLog, "14"));
    size_t newlines = 0;
    for ( const char* p = pLog; *p; ++p )
    {
        if ( *p == '\n' )
        {
            ++newlines;
        }
    }
    TEST_ASSERT_EQUAL_size_t(1u, newlines);

    // The omitted item is not retried while the carried set stays the same.
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 2u, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(2u, JonesHudIconsRowTest_numReadHud);
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 2u, JonesHudIconsRowTest_numFetchIcon);
}

TEST(JonesHudIconsRow, InvalidateDuringAPendingPassRestartsFromTheFixedSet)
{
    for ( int i = 0; i < 25; ++i )
    {
        const int menuId = JONESHUD_MENU_INVITEM_CHALK + i;
        JonesHudIconsRowTest_AddModel(menuId);
        JonesHudIconsRowTest_AddCarried(menuId, 110 + i);
    }

    JonesHudIcons_Request();
    JonesHudIcons_Update();
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(
        JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_CHALK)));
    TEST_ASSERT_NULL(JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_CHALK + 18));

    const uint32_t generation = JonesHudIcons_GetGeneration();
    JonesHudIcons_Invalidate();
    TEST_ASSERT_EQUAL_UINT32(generation + 1u, JonesHudIcons_GetGeneration());
    TEST_ASSERT_NULL(JonesHudIcons_Get(SITHWEAPON_FISTS));
    TEST_ASSERT_NULL(JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_CHALK));
    TEST_ASSERT_NULL(JonesHudIcons_Get(110));

    // The pending pass was dropped: the next frame bakes only the fixed set.
    JonesHudIconsRowTest_numDraw      = 0;
    JonesHudIconsRowTest_numFetchIcon = 0;
    JonesHudIconsRowTest_numReadHud   = 0;
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM, JonesHudIconsRowTest_numFetchIcon);
    TEST_ASSERT_EQUAL_size_t(1u, JonesHudIconsRowTest_numReadHud);
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(JonesHudIcons_Get(SITHWEAPON_FISTS)));
    TEST_ASSERT_NULL(JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_CHALK));

    // The next frame starts the row passes again from the first 18 carried items.
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 18u, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(2u, JonesHudIconsRowTest_numReadHud);
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(
        JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_CHALK)));
    TEST_ASSERT_NULL(JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_CHALK + 18));
}

TEST(JonesHudIconsRow, SharedInventoryIdsUseTheMenuLookup)
{
    JonesHudIconsRowTest_AddModel(JONESHUD_MENU_INVITEM_CHALK);
    JonesHudIconsRowTest_AddModel(JONESHUD_MENU_INVITEM_IMP1);
    JonesHudIconsRowTest_AddCarried(JONESHUD_MENU_INVITEM_CHALK, 77);
    JonesHudIconsRowTest_AddCarried(JONESHUD_MENU_INVITEM_IMP1, 77);

    JonesHudIcons_Request();
    JonesHudIcons_Update();
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();

    const JonesHudIconImage* pChalk = JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_CHALK);
    const JonesHudIconImage* pImp1  = JonesHudIcons_GetByMenuId(JONESHUD_MENU_INVITEM_IMP1);
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(pChalk));
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(pImp1));
    TEST_ASSERT_NOT_EQUAL(pChalk, pImp1);
    TEST_ASSERT_EQUAL_PTR(pChalk, JonesHudIcons_Get(77));

    uint32_t x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_DecodeRect(pChalk, &x0, &y0));
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_DecodeRect(pImp1, &x1, &y1));
    TEST_ASSERT_TRUE(x0 != x1 || y0 != y1);
}


TEST(JonesHudIconsRow, ChestPictureIsMadeWithNoCarriedItems)
{
    const uint32_t generation = JonesHudIcons_GetGeneration();
    JonesHudIcons_Request();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_NULL(JonesHudIcons_GetByMenuId(JONESHUD_MENU_TREASURE_CHEST));

    // The row request with no carried items makes only the treasure chest picture.
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 1u, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 1u, JonesHudIconsRowTest_numFetchIcon);
    TEST_ASSERT_EQUAL_size_t(2u, JonesHudIconsRowTest_numReadHud);
    TEST_ASSERT_EQUAL_UINT32(generation + 2u, JonesHudIcons_GetGeneration());
    TEST_ASSERT_EQUAL_INT(JONESHUD_MENU_TREASURE_CHEST,
        JonesHudIconsRowTest_aFetchedMenus[JONESHUDICONS_NUM]);
    TEST_ASSERT_TRUE(JonesHudIconsRowTest_ImageValid(
        JonesHudIcons_GetByMenuId(JONESHUD_MENU_TREASURE_CHEST)));
    TEST_ASSERT_NULL(JonesHudIcons_Get(-2));

    // Nothing more to do while the chest picture is finished.
    JonesHudIcons_RequestRow();
    JonesHudIcons_Update();
    TEST_ASSERT_EQUAL_size_t(JONESHUDICONS_NUM + 1u, JonesHudIconsRowTest_numDraw);
    TEST_ASSERT_EQUAL_size_t(2u, JonesHudIconsRowTest_numReadHud);
    TEST_ASSERT_EQUAL_UINT32(generation + 2u, JonesHudIcons_GetGeneration());
}

TEST_GROUP_RUNNER(JonesHudIconsRow)
{
    RUN_TEST_CASE(JonesHudIconsRow, FixedSetIdsDoNotCollide);
    RUN_TEST_CASE(JonesHudIconsRow, FixedSetStaysByteIdenticalWithRowItemsCarried);
    RUN_TEST_CASE(JonesHudIconsRow, CarriedRowItemsGetFurtherPassesAndMenuLookup);
    RUN_TEST_CASE(JonesHudIconsRow, MoreThanEighteenRowItemsNeedOnePassPerFrame);
    RUN_TEST_CASE(JonesHudIconsRow, ItemGainedAndLostUpdatesTheSetOnDemand);
    RUN_TEST_CASE(JonesHudIconsRow, OneMissingModelLeavesOnlyThatItemOut);
    RUN_TEST_CASE(JonesHudIconsRow, InvalidateDuringAPendingPassRestartsFromTheFixedSet);
    RUN_TEST_CASE(JonesHudIconsRow, SharedInventoryIdsUseTheMenuLookup);
    RUN_TEST_CASE(JonesHudIconsRow, ChestPictureIsMadeWithNoCarriedItems);
}

void TEST_JonesHudIconImage_GROUP_RUNNER(void);

static void JonesHudIconsRowTest_RunAll(void)
{
    TEST_JonesHudIconImage_GROUP_RUNNER();
    RUN_TEST_GROUP(JonesHudIconsRow);
}

int main(int argc, const char* argv[])
{
    return UnityMain(argc, argv, JonesHudIconsRowTest_RunAll);
}
