/**
 * @file    bestItem.h
 * @brief   Declarations for Brick, Item, MasterData, Model and BestItemSelector classes.
 *
 * @details
 *   Provides the core data structures and selection logic for determining the
 *   optimal set of Items from ItemList and MasterData, based on Model requirements
 *   and business rules (status, price).
 *
 * @date    2025-09-19
 * @author  Andrei Bogdan
 */

#pragma once
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <map>

/**
 * @brief Represents a brick.
 * A Brick has a shape ID and an ordered list of color codes.
 * Note: The order of color codes matters (e.g., {21, 1} != {1, 21}).
 */
class Brick
{
public:
    /**
     * @brief Constructor.
     *
     * @param nShapeId       Shape identifier for this brick.
     * @param vecColorCodes  Ordered list of integer color codes.
     */
    Brick(int nShapeId, std::vector<int> vecColorCodes);

    /**
     * @brief Get the shape identifier.
     *
     * @return Integer shape ID of the brick.
     */
    int getShapeId() const noexcept;

    /**
     * @brief Get the list of color codes.
     *
     * @return const reference to the vector of color codes.
     */
    const std::vector<int>& getColorCodes() const noexcept;

    /**
     * @brief Equality operator.
     *
     * @param other   Another Brick to compare against.
     *
     * @return true if both shape ID and color codes match.
     */
    bool operator==(const Brick& other) const noexcept;

    /**
     * @brief Inequality operator.
     *
     * @param other   Another Brick to compare against.
     *
     * @return true if shape ID or color codes differ.
     */
    bool operator!=(const Brick& other) const noexcept;

    /**
     * @brief Strict ordering for sorting and ordered containers.
     * 
     * @param other Brick to compare against.
     * 
     * @return true if this Brick precedes other (by shapeId, then colors).
     */
    bool operator<(const Brick& other) const;

private:
    int m_nShapeId;                    /**< Shape ID of the brick. */
    std::vector<int> m_vecColorCodes;  /**< Ordered list of color codes (order matters). */
};

/**
 * @brief Represents an Item as used by the model designer.
 */
class Item
{
public:
    /**
     * @brief Constructor.
     *
     * @param nItemId     Unique identifier of the Item.
     * @param vecBricks   Collection of Bricks (order does not matter).
     */
    Item(int nItemId, std::vector<Brick> vecBricks);

    /**
     * @brief Get the Item identifier.
     *
     * @return Integer ID of the Item.
     */
    int getItemId() const noexcept;

    /**
     * @brief Get the list of bricks in this Item.
     *
     * @return const reference to the vector of Bricks.
     */
    const std::vector<Brick>& getBricksList() const noexcept;

    /**
     * @brief Check if this Item contains a specific Brick.
     *
     * @param oBrick The Brick to search for.
     * 
     * @return true if the Brick is present, false otherwise.
     */
    bool containsBrick(const Brick& oBrick) const;

    /**
     * @brief Check if 'this' Item has the same Bricks as another Item, regardless of order.
     *
     * @param oOtherItem Another Item to compare against.
     * 
     * @return true if both Items contain exactly the same Bricks.
     */
    bool equivalentByBricks(const Item& oOtherItem) const;

private:
    int m_nItemId;                  /**< Unique identifier of the Item. */
    std::vector<Brick> m_vecBricks; /**< Collection of Bricks in this Item (order irrelevant). */
};

/**
 * @brief Master data record for an Item.
 * Holds attributes used by selection: the ‘item identifier’, a price, and a status.
 */
class MasterData
{
public:
    /**
     * @brief Enum representing the lifecycle status of an Item.
     */
    enum class Status {
        Discontinued = 0, /**< No longer available. */
        Outgoing,         /**< Phasing out. */
        Novelty,          /**< Recently introduced. */
        Normal            /**< Regular production. */
    };

    /**
     * @brief Constructor.
     *
     * @param nItemId  Item identifier (foreign key to Item).
     * @param dPrice   Price from catalog (must be >= 0 and finite to be eligible).
     * @param eStatus  Lifecycle status.
     */
    MasterData(int nItemId, double dPrice, Status eStatus);

    /**
     * @brief Get the item identifier that this master data record refers to.
     *
     * @return Integer item ID.
     */
    int getItemId() const noexcept;

    /**
     * @brief Get the catalog price defined for this item.
     *
     * @return Double representing the catalog price.
     */
    double getPrice() const noexcept;

    /**
     * @brief Get the lifecycle status of this item.
     *
     * @return Status enum value for this item.
     */
    Status getStatus() const noexcept;

private:
    int m_nItemId;     /**< Item identifier (joins with Item). */
    double m_dPrice;   /**< Price (selection uses lower-is-better). */
    Status m_eStatus;  /**< Lifecycle status. */
};

/**
 * @brief Represents a digital model composed of bricks placed in 3D space.
 * 
 * Position data is optional for the selection algorithm, but kept for extensibility.
 * The selector uses only the multiset of required bricks.
 */
class Model {
public:
    /**
     * @brief Minimal positional info for a Brick inside a Model.
     */
    struct Position
    {
        double dX {0}, dY {0}, dZ {0}; /**< X, Y and Z position inside the 3D model. */
    };

    /**
     * @brief Entry representing a Brick instance in the Model.
     */
    struct ModelEntry
    {
        Brick oBrick;           /**< Brick entry. */
        Position oPosition{};   /**< Brick's position inside the model. */
    };

public:
    /**
     * @brief Construct an empty Model.
     */
    Model();

