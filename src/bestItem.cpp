/**
 * @file    bestItem.cpp
 * @brief   Implementation of Brick, Item, MasterData, Model and BestItemSelector.
 *
 * @details
 *   Implements the core data structures and the selection logic that computes
 *   an optimal set of Items from ItemList and MasterData, based on Model requirements
 *   and business rules (status, price, tie-break by ID).
 *
 * @date    2025-09-19
 * @author  Andrei Bogdan
 */

#include "bestItem.h"
#include <cmath>
#include <float.h>

Brick::Brick(int nShapeId, std::vector<int> vecColorCodes)
    : m_nShapeId(nShapeId),
      m_vecColorCodes(std::move(vecColorCodes))
{
}

int Brick::getShapeId() const noexcept
{
    return m_nShapeId;
}

const std::vector<int>& Brick::getColorCodes() const noexcept
{
    return m_vecColorCodes;
}

bool Brick::operator==(const Brick& other) const noexcept
{
    return (m_nShapeId == other.m_nShapeId) &&
           (m_vecColorCodes == other.m_vecColorCodes);
}

bool Brick::operator!=(const Brick& other) const noexcept
{
    return !(*this == other);
}

bool Brick::operator<(const Brick& other) const
{
    if (m_nShapeId != other.m_nShapeId)
    {
        return m_nShapeId < other.m_nShapeId;
    }
    return m_vecColorCodes < other.m_vecColorCodes;
}

Item::Item(int nItemId, std::vector<Brick> vecBricks)
    : m_nItemId(nItemId),
      m_vecBricks(std::move(vecBricks))
{
}

int Item::getItemId() const noexcept
{
    return m_nItemId;
}

const std::vector<Brick>& Item::getBricksList() const noexcept
{
    return m_vecBricks;
}

bool Item::containsBrick(const Brick& oBrick) const
{
    return std::find(m_vecBricks.begin(), m_vecBricks.end(), oBrick) != m_vecBricks.end();
}

bool Item::equivalentByBricks(const Item& oOtherItem) const
{
    if (m_vecBricks.size() != oOtherItem.m_vecBricks.size())
    {
        return false;
    }

    std::vector<Brick> oBricksListA = m_vecBricks;
    std::vector<Brick> oBricksListB = oOtherItem.m_vecBricks;

    std::sort(oBricksListA.begin(), oBricksListA.end());
    std::sort(oBricksListB.begin(), oBricksListB.end());

    return oBricksListA == oBricksListB;
}

MasterData::MasterData(int nItemId, double dPrice, Status eStatus)
    : m_nItemId(nItemId),
      m_dPrice(dPrice),
      m_eStatus(eStatus)
{
}

int MasterData::getItemId() const noexcept
{
    return m_nItemId;
}

double MasterData::getPrice() const noexcept
{
    return m_dPrice;
}

MasterData::Status MasterData::getStatus() const noexcept
{
    return m_eStatus;
}

Model::Model() = default;

Model::Model(std::vector<ModelEntry> lstModelEntries)
    : m_oModelEntries(std::move(lstModelEntries))
{
}

const std::vector<Model::ModelEntry>& Model::entries() const noexcept
{
    return m_oModelEntries;
}

std::map<Brick, int> Model::getRequiredBricks() const
{
    std::map<Brick, int> mapRequiredBricks;
    for (const auto& oEntry : m_oModelEntries)
    {
        mapRequiredBricks[oEntry.oBrick]++; // count occurrences
    }
    return mapRequiredBricks;
}

void Model::addBrickToModel(const Brick & oBrick, const Position& oPosition)
{
    m_oModelEntries.push_back({ oBrick, oPosition });
}

BestItemSelector::MasterDataMap BestItemSelector::buildMasterDataById(const std::vector<MasterData>& vecMasterData) const
{
    MasterDataMap mapMasterDataById;
    for (const auto& oMasterData : vecMasterData)
    {
        // “last wins” if duplicates
        mapMasterDataById[oMasterData.getItemId()] = &oMasterData;
    }

    return mapMasterDataById;
}

std::vector<const Item*> BestItemSelector::filterValidItems(
    const std::vector<Item>& vecItems,
    const MasterDataMap& mapMasterDataById) const
{
    std::vector<const Item*> vecValidItems;
    vecValidItems.reserve(vecItems.size());
    for (const auto& oItem : vecItems)
    {
        auto oMapElem = mapMasterDataById.find(oItem.getItemId());
        if (oMapElem == mapMasterDataById.end())
        {
            // no master data for an item -> invalid
            continue;
        }

        const MasterData* oMasterData = oMapElem->second;
        if (oMasterData->getStatus() == MasterData::Status::Discontinued)
        {
            // discontinued -> invalid
            continue;
        }

        const double dPrice = oMasterData->getPrice();
        if (!(dPrice >= 0.0))
        {
            // negative -> invalid
            continue;
        }
        if (!(dPrice < std::numeric_limits<double>::infinity()))
        {
            // infinite -> invalid
            continue;
        }

        vecValidItems.push_back(&oItem);
    }

    return vecValidItems;
}

BestItemSelector::BrickIndex BestItemSelector::buildBrickIndex(const std::vector<const Item*>& vecValidItems) const
{
    BrickIndex mapItemsByBrick;
    for (const Item* oValidItemsElem : vecValidItems)
    {
        for (const auto& oBrick : oValidItemsElem->getBricksList())
        {
            mapItemsByBrick[oBrick].push_back(oValidItemsElem);
        }
    }

    return mapItemsByBrick;
}

bool BestItemSelector::bricksRemaining(const RequiredMap& mapRequiredBricksCounts) const
{
    for (const auto& oRequiredBricksCountsElem : mapRequiredBricksCounts)
    {
        // if the brick count is greater than 0 we still need that brick
        if (oRequiredBricksCountsElem.second > 0)
        {
            return true;
        }
    }
    return false;
}

const Brick* BestItemSelector::chooseTargetBrick(
    const RequiredMap& mapRequiredBricksCounts,
    const BrickIndex& mapItemsByBrick) const
{
    const Brick* oBestBrick = nullptr;
    std::size_t nBestOptions = std::numeric_limits<std::size_t>::max();
    for (auto& oRequiredBricksCountsElem : mapRequiredBricksCounts)
    {
        if (oRequiredBricksCountsElem.second <= 0)
        {
            // do not considerate bricks which don't have a positive count
            continue;
        }
        auto oItemsByBrickElem = mapItemsByBrick.find(oRequiredBricksCountsElem.first);
        std::size_t nOptions = (oItemsByBrickElem == mapItemsByBrick.end()) ? 0u : oItemsByBrickElem->second.size();
        if (nOptions == 0u)
        {
            // skip impossible targets
            continue;
        }
        if (nOptions < nBestOptions)
        {
            nBestOptions = nOptions;
            oBestBrick = &oRequiredBricksCountsElem.first;
        }
    }

    // If all remaining bricks have zero options, return nullptr.
    return oBestBrick;
}

int BestItemSelector::countCoverage(const Item* oItem, const RequiredMap& mapRequiredBricksCounts) const
{
    int nCovered = 0;
    for (const auto& oBrick : oItem->getBricksList())
    {
        auto itNeed = mapRequiredBricksCounts.find(oBrick);
        if (itNeed != mapRequiredBricksCounts.end() && itNeed->second > 0)
        {
            nCovered++;
        }
    }

    return nCovered;
}

bool BestItemSelector::isBetterByBusiness(
    const Item* oItemA, 
    const Item* oItemB,
    const MasterDataMap& mapMasterDataById) const
{
    const MasterData* oMasterDataA = mapMasterDataById.at(oItemA->getItemId());
    const MasterData* oMasterDataB = mapMasterDataById.at(oItemB->getItemId());

    // Status: higher enum = better (Normal > Novelty > Outgoing)
    if (oMasterDataA->getStatus() != oMasterDataB->getStatus())
    {
        return oMasterDataA->getStatus() > oMasterDataB->getStatus();
    }

    // Price: lower is better
    if (oMasterDataA->getPrice() != oMasterDataB->getPrice())
    {
        return oMasterDataA->getPrice() < oMasterDataB->getPrice();
    }

    return true;
}

BestItemSelector::SelectionResult BestItemSelector::selectBestItemsForModel(
    const Model& oModel,
    const std::vector<Item>& vecItems,
    const std::vector<MasterData>& vecMasterData) const
{
    // Lookups and eligibility filtering
    MasterDataMap mapMasterDataById = buildMasterDataById(vecMasterData);
    std::vector<const Item*> vecValidItems = filterValidItems(vecItems, mapMasterDataById);

    // Requirements and reverse index
    RequiredMap mapRequiredBricksCounts = oModel.getRequiredBricks();
    BrickIndex  mapItemsByBrick = buildBrickIndex(vecValidItems);


    std::unordered_map<int, int> mSelectionCounts; // itemId, quantity

    // Main greedy loop:
    //  While there are Bricks still needed,
    //  pick the best Item that can cover at least one of them.
    while (bricksRemaining(mapRequiredBricksCounts))
    {
        const Brick* target = chooseTargetBrick(mapRequiredBricksCounts, mapItemsByBrick);
        if (!target)
        {
            // if no coverable target remains, just break.
            // We will compute completeness after the loop based on remaining needs.
            break;
        }

        auto oFoundItemsByBrickElem = mapItemsByBrick.find(*target);
        if (oFoundItemsByBrickElem == mapItemsByBrick.end() || oFoundItemsByBrickElem->second.empty())
        {
            // no item can cover the target brick
            break;
        }

        // Pick best candidate that covers the MOST newly required bricks.
        // If tied on coverage, fall back to business rules (status DESC, price ASC).
        const Item* oBestItem = nullptr;
        int nBestNewlyCovered = -1;

        for (const Item* oCandItem : oFoundItemsByBrickElem->second)
        {
            const int nNewly = countCoverage(oCandItem, mapRequiredBricksCounts);

            if (!oBestItem
                || nNewly > nBestNewlyCovered
                || (nNewly == nBestNewlyCovered && !isBetterByBusiness(oBestItem, oCandItem, mapMasterDataById)))
            {
                oBestItem = oCandItem;
                nBestNewlyCovered = nNewly;
            }
        }

        // Consume one unit of every Brick provided by the best Item
        for (const auto& oBrick : oBestItem->getBricksList())
        {
            auto oFoundRequiredBricksCountsElem = mapRequiredBricksCounts.find(oBrick);
            if (oFoundRequiredBricksCountsElem != mapRequiredBricksCounts.end() && oFoundRequiredBricksCountsElem->second > 0)
            {
                oFoundRequiredBricksCountsElem->second--;
            }
        }
        mSelectionCounts[oBestItem->getItemId()]++;
    }

    // Build result
    SelectionResult oSelectionResult;
    oSelectionResult.items.reserve(mSelectionCounts.size());
    for (auto& oSelectionCountsElem : mSelectionCounts)
    {
        oSelectionResult.items.emplace_back(oSelectionCountsElem.first, oSelectionCountsElem.second);
    }

    oSelectionResult.complete = !bricksRemaining(mapRequiredBricksCounts);

    return oSelectionResult;
}