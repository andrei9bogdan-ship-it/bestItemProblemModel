/**
 * @file    findBestItemTests.cpp
 * @brief   Catch2 test cases for BestItemSelector.
 *
 * @details
 *  Defines test scenarios for checking:
 *   - Core business rules
 *     - Status priority
 *     - Price tie-breaks
 *   - Coverage & completeness
 *   - Edge conditions
 *
 * @date    2025-09-19
 * @author  Andrei Bogdan
 */

#include "catch2/catch.hpp"
#include "bestItem.h"
#include <map>

// Helper to build a Brick easier
static Brick makeBrick(int nShapeId, std::initializer_list<int> vecColors)
{
    return Brick{ nShapeId, std::vector<int>(vecColors) };
}

// Helper to build a Model with bricks
static Model makeModel(std::initializer_list<Brick> lstBricks)
{
    Model oModel;
    for (const auto& oBrick : lstBricks)
    {
        oModel.addBrickToModel(oBrick);
    }
    return oModel;
}

SCENARIO("1. Status priority: Normal > Novelty > Outgoing (Discontinued excluded)", "[best][status]") {
    GIVEN("Candidate items all provide the same brick but differ by status") {
        BestItemSelector oSelector;

        Brick oRequiredBrick = makeBrick(1, {21});
        Model oModel = makeModel({ oRequiredBrick });

        std::vector<Item> vecItems = {
            Item{100, {oRequiredBrick}},
            Item{101, {oRequiredBrick}},
            Item{102, {oRequiredBrick}},
            Item{103, {oRequiredBrick}}
        };

        std::vector<MasterData> vecMasterData = {
            MasterData{100, 1.99, MasterData::Status::Discontinued}, // excluded
            MasterData{101, 1.99, MasterData::Status::Outgoing},
            MasterData{102, 1.99, MasterData::Status::Novelty},
            MasterData{103, 1.99, MasterData::Status::Normal}        // expected
        };

        WHEN("Selecting items for the model") {
            auto oResult = oSelector.selectBestItemsForModel(oModel, vecItems, vecMasterData);

            THEN("Normal status is chosen, excluding Discontinued") {
                REQUIRE(oResult.complete);
                REQUIRE(oResult.items.size() == 1);
                REQUIRE(oResult.items[0].first == 103);
                REQUIRE(oResult.items[0].second == 1);
            }
        }
    }
}

SCENARIO("2. Price breaks ties when status is equal", "[best][price]") {
    GIVEN("Two Normal items with different prices") {
        BestItemSelector oSelector;

        Brick oRequiredBrick = makeBrick(2, {1, 5});
        Model oModel = makeModel({ oRequiredBrick });

        std::vector<Item> vecItems = {
            Item{200, {oRequiredBrick}},
            Item{201, {oRequiredBrick}}
        };

        std::vector<MasterData> vecMasterData = {
            MasterData{200, 2.49, MasterData::Status::Normal}, // expected
            MasterData{201, 2.79, MasterData::Status::Normal}
        };

        WHEN("Selecting items for the model") {
            auto oResult = oSelector.selectBestItemsForModel(oModel, vecItems, vecMasterData);

            THEN("Cheaper item is chosen") {
                REQUIRE(oResult.complete);
                REQUIRE(oResult.items.size() == 1);
                REQUIRE(oResult.items[0].first == 200);
                REQUIRE(oResult.items[0].second == 1);
            }
        }
    }
}

SCENARIO("3. Bundling: an item covering multiple required bricks is selected", "[best][bundling]") {
    GIVEN("A bundle item covers two bricks while others cover one each") {
        BestItemSelector oSelector;

        Brick oBrickA = makeBrick(10, {1});
        Brick oBrickB = makeBrick(11, {2});
        Model oModel = makeModel({ oBrickA, oBrickB });

        Item oItemA{ 400, {oBrickA} };
        Item oItemB{ 401, {oBrickB} };
        Item oItemBundle{ 402, {oBrickA, oBrickB} }; // expected

        std::vector<Item> vecItems = {oItemA, oItemB, oItemBundle};

        std::vector<MasterData> vecMasterData = {
            MasterData{400, 1.00, MasterData::Status::Normal},
            MasterData{401, 1.00, MasterData::Status::Normal},
            MasterData{402, 1.50, MasterData::Status::Normal} // covers both
        };

        WHEN("Selecting items for the model") {
            auto oResult = oSelector.selectBestItemsForModel(oModel, vecItems, vecMasterData);

            THEN("The bundle item is chosen once") {
                REQUIRE(oResult.complete);
                REQUIRE(oResult.items.size() == 1);
                REQUIRE(oResult.items[0].first == 402);
                REQUIRE(oResult.items[0].second == 1);
            }
        }
    }
}

SCENARIO("4. Incomplete coverage marks result as incomplete", "[best][incomplete]") {
    GIVEN("Model requires a brick that no item provides") {
        BestItemSelector oSelector;

        Brick oAvailableBrick = makeBrick(20, {4});
        Brick oMissingBrick = makeBrick(21, {5}); // no item provides
        Model oModel = makeModel({ oAvailableBrick, oMissingBrick });

        std::vector<Item> vecItems = {Item{500, {oAvailableBrick}}};

        std::vector<MasterData> vecMasterData = {
            MasterData{500, 1.00, MasterData::Status::Normal}
        };

        WHEN("Selecting items for the model") {
            auto oResult = oSelector.selectBestItemsForModel(oModel, vecItems, vecMasterData);

            THEN("Result is incomplete, but available item is still selected") {
                REQUIRE_FALSE(oResult.complete);
                REQUIRE(oResult.items.size() == 1);
                REQUIRE(oResult.items[0].first == 500);
                REQUIRE(oResult.items[0].second == 1);
            }
        }
    }
}