    /**
     * @brief Construct a Model with entries.
     * 
     * @param lstModelEntries Vector of brick entries.
     */
    explicit Model(std::vector<ModelEntry> lstModelEntries);

    /**
     * @brief Access entries in the Model.
     * 
     * @return Const reference to vector of entries.
     */
    const std::vector<ModelEntry>& entries() const noexcept;

    /**
     * @brief Build a multiset of required bricks (Brick + count).
     * 
     * @return Map from Brick to count.
     */
    std::map<Brick, int> getRequiredBricks() const;

    /**
     * @brief Add a brick entry to the Model.
     * 
     * @param oBrick    Brick to add.
     * @param oPosition Optional position (default zero).
     */
    void addBrickToModel(const Brick& oBrick, const Position& oPosition = {});

private:
    std::vector<ModelEntry> m_oModelEntries;
};

/**
 * @brief Selector class that applies business rules to choose the "best" Item
 * using both datasets: an Item list and a MasterData list.
 * Rules:
 *   1. Exclude Discontinued Items.
 *   2. Prefer higher status (Novelty > Normal > Outgoing).
 *   3. If tied on status, prefer lower price.
 *   4. Ignore invalid prices (negative or non-finite).
 * 
 * * Greedy approach:
 *   1. Repeatedly pick a target Brick still required by the Model (prefer one with the fewest candidate Items).
 *   2. From Items that contain that Brick, pick the best by the rules above.
 *   3. Add one unit of that Item and decrement the required counts for each Brick it provides.
 *   4. Repeat until all Bricks are covered or no candidate can cover a remaining Brick.
 */

class BestItemSelector
{
public:
    /**
     * @brief Result of selecting Items for a Model.
     */
    struct SelectionResult
    {
        std::vector<std::pair<int, int>> items; /**<  (itemId, quantity) */
        bool complete{ true };                  /**<  true if all model Bricks were covered */
    };

    /**
     * @brief Select Items to cover a Model optimally.
     *
     * @param oModel         Model with required bricks.
     * @param vecItems       Candidate Items from Catalog.
     * @param vecMasterData  MasterData records.
     * 
     * @return SelectionResult with chosen items and completeness flag.
     */
    SelectionResult selectBestItemsForModel (
        const Model& oModel,
        const std::vector<Item>& vecItems,
        const std::vector<MasterData>& vecMasterData) const;

private:
    /* -------- Helper types -------- */
    using RequiredMap = std::map<Brick, int>;
    using BrickIndex = std::map<Brick, std::vector<const Item*>>;
    using MasterDataMap = std::map<int, const MasterData*>;

    /**
     * @brief Build a fast lookup for MasterData by itemId (last entry wins on duplicates).
     * 
     * @param vecMasterData  MasterData list.
     * 
     * @return Map mapMasterDataById -> MasterData*.
     */
    MasterDataMap buildMasterDataById(const std::vector<MasterData>& vecMasterData) const;

    /**
     * @brief Filter Items that are eligible for selection.
     *
     * Excludes items without MasterData, with Discontinued status, or with invalid price (negative or non-finite).
     *
     * @param vecItems           All candidate Items.
     * @param mapMasterDataById  Lookup itemId -> MasterData*.
     * 
     * @return Vector of pointers to eligible Items.
     */
    std::vector<const Item*> filterValidItems(
        const std::vector<Item>& vecItems,
        const MasterDataMap& mapMasterDataById) const;

    /**
     * @brief Build reverse index from Brick to Items that contain it.
     * 
     * @param vecValidItems Eligible Items.
     * 
     * @return Map mapItemsByBrick -> vector of Items that provide that Brick.
     */
    BrickIndex buildBrickIndex(const std::vector<const Item*>& vecValidItems) const;

    /**
     * @brief Check if there remain any bricks with positive required count.
     * 
     * @param mapRequiredBricksCounts Map of required bricks and their remaining counts.
     * 
     * @return true if at least one brick still needed.
     */
    bool bricksRemaining(const RequiredMap& mapRequiredBricksCounts) const;

    /**
     * @brief Choose the next target Brick to cover (fewest options heuristic).
     *
     * Skips bricks that currently have zero candidate Items, to allow partial progress on coverable bricks.
     *
     * @param mapRequiredBricksCounts  Map of required bricks and remaining counts.
     * @param mapItemsByBrick          Reverse index Brick -> Items.
     * 
     * @return Pointer to the chosen Brick key in mapRequiredBricksCounts, or nullptr if none coverable.
     */
    const Brick* chooseTargetBrick(const RequiredMap& mapRequiredBricksCounts, const BrickIndex& mapItemsByBrick) const;

    /**
     * @brief Count how many currently-required bricks an Item would cover if selected now.
     * 
     * @param oItem                    Candidate Item.
     * @param mapRequiredBricksCounts  Map of required bricks and remaining counts.
     * 
     * @return Number of bricks (positions) covered by this Item at this moment.
     */
    int countCoverage(const Item* item, const RequiredMap& mapRequiredBricksCounts) const;

    /**
     * @brief Compare two Items by business rules (no coverage considered here).
     *
     * Priority: Status (enum descending: Normal > Novelty > Outgoing), then Price (ascending).
     *
     * @param oItemA             First Item.
     * @param oItemB             Second Item.
     * @param mapMasterDataById  Lookup itemId -> MasterData*.
     * 
     * @return true if oItemA is strictly better than oItemB by business rules.
     */
    bool isBetterByBusiness(const Item* oItemA, const Item* oItemB, const MasterDataMap& mapMasterDataById) const;
};