#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Ruleset/SocietyRulesetTypes.h"
#include "SocietyRuleset.generated.h"

/**
 * Data-driven Civ V BNW + Lekmod v35.4 ruleset database.
 * Loads JSON definitions from Content/Data/Ruleset/ and computes a deterministic hash
 * so server & clients validate exact ruleset parity on lobby join.
 */
UCLASS(BlueprintType)
class SOCIETYVCORE_API USocietyRuleset : public UObject
{
	GENERATED_BODY()

public:
	/** Load ruleset JSON files from a directory (defaults to <ProjectContentDir>/Data/Ruleset). */
	bool LoadFromDirectory(const FString& DirectoryPath, FString& OutError);

	/** Load using default project Content/Data/Ruleset directory. */
	bool LoadDefaultRuleset(FString& OutError);

	/** Populate minimal fallback data in memory (used only if JSON directory is missing in tests). */
	void LoadBuiltInFallback();

	const FString& GetRulesetVersion() const { return RulesetVersion; }
	const FString& GetRulesetHash() const { return RulesetHash; }

	// Lekmod core constants
	int32 GetFlatlandCityMinFood() const { return FlatlandCityMinFood; }
	int32 GetFlatlandCityMinProd() const { return FlatlandCityMinProd; }
	int32 GetHillCityMinFood() const { return HillCityMinFood; }
	int32 GetHillCityMinProd() const { return HillCityMinProd; }
	int32 GetMaxLakeTiles() const { return MaxLakeTiles; }
	int32 GetMinCitySpacing() const { return MinCitySpacing; }
	int32 GetMovementDenominator() const { return MovementDenominator; }

	const FTechDef* FindTech(FName Id) const { return Techs.Find(Id); }
	const FUnitDef* FindUnit(FName Id) const { return Units.Find(Id); }
	const FBuildingDef* FindBuilding(FName Id) const { return Buildings.Find(Id); }
	const FResourceDef* FindResource(FName Id) const { return Resources.Find(Id); }
	const FCivilizationDef* FindCivilization(FName Id) const { return Civilizations.Find(Id); }
	const FPolicyDef* FindPolicy(FName Id) const { return Policies.Find(Id); }
	const FPolicyBranchDef* FindPolicyBranch(FName Id) const { return PolicyBranches.Find(Id); }
	const FBeliefDef* FindBelief(FName Id) const { return Beliefs.Find(Id); }
	const FImprovementDef* FindImprovement(FName Id) const { return Improvements.Find(Id); }
	const FImprovementDef* FindUniqueImprovementForCiv(FName CivId) const;

	/** Resolve Civilization-specific UU replacing a base UnitClass (e.g. Spearman -> Hoplite for Greece). */
	const FUnitDef* ResolveUnitForCiv(FName UnitClass, FName CivId) const;

	/** Resolve Civilization-specific UB replacing a base BuildingClass (e.g. Walls -> Walls of Babylon). */
	const FBuildingDef* ResolveBuildingForCiv(FName BuildingClass, FName CivId) const;

	const TMap<FName, FTechDef>& GetAllTechs() const { return Techs; }
	const TMap<FName, FUnitDef>& GetAllUnits() const { return Units; }
	const TMap<FName, FBuildingDef>& GetAllBuildings() const { return Buildings; }
	const TMap<FName, FResourceDef>& GetAllResources() const { return Resources; }
	const TMap<FName, FCivilizationDef>& GetAllCivilizations() const { return Civilizations; }
	const TMap<FName, FPolicyDef>& GetAllPolicies() const { return Policies; }
	const TMap<FName, FPolicyBranchDef>& GetAllPolicyBranches() const { return PolicyBranches; }
	const TArray<FName>& GetOrderedPolicyBranchIds() const { return OrderedPolicyBranchIds; }
	const TMap<FName, FBeliefDef>& GetAllBeliefs() const { return Beliefs; }
	const TArray<FName>& GetOrderedBeliefIds() const { return OrderedBeliefIds; }
	const TMap<FName, FImprovementDef>& GetAllImprovements() const { return Improvements; }
	TArray<FName> GetOrderedCivilizationIds() const { return OrderedCivIds; }

	/** Scale a Quick-speed cost to the chosen game speed (Quick=100%, Standard=150%, Epic=225%, Marathon=450%). */
	int32 ScaleQuickCost(int32 QuickCost, EGameSpeed Speed) const;

private:
	FString RulesetVersion = TEXT("Lekmod-35.4-Slice");
	FString RulesetHash;

	// Lekmod v35.4 defaults
	int32 FlatlandCityMinFood = 3;
	int32 FlatlandCityMinProd = 1;
	int32 HillCityMinFood = 2;
	int32 HillCityMinProd = 2;
	int32 MaxLakeTiles = 5;
	int32 MinCitySpacing = 4; // 3 empty tiles between cities
	int32 MovementDenominator = 60;

	TMap<FName, FTechDef> Techs;
	TMap<FName, FUnitDef> Units;
	TMap<FName, FBuildingDef> Buildings;
	TMap<FName, FResourceDef> Resources;
	TMap<FName, FCivilizationDef> Civilizations;
	TArray<FName> OrderedCivIds;
	TMap<FName, FPolicyDef> Policies;
	TMap<FName, FPolicyBranchDef> PolicyBranches;
	TArray<FName> OrderedPolicyBranchIds;
	TMap<FName, FBeliefDef> Beliefs;
	TArray<FName> OrderedBeliefIds;
	TMap<FName, FImprovementDef> Improvements;

	void ComputeHashFromPayload(const FString& CombinedText);
};