SCENARIO("5. Discontinued and invalid prices are excluded", "[best][filters]") {
    GIVEN("Some items are discontinued or have invalid prices") {
        BestItemSelector oSelector;

        Brick oRequiredBrick = makeBrick(30, {9});
        Model oModel = makeModel({ oRequiredBrick });

        std::vector<Item> vecItems = {
            Item{600, {oRequiredBrick}}, // discontinued
            Item{601, {oRequiredBrick}}, // negative price
            Item{602, {oRequiredBrick}}, // infinite price
            Item{603, {oRequiredBrick}}  // valid, expected
        };

        std::vector<MasterData> vecMasterData = {
            MasterData{600, 1.00, MasterData::Status::Discontinued},
            MasterData{601, -0.01, MasterData::Status::Normal},
            MasterData{602, std::numeric_limits<double>::infinity(), MasterData::Status::Normal},
            MasterData{603, 2.00, MasterData::Status::Normal}
        };

        WHEN("Selecting items for the model") {
            auto oResult = oSelector.selectBestItemsForModel(oModel, vecItems, vecMasterData);

            THEN("Only the valid item is chosen") {
                REQUIRE(oResult.complete);
                REQUIRE(oResult.items.size() == 1);
                REQUIRE(oResult.items[0].first == 603);
                REQUIRE(oResult.items[0].second == 1);
            }
        }
    }
}

SCENARIO("6. Quantity: same brick required multiple times yields multiple selections", "[best][quantity]") {
    GIVEN("Model requires the same brick twice, only one item exists to cover it") {
        BestItemSelector oSelector;

        Brick oRepeatedBrick = makeBrick(40, {2, 2});
        Model oModel = makeModel({oRepeatedBrick, oRepeatedBrick});

        Item oSingleBrickItem{ 700, {oRepeatedBrick} };
        std::vector<Item> vecItems = {oSingleBrickItem};

        std::vector<MasterData> vecMasterData = {
            MasterData{700, 1.00, MasterData::Status::Normal}
        };

        WHEN("Selecting items for the model") {
            auto oResult = oSelector.selectBestItemsForModel(oModel, vecItems, vecMasterData);

            THEN("The single item is chosen twice") {
                REQUIRE(oResult.complete);
                REQUIRE(oResult.items.size() == 1);
                REQUIRE(oResult.items[0].first == 700);
                REQUIRE(oResult.items[0].second == 2);
            }
        }
    }
}

SCENARIO("9. Missing MasterData excludes items", "[edge][filters]") {
    GIVEN("An item matches the required brick but has no MasterData entry") {
        BestItemSelector oSelector;

        Brick oRequiredBrick{ 101, {7} };
        Model oModel;
        oModel.addBrickToModel(oRequiredBrick);

        std::vector<Item> vecItems = {
            Item{1000, {oRequiredBrick}} // no MasterData entry
        };
        std::vector<MasterData> vecMasterData = { /* empty */ };

        WHEN("Selecting items for the model") {
            auto oResult = oSelector.selectBestItemsForModel(oModel, vecItems, vecMasterData);

            THEN("The item is ignored and result is incomplete") {
                REQUIRE_FALSE(oResult.complete);
                REQUIRE(oResult.items.empty());
            }
        }
    }
}

SCENARIO("8. Brick color order matters", "[bricks]") {
    GIVEN("Two bricks with the same shape but different color order") {
        BestItemSelector oSelector;

        Brick oRequiredBrick{ 200, {21, 1} };
        Brick oVariantBrick{ 200, {1, 21} }; // different brick due to order

        Model oModel;
        oModel.addBrickToModel(oRequiredBrick);

        Item oExactItem{ 1200, { oRequiredBrick } }; // exact match
        Item oVariantItem{ 1201, { oVariantBrick  } }; // different order

        std::vector<Item> vecItems = { oExactItem, oVariantItem };
        std::vector<MasterData> vecMasterData = {
            MasterData{1200, 1.00, MasterData::Status::Normal}, // expected
            MasterData{1201, 0.01, MasterData::Status::Normal}  // cheaper but wrong brick
        };

        WHEN("Selecting items for the model") {
            auto oResult = oSelector.selectBestItemsForModel(oModel, vecItems, vecMasterData);

            THEN("Only the exact match is selected, even if the variant is cheaper") {
                REQUIRE(oResult.complete);
                REQUIRE(oResult.items.size() == 1);
                REQUIRE(oResult.items[0].first == 1200);
                REQUIRE(oResult.items[0].second == 1);
            }
        }
    }
}

/* ---------------------------------------------------------------------------
   Future scenarios (documented, not active in this reduced suite)
---------------------------------------------------------------------------

SCENARIO("9. Incomplete coverage marks result as incomplete", "[incomplete]")
    // If some bricks in the model cannot be covered, `complete` is set to false but available items are still selected.

SCENARIO("10. Model with no bricks yields empty selection", "[edge]")
    // If the model requires no bricks, the result is complete and empty.

SCENARIO("11. Item with empty brick list is ignored", "[edge]")
    // Items that provide no bricks cannot contribute to covering the model.

SCENARIO("12. Equivalent items are compared by status/price, not brick order", "[bricks]")
    // Items with the same bricks in different order are treated as equivalent; chosen by status/price rules.

SCENARIO("13. Duplicate MasterData entries: last entry wins", "[md]")
// If multiple MasterData records exist for the same item, the last one overrides earlier ones.

*/