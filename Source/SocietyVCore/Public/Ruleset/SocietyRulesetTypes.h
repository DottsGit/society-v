#pragma once

#include "CoreMinimal.h"
#include "SocietyRulesetTypes.generated.h"

UENUM(BlueprintType)
enum class ETerrainType : uint8
{
	Ocean,
	Coast,
	Grassland,
	Plains,
	Desert,
	Tundra,
	Snow
};

UENUM(BlueprintType)
enum class EPlotElevation : uint8
{
	Water,
	Flat,
	Hill,
	Mountain
};

UENUM(BlueprintType)
enum class EFeatureType : uint8
{
	None,
	Forest,
	Jungle,
	Marsh,
	FloodPlains,
	Oasis,
	Ice
};

UENUM(BlueprintType)
enum class EResourceCategory : uint8
{
	None,
	Bonus,
	Luxury,
	Strategic
};

UENUM(BlueprintType)
enum class EUnitDomain : uint8
{
	Land,
	Sea,
	Air
};

UENUM(BlueprintType)
enum class EUnitCombatClass : uint8
{
	Civilian,
	Recon,
	Melee,
	Archery,
	Mounted,
	MountedRanged,
	Siege,
	NavalMelee,
	NavalRanged,
	Armor,
	Helicopter,
	Air
};

UENUM(BlueprintType)
enum class ETurnMode : uint8
{
	Simultaneous,
	Hybrid,
	Sequential
};

UENUM(BlueprintType)
enum class EGameSpeed : uint8
{
	Quick,
	Standard,
	Epic,
	Marathon
};

UENUM(BlueprintType)
enum class ETileVisibility : uint8
{
	Unexplored = 0,
	Explored = 1,
	Visible = 2
};

UENUM(BlueprintType)
enum class EProductionKind : uint8
{
	None,
	Unit,
	Building,
	Wonder
};

UENUM(BlueprintType)
enum class ECityFocus : uint8
{
	Default,
	Food,
	Production,
	Gold,
	Science,
	Culture,
	Faith
};

UENUM(BlueprintType)
enum class ESpecialistType : uint8
{
	None,
	Scientist,
	Engineer,
	Merchant,
	Writer,
	Artist,
	Musician
};

UENUM(BlueprintType)
enum class ECityStateType : uint8
{
	Cultured,
	Maritime,
	Mercantile,
	Militaristic,
	Religious
};

UENUM(BlueprintType)
enum class ECityStatePersonality : uint8
{
	Friendly,
	Neutral,
	Hostile,
	Irrational,
	Impoverished
};

UENUM(BlueprintType)
enum class ECityStateQuestType : uint8
{
	None,
	ClearBarbCamp,
	ConnectResource,
	SendTradeRoute,
	ConstructWonder,
	GenerateGreatPerson
};

UENUM(BlueprintType)
enum class ESocietyCommandType : uint8
{
	MoveUnit,
	AttackHex,
	FoundCity,
	SetCityProduction,
	SetResearch,
	BuildImprovement,
	FortifyUnit,
	SkipUnit,
	DeclareWar,
	OfferPeace,
	EndTurn,
	UnreadyTurn,
	PurchaseWithGold,
	CityBombard,
	AdoptPolicy,
	BuyTile,
	ToggleWorkTile,
	SetCityFocus,
	AssignSpecialist,
	AdoptIdeology,
	ChooseBelief,
	PurchaseWithFaith,
	EstablishTradeRoute,
	ActivateGreatPerson,
	GiftCityStateGold,
	DemandCityStateTribute,
	PledgeProtectCityState
};

UENUM(BlueprintType)
enum class ESocietyCommandResult : uint8
{
	Success,
	InvalidPlayer,
	NotYourTurn,
	InvalidUnit,
	InvalidCity,
	InvalidTarget,
	InsufficientMovement,
	BlockedBy1UPT,
	TooCloseToCity,
	TechNotAvailable,
	MissingResource,
	AlreadyAtWar,
	NotAtWar,
	RulesetError
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FYieldBundle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yields")
	int32 Food = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yields")
	int32 Production = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yields")
	int32 Gold = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yields")
	int32 Science = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yields")
	int32 Culture = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yields")
	int32 Faith = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yields")
	int32 Happiness = 0;

	FYieldBundle& operator+=(const FYieldBundle& Other)
	{
		Food += Other.Food;
		Production += Other.Production;
		Gold += Other.Gold;
		Science += Other.Science;
		Culture += Other.Culture;
		Faith += Other.Faith;
		Happiness += Other.Happiness;
		return *this;
	}

	FYieldBundle operator+(const FYieldBundle& Other) const
	{
		FYieldBundle Out = *this;
		Out += Other;
		return Out;
	}

	int32 TotalScore() const
	{
		return Food * 3 + Production * 3 + Gold * 1 + Science * 3 + Culture * 2 + Faith * 2;
	}
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FResourceDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EResourceCategory Category = EResourceCategory::Bonus;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FYieldBundle BaseYield;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FYieldBundle ImprovedYield;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName RequiredImprovement;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName RevealTech;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bWaterOnly = false;
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FTechDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Era;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CostQuick = 25;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GridX = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GridY = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FName> Prerequisites;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bUnlocksEmbarkation = false;
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FUnitDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName UnitClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EUnitDomain Domain = EUnitDomain::Land;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EUnitCombatClass CombatClass = EUnitCombatClass::Melee;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ProductionCostQuick = 26;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CombatStrength = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 RangedStrength = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Range = 0;

	/** Movement points in whole points (simulation stores 60x fixed-point subpoints). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxMoves = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SightRange = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName PrereqTech;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName RequiredResource;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bCanFoundCity = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bCanBuildImprovements = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIgnoresTerrainCost = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIndirectFire = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bMoveAfterAttack = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bNoCitySetupRequired = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 VsCityBonusPercent = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 VsMountedBonusPercent = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 FortifyHealBonus = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bFearedAura = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bCanBuildRoads = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName CivilizationRestriction;
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FImprovementDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName CivilizationRestriction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName PrereqTech;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName TerrainRule = TEXT("AnyLand");

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FYieldBundle Yields;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 DefenseBonusPct = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Description;
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FBuildingDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName BuildingClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ProductionCostQuick = 26;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GoldMaintenance = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName PrereqTech;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsWorldWonder = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bRequiresCoast = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bRequiresMountain = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bRequiresDesert = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bRequiresRiver = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName WonderPlacementRule = TEXT("Standard"); // Standard, Mountain, Coast, Desert, River, Hill, Forest

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName WonderVisualStyle = TEXT("Library"); // Pyramid, Stonehenge, Library, Colossus, MountainCitadel, Dome, Tower

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FYieldBundle FlatYields;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CityDefenseBonus = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CityHPBonus = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SciencePerTwoPop = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SciencePct = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GoldPct = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ProdPct = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CulturePct = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 FoodCarryoverPct = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GreatPersonRatePct = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ESpecialistType SpecialistType = ESpecialistType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SpecialistSlots = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bFaithPurchasable = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName CivilizationRestriction;
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FPolicyDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName BranchId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Tier = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName PrereqPolicy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CapitalCulture = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CapitalFood = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CapitalGold = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CapitalScience = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 FoodPerCity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ProdPerCity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GoldPerCity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SciencePerCity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CulturePerCity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 FaithPerCity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Happiness = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 HappinessPerCity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 WonderProdPct = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SciencePct = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SciencePerSpecialist = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GrowthPct = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GPRatePct = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CombatBonusPct = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TradeGoldBonus = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bFreeWorker = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bFreeSettler = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bTriggerGoldenAge = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName FreeGreatPerson;
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FPolicyBranchDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Era;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsIdeology = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString OpenerDescription;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString FinisherDescription;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FName> PolicyIds;
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FBeliefDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Category; // Pantheon, Founder, Follower, Enhancer

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 FoodPerCity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ProdPerCity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GoldPerCity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SciencePerCity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CulturePerCity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 FaithPerCity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CapitalAll = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Happiness = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CombatBonusPct = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName UnlocksBuilding;
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FCivilizationDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString LeaderName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString TraitName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString TraitDescription;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor PrimaryColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor SecondaryColor = FLinearColor::Black;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FString> CityNames;

	// Lekmod v35.4 structured trait modifiers
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CapitalBuildingProdBonusPercent = 0; // Rome: +25%

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 WonderProdBonusPercent = 0; // Egypt: +15% in Lekmod

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bCanCrossMountains = false; // Carthage: from turn 0 in Lekmod

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bFreeHarborCoastal = false; // Carthage

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GoldenAgeDurationBonusPercent = 0; // Persia: +50%

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GoldenAgeMoveBonus = 0; // Persia: +1 MP

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName FreeGreatScientistTech; // Babylon: Philosophy in Lekmod

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GreatScientistRateBonusPercent = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GreatPersonRateBonusPercent = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ExtraSight = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TilePurchaseDiscountPercent = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ExtraNavalMove = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MountedMoveBonus = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SciencePerSpecialist = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CombatBonusVsLarger = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CombatBonusPercent = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 FriendlyCombatBonusPercent = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CultureFromKillsPercent = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bDoubleStrategicResources = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 StrategicProdBonus = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 PastureProdBonus = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ForestProdBonus = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ExtraTradeRouteGold = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ExtraTradeRoutes = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 FreeCulturePerCity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ExtraCapitalFood = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ExtraCapitalFaith = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ExtraFaithFromForest = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 UnitMaintenanceDiscountPercent = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ExtraHappiness = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ExtraGoldPerTurn = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIgnoreHillCost = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bFightFullStrengthDamaged = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bFreePolicyPerEra = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bEarlyEmbarkation = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bExtraTerritoryOnFound = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bTripleCampGold = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName StartingTech;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString StartBias;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MountainFood = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MountainProd = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MountainGold = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MountainFaith = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 DesertBonusYield = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TundraBonusYield = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 RiverBonusYield = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CoastBonusYield = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 LakeFood = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 LakeGold = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 FarmBonusYield = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MineBonusYield = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ExtraCapitalScience = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ExtraCapitalProd = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 CityAttackBonusPercent = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ConqueredCityCulture = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ConqueredCityHappiness = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ConqueredCityProd = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bHealEmbarked = false;
};

USTRUCT(BlueprintType)
struct SOCIETYVCORE_API FGameOptions
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ETurnMode TurnMode = ETurnMode::Simultaneous;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EGameSpeed GameSpeed = EGameSpeed::Quick;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TurnTimerSeconds = 90;

	/** Lekmod v35.4: pop loss & building destruction on capture happen at most once/turn until Modern Era. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bNoDestructiveRecapture = true;

	/** Lekmod: randomizes between-turn resolution order across players so wonders don't favor slot 0. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bRandomizedPlayerActivationOrder = true;

	/** Lekmod: spoils of war science scaling vs full tech steal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bScaledSpoilsOfWar = false;

	/** Lekmod: restricts paradrops/interception in second half of turn timer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bFastHand = true;

	/** Lekmod: removes cap on number of players founding religions. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bAllPlayersCanFoundReligions = true;

	/** Lekmap v6.3: remove coastal mountains by default. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bRemoveCoastalMountains = true;
};
