#include "Ruleset/SocietyRuleset.h"
#include "SocietyVCoreModule.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	FYieldBundle ParseYieldObject(const TSharedPtr<FJsonObject>& Obj)
	{
		FYieldBundle Out;
		if (!Obj.IsValid())
		{
			return Out;
		}
		Obj->TryGetNumberField(TEXT("food"), Out.Food);
		Obj->TryGetNumberField(TEXT("production"), Out.Production);
		Obj->TryGetNumberField(TEXT("gold"), Out.Gold);
		Obj->TryGetNumberField(TEXT("science"), Out.Science);
		Obj->TryGetNumberField(TEXT("culture"), Out.Culture);
		Obj->TryGetNumberField(TEXT("faith"), Out.Faith);
		Obj->TryGetNumberField(TEXT("happiness"), Out.Happiness);
		return Out;
	}

	FLinearColor ParseHexColor(const FString& Hex, const FLinearColor& DefaultColor)
	{
		if (Hex.IsEmpty())
		{
			return DefaultColor;
		}
		const FColor SRGB = FColor::FromHex(Hex);
		return FLinearColor::FromSRGBColor(SRGB);
	}

	EUnitDomain ParseDomain(const FString& Str)
	{
		if (Str.Equals(TEXT("Sea"), ESearchCase::IgnoreCase)) return EUnitDomain::Sea;
		if (Str.Equals(TEXT("Air"), ESearchCase::IgnoreCase)) return EUnitDomain::Air;
		return EUnitDomain::Land;
	}

	EUnitCombatClass ParseCombatClass(const FString& Str)
	{
		if (Str.Equals(TEXT("Civilian"), ESearchCase::IgnoreCase)) return EUnitCombatClass::Civilian;
		if (Str.Equals(TEXT("Recon"), ESearchCase::IgnoreCase)) return EUnitCombatClass::Recon;
		if (Str.Equals(TEXT("Archery"), ESearchCase::IgnoreCase)) return EUnitCombatClass::Archery;
		if (Str.Equals(TEXT("Mounted"), ESearchCase::IgnoreCase)) return EUnitCombatClass::Mounted;
		if (Str.Equals(TEXT("MountedRanged"), ESearchCase::IgnoreCase)) return EUnitCombatClass::MountedRanged;
		if (Str.Equals(TEXT("Siege"), ESearchCase::IgnoreCase)) return EUnitCombatClass::Siege;
		if (Str.Equals(TEXT("NavalMelee"), ESearchCase::IgnoreCase)) return EUnitCombatClass::NavalMelee;
		if (Str.Equals(TEXT("NavalRanged"), ESearchCase::IgnoreCase)) return EUnitCombatClass::NavalRanged;
		if (Str.Equals(TEXT("Armor"), ESearchCase::IgnoreCase)) return EUnitCombatClass::Armor;
		if (Str.Equals(TEXT("Helicopter"), ESearchCase::IgnoreCase)) return EUnitCombatClass::Helicopter;
		if (Str.Equals(TEXT("Air"), ESearchCase::IgnoreCase)) return EUnitCombatClass::Air;
		return EUnitCombatClass::Melee;
	}

	EResourceCategory ParseResourceCategory(const FString& Str)
	{
		if (Str.Equals(TEXT("Luxury"), ESearchCase::IgnoreCase)) return EResourceCategory::Luxury;
		if (Str.Equals(TEXT("Strategic"), ESearchCase::IgnoreCase)) return EResourceCategory::Strategic;
		return EResourceCategory::Bonus;
	}

	ESpecialistType ParseSpecialistType(const FString& Str)
	{
		if (Str.Equals(TEXT("Scientist"), ESearchCase::IgnoreCase)) return ESpecialistType::Scientist;
		if (Str.Equals(TEXT("Engineer"), ESearchCase::IgnoreCase)) return ESpecialistType::Engineer;
		if (Str.Equals(TEXT("Merchant"), ESearchCase::IgnoreCase)) return ESpecialistType::Merchant;
		if (Str.Equals(TEXT("Writer"), ESearchCase::IgnoreCase)) return ESpecialistType::Writer;
		if (Str.Equals(TEXT("Artist"), ESearchCase::IgnoreCase)) return ESpecialistType::Artist;
		if (Str.Equals(TEXT("Musician"), ESearchCase::IgnoreCase)) return ESpecialistType::Musician;
		return ESpecialistType::None;
	}
}

bool USocietyRuleset::LoadDefaultRuleset(FString& OutError)
{
	const FString RulesetDir = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), TEXT("Ruleset"));
	return LoadFromDirectory(RulesetDir, OutError);
}

bool USocietyRuleset::LoadFromDirectory(const FString& DirectoryPath, FString& OutError)
{
	Techs.Reset();
	Units.Reset();
	Buildings.Reset();
	Resources.Reset();
	Civilizations.Reset();
	OrderedCivIds.Reset();
	Policies.Reset();
	PolicyBranches.Reset();
	OrderedPolicyBranchIds.Reset();
	Beliefs.Reset();
	OrderedBeliefIds.Reset();
	Improvements.Reset();

	FString HashAccumulator;

	auto LoadJsonFile = [&](const FString& FileName, TSharedPtr<FJsonObject>& OutRoot) -> bool
	{
		const FString FullPath = FPaths::Combine(DirectoryPath, FileName);
		FString FileText;
		if (!FFileHelper::LoadFileToString(FileText, *FullPath))
		{
			OutError = FString::Printf(TEXT("Failed to read ruleset file: %s"), *FullPath);
			return false;
		}
		HashAccumulator += FileName;
		HashAccumulator += FileText;

		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(FileText);
		if (!FJsonSerializer::Deserialize(Reader, OutRoot) || !OutRoot.IsValid())
		{
			OutError = FString::Printf(TEXT("Failed to parse JSON in: %s"), *FullPath);
			return false;
		}
		return true;
	};

	// 1. Constants
	{
		TSharedPtr<FJsonObject> Root;
		if (!LoadJsonFile(TEXT("constants.json"), Root))
		{
			return false;
		}
		Root->TryGetStringField(TEXT("rulesetVersion"), RulesetVersion);
		Root->TryGetNumberField(TEXT("flatlandCityMinFood"), FlatlandCityMinFood);
		Root->TryGetNumberField(TEXT("flatlandCityMinProd"), FlatlandCityMinProd);
		Root->TryGetNumberField(TEXT("hillCityMinFood"), HillCityMinFood);
		Root->TryGetNumberField(TEXT("hillCityMinProd"), HillCityMinProd);
		Root->TryGetNumberField(TEXT("maxLakeTiles"), MaxLakeTiles);
		Root->TryGetNumberField(TEXT("minCitySpacing"), MinCitySpacing);
		Root->TryGetNumberField(TEXT("movementDenominator"), MovementDenominator);
	}

	// 2. Resources
	{
		TSharedPtr<FJsonObject> Root;
		if (!LoadJsonFile(TEXT("resources.json"), Root))
		{
			return false;
		}
		const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
		if (Root->TryGetArrayField(TEXT("resources"), Items))
		{
			for (const TSharedPtr<FJsonValue>& Val : *Items)
			{
				const TSharedPtr<FJsonObject> Obj = Val->AsObject();
				if (!Obj.IsValid()) continue;
				FResourceDef Def;
				Def.Id = FName(*Obj->GetStringField(TEXT("id")));
				Def.DisplayName = Obj->GetStringField(TEXT("name"));
				Def.Category = ParseResourceCategory(Obj->GetStringField(TEXT("category")));
				const TSharedPtr<FJsonObject>* BaseObj = nullptr;
				if (Obj->TryGetObjectField(TEXT("baseYield"), BaseObj)) Def.BaseYield = ParseYieldObject(*BaseObj);
				const TSharedPtr<FJsonObject>* ImpObj = nullptr;
				if (Obj->TryGetObjectField(TEXT("improvedYield"), ImpObj)) Def.ImprovedYield = ParseYieldObject(*ImpObj);
				FString ReqImp;
				if (Obj->TryGetStringField(TEXT("improvement"), ReqImp)) Def.RequiredImprovement = FName(*ReqImp);
				FString RevTech;
				if (Obj->TryGetStringField(TEXT("revealTech"), RevTech) && !RevTech.IsEmpty()) Def.RevealTech = FName(*RevTech);
				Obj->TryGetBoolField(TEXT("waterOnly"), Def.bWaterOnly);
				Resources.Add(Def.Id, Def);
			}
		}
	}

	// 3. Technologies
	{
		TSharedPtr<FJsonObject> Root;
		if (!LoadJsonFile(TEXT("techs.json"), Root))
		{
			return false;
		}
		const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
		if (Root->TryGetArrayField(TEXT("techs"), Items))
		{
			for (const TSharedPtr<FJsonValue>& Val : *Items)
			{
				const TSharedPtr<FJsonObject> Obj = Val->AsObject();
				if (!Obj.IsValid()) continue;
				FTechDef Def;
				Def.Id = FName(*Obj->GetStringField(TEXT("id")));
				Def.DisplayName = Obj->GetStringField(TEXT("name"));
				Def.Era = FName(*Obj->GetStringField(TEXT("era")));
				Obj->TryGetNumberField(TEXT("costQuick"), Def.CostQuick);
				Obj->TryGetNumberField(TEXT("gridX"), Def.GridX);
				Obj->TryGetNumberField(TEXT("gridY"), Def.GridY);
				Obj->TryGetBoolField(TEXT("unlocksEmbarkation"), Def.bUnlocksEmbarkation);
				Obj->TryGetStringField(TEXT("description"), Def.Description);
				const TArray<TSharedPtr<FJsonValue>>* Prereqs = nullptr;
				if (Obj->TryGetArrayField(TEXT("prerequisites"), Prereqs))
				{
					for (const TSharedPtr<FJsonValue>& P : *Prereqs)
					{
						Def.Prerequisites.Add(FName(*P->AsString()));
					}
				}
				Techs.Add(Def.Id, Def);
			}
		}
	}

	// 4. Units
	{
		TSharedPtr<FJsonObject> Root;
		if (!LoadJsonFile(TEXT("units.json"), Root))
		{
			return false;
		}
		const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
		if (Root->TryGetArrayField(TEXT("units"), Items))
		{
			for (const TSharedPtr<FJsonValue>& Val : *Items)
			{
				const TSharedPtr<FJsonObject> Obj = Val->AsObject();
				if (!Obj.IsValid()) continue;
				FUnitDef Def;
				Def.Id = FName(*Obj->GetStringField(TEXT("id")));
				FString ClassStr;
				Def.UnitClass = Obj->TryGetStringField(TEXT("unitClass"), ClassStr) ? FName(*ClassStr) : Def.Id;
				Def.DisplayName = Obj->GetStringField(TEXT("name"));
				FString DomainStr, CombatStr;
				if (Obj->TryGetStringField(TEXT("domain"), DomainStr)) Def.Domain = ParseDomain(DomainStr);
				if (Obj->TryGetStringField(TEXT("combatClass"), CombatStr)) Def.CombatClass = ParseCombatClass(CombatStr);
				Obj->TryGetNumberField(TEXT("costQuick"), Def.ProductionCostQuick);
				Obj->TryGetNumberField(TEXT("combatStrength"), Def.CombatStrength);
				Obj->TryGetNumberField(TEXT("rangedStrength"), Def.RangedStrength);
				Obj->TryGetNumberField(TEXT("range"), Def.Range);
				Obj->TryGetNumberField(TEXT("maxMoves"), Def.MaxMoves);
				Obj->TryGetNumberField(TEXT("sightRange"), Def.SightRange);
				FString PrereqTech, ReqRes, CivRestr;
				if (Obj->TryGetStringField(TEXT("prereqTech"), PrereqTech) && !PrereqTech.IsEmpty()) Def.PrereqTech = FName(*PrereqTech);
				if (Obj->TryGetStringField(TEXT("requiredResource"), ReqRes) && !ReqRes.IsEmpty()) Def.RequiredResource = FName(*ReqRes);
				if (Obj->TryGetStringField(TEXT("civ"), CivRestr) && !CivRestr.IsEmpty()) Def.CivilizationRestriction = FName(*CivRestr);
				Obj->TryGetBoolField(TEXT("canFoundCity"), Def.bCanFoundCity);
				Obj->TryGetBoolField(TEXT("canBuildImprovements"), Def.bCanBuildImprovements);
				Obj->TryGetBoolField(TEXT("ignoresTerrainCost"), Def.bIgnoresTerrainCost);
				Obj->TryGetBoolField(TEXT("indirectFire"), Def.bIndirectFire);
				Obj->TryGetBoolField(TEXT("moveAfterAttack"), Def.bMoveAfterAttack);
				Obj->TryGetBoolField(TEXT("noCitySetupRequired"), Def.bNoCitySetupRequired);
				Obj->TryGetNumberField(TEXT("vsCityBonusPercent"), Def.VsCityBonusPercent);
				Obj->TryGetNumberField(TEXT("vsMountedBonusPercent"), Def.VsMountedBonusPercent);
				Obj->TryGetNumberField(TEXT("fortifyHealBonus"), Def.FortifyHealBonus);
				Obj->TryGetBoolField(TEXT("fearedAura"), Def.bFearedAura);
				Obj->TryGetBoolField(TEXT("canBuildRoads"), Def.bCanBuildRoads);
				Units.Add(Def.Id, Def);
			}
		}
	}

	// 5. Buildings
	{
		TSharedPtr<FJsonObject> Root;
		if (!LoadJsonFile(TEXT("buildings.json"), Root))
		{
			return false;
		}
		const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
		if (Root->TryGetArrayField(TEXT("buildings"), Items))
		{
			for (const TSharedPtr<FJsonValue>& Val : *Items)
			{
				const TSharedPtr<FJsonObject> Obj = Val->AsObject();
				if (!Obj.IsValid()) continue;
				FBuildingDef Def;
				Def.Id = FName(*Obj->GetStringField(TEXT("id")));
				FString ClassStr;
				Def.BuildingClass = Obj->TryGetStringField(TEXT("buildingClass"), ClassStr) ? FName(*ClassStr) : Def.Id;
				Def.DisplayName = Obj->GetStringField(TEXT("name"));
				Obj->TryGetNumberField(TEXT("costQuick"), Def.ProductionCostQuick);
				Obj->TryGetNumberField(TEXT("goldMaintenance"), Def.GoldMaintenance);
				FString PrereqTech, CivRestr;
				if (Obj->TryGetStringField(TEXT("prereqTech"), PrereqTech) && !PrereqTech.IsEmpty()) Def.PrereqTech = FName(*PrereqTech);
				if (Obj->TryGetStringField(TEXT("civ"), CivRestr) && !CivRestr.IsEmpty()) Def.CivilizationRestriction = FName(*CivRestr);
				Obj->TryGetBoolField(TEXT("isWorldWonder"), Def.bIsWorldWonder);
				Obj->TryGetBoolField(TEXT("requiresCoast"), Def.bRequiresCoast);
				Obj->TryGetBoolField(TEXT("requiresMountain"), Def.bRequiresMountain);
				Obj->TryGetBoolField(TEXT("requiresDesert"), Def.bRequiresDesert);
				Obj->TryGetBoolField(TEXT("requiresRiver"), Def.bRequiresRiver);
				FString WRule, WStyle;
				if (Obj->TryGetStringField(TEXT("wonderPlacementRule"), WRule) && !WRule.IsEmpty()) Def.WonderPlacementRule = FName(*WRule);
				if (Obj->TryGetStringField(TEXT("wonderVisualStyle"), WStyle) && !WStyle.IsEmpty()) Def.WonderVisualStyle = FName(*WStyle);
				const TSharedPtr<FJsonObject>* YieldObj = nullptr;
				if (Obj->TryGetObjectField(TEXT("yields"), YieldObj)) Def.FlatYields = ParseYieldObject(*YieldObj);
				Obj->TryGetNumberField(TEXT("cityDefenseBonus"), Def.CityDefenseBonus);
				Obj->TryGetNumberField(TEXT("cityHPBonus"), Def.CityHPBonus);
				Obj->TryGetNumberField(TEXT("sciencePerTwoPop"), Def.SciencePerTwoPop);
				Obj->TryGetNumberField(TEXT("sciencePct"), Def.SciencePct);
				Obj->TryGetNumberField(TEXT("goldPct"), Def.GoldPct);
				Obj->TryGetNumberField(TEXT("prodPct"), Def.ProdPct);
				Obj->TryGetNumberField(TEXT("culturePct"), Def.CulturePct);
				Obj->TryGetNumberField(TEXT("foodCarryoverPct"), Def.FoodCarryoverPct);
				Obj->TryGetNumberField(TEXT("greatPersonRatePct"), Def.GreatPersonRatePct);
				FString SpecStr;
				if (Obj->TryGetStringField(TEXT("specialistType"), SpecStr)) Def.SpecialistType = ParseSpecialistType(SpecStr);
				Obj->TryGetNumberField(TEXT("specialistSlots"), Def.SpecialistSlots);
				Obj->TryGetBoolField(TEXT("faithPurchasable"), Def.bFaithPurchasable);
				Buildings.Add(Def.Id, Def);
			}
		}
	}

	// 6. Civilizations
	{
		TSharedPtr<FJsonObject> Root;
		if (!LoadJsonFile(TEXT("civilizations.json"), Root))
		{
			return false;
		}
		const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
		if (Root->TryGetArrayField(TEXT("civilizations"), Items))
		{
			for (const TSharedPtr<FJsonValue>& Val : *Items)
			{
				const TSharedPtr<FJsonObject> Obj = Val->AsObject();
				if (!Obj.IsValid()) continue;
				FCivilizationDef Def;
				Def.Id = FName(*Obj->GetStringField(TEXT("id")));
				Def.DisplayName = Obj->GetStringField(TEXT("name"));
				Def.LeaderName = Obj->GetStringField(TEXT("leader"));
				Def.TraitName = Obj->GetStringField(TEXT("traitName"));
				Def.TraitDescription = Obj->GetStringField(TEXT("traitDescription"));
				FString PrimaryHex, SecondaryHex;
				if (Obj->TryGetStringField(TEXT("primaryColor"), PrimaryHex)) Def.PrimaryColor = ParseHexColor(PrimaryHex, FLinearColor::White);
				if (Obj->TryGetStringField(TEXT("secondaryColor"), SecondaryHex)) Def.SecondaryColor = ParseHexColor(SecondaryHex, FLinearColor::Black);
				const TArray<TSharedPtr<FJsonValue>>* Cities = nullptr;
				if (Obj->TryGetArrayField(TEXT("cityNames"), Cities))
				{
					for (const TSharedPtr<FJsonValue>& C : *Cities)
					{
						Def.CityNames.Add(C->AsString());
					}
				}
				const TSharedPtr<FJsonObject>* ModObj = nullptr;
				if (Obj->TryGetObjectField(TEXT("modifiers"), ModObj))
				{
					(*ModObj)->TryGetNumberField(TEXT("capitalBuildingProdBonusPercent"), Def.CapitalBuildingProdBonusPercent);
					(*ModObj)->TryGetNumberField(TEXT("wonderProdBonusPercent"), Def.WonderProdBonusPercent);
					(*ModObj)->TryGetBoolField(TEXT("canCrossMountains"), Def.bCanCrossMountains);
					(*ModObj)->TryGetBoolField(TEXT("freeHarborCoastal"), Def.bFreeHarborCoastal);
					(*ModObj)->TryGetNumberField(TEXT("goldenAgeDurationBonusPercent"), Def.GoldenAgeDurationBonusPercent);
					(*ModObj)->TryGetNumberField(TEXT("goldenAgeMoveBonus"), Def.GoldenAgeMoveBonus);
					FString GSTech;
					if ((*ModObj)->TryGetStringField(TEXT("freeGreatScientistTech"), GSTech) && !GSTech.IsEmpty())
					{
						Def.FreeGreatScientistTech = FName(*GSTech);
					}
					(*ModObj)->TryGetNumberField(TEXT("greatScientistRateBonusPercent"), Def.GreatScientistRateBonusPercent);
					(*ModObj)->TryGetNumberField(TEXT("greatPersonRateBonusPercent"), Def.GreatPersonRateBonusPercent);
					(*ModObj)->TryGetNumberField(TEXT("extraSight"), Def.ExtraSight);
					(*ModObj)->TryGetNumberField(TEXT("tilePurchaseDiscountPercent"), Def.TilePurchaseDiscountPercent);
					(*ModObj)->TryGetNumberField(TEXT("extraNavalMove"), Def.ExtraNavalMove);
					(*ModObj)->TryGetNumberField(TEXT("mountedMoveBonus"), Def.MountedMoveBonus);
					(*ModObj)->TryGetNumberField(TEXT("sciencePerSpecialist"), Def.SciencePerSpecialist);
					(*ModObj)->TryGetNumberField(TEXT("combatBonusVsLarger"), Def.CombatBonusVsLarger);
					(*ModObj)->TryGetNumberField(TEXT("combatBonusPercent"), Def.CombatBonusPercent);
					(*ModObj)->TryGetNumberField(TEXT("friendlyCombatBonusPercent"), Def.FriendlyCombatBonusPercent);
					(*ModObj)->TryGetNumberField(TEXT("cultureFromKillsPercent"), Def.CultureFromKillsPercent);
					(*ModObj)->TryGetBoolField(TEXT("doubleStrategicResources"), Def.bDoubleStrategicResources);
					(*ModObj)->TryGetNumberField(TEXT("strategicProdBonus"), Def.StrategicProdBonus);
					(*ModObj)->TryGetNumberField(TEXT("pastureProdBonus"), Def.PastureProdBonus);
					(*ModObj)->TryGetNumberField(TEXT("forestProdBonus"), Def.ForestProdBonus);
					(*ModObj)->TryGetNumberField(TEXT("extraTradeRouteGold"), Def.ExtraTradeRouteGold);
					(*ModObj)->TryGetNumberField(TEXT("extraTradeRoutes"), Def.ExtraTradeRoutes);
					(*ModObj)->TryGetNumberField(TEXT("freeCulturePerCity"), Def.FreeCulturePerCity);
					(*ModObj)->TryGetNumberField(TEXT("extraCapitalFood"), Def.ExtraCapitalFood);
					(*ModObj)->TryGetNumberField(TEXT("extraCapitalFaith"), Def.ExtraCapitalFaith);
					(*ModObj)->TryGetNumberField(TEXT("extraFaithFromForest"), Def.ExtraFaithFromForest);
					(*ModObj)->TryGetNumberField(TEXT("unitMaintenanceDiscountPercent"), Def.UnitMaintenanceDiscountPercent);
					(*ModObj)->TryGetNumberField(TEXT("extraHappiness"), Def.ExtraHappiness);
					(*ModObj)->TryGetNumberField(TEXT("extraGoldPerTurn"), Def.ExtraGoldPerTurn);
					(*ModObj)->TryGetBoolField(TEXT("ignoreHillCost"), Def.bIgnoreHillCost);
					(*ModObj)->TryGetBoolField(TEXT("fightFullStrengthDamaged"), Def.bFightFullStrengthDamaged);
					(*ModObj)->TryGetBoolField(TEXT("freePolicyPerEra"), Def.bFreePolicyPerEra);
					(*ModObj)->TryGetBoolField(TEXT("earlyEmbarkation"), Def.bEarlyEmbarkation);
					(*ModObj)->TryGetBoolField(TEXT("extraTerritoryOnFound"), Def.bExtraTerritoryOnFound);
					(*ModObj)->TryGetBoolField(TEXT("tripleCampGold"), Def.bTripleCampGold);
					FString StartTech;
					if ((*ModObj)->TryGetStringField(TEXT("startingTech"), StartTech) && !StartTech.IsEmpty())
					{
						Def.StartingTech = FName(*StartTech);
					}
					(*ModObj)->TryGetNumberField(TEXT("mountainFood"), Def.MountainFood);
					(*ModObj)->TryGetNumberField(TEXT("mountainProd"), Def.MountainProd);
					(*ModObj)->TryGetNumberField(TEXT("mountainGold"), Def.MountainGold);
					(*ModObj)->TryGetNumberField(TEXT("mountainFaith"), Def.MountainFaith);
					(*ModObj)->TryGetNumberField(TEXT("desertBonusYield"), Def.DesertBonusYield);
					(*ModObj)->TryGetNumberField(TEXT("tundraBonusYield"), Def.TundraBonusYield);
					(*ModObj)->TryGetNumberField(TEXT("riverBonusYield"), Def.RiverBonusYield);
					(*ModObj)->TryGetNumberField(TEXT("coastBonusYield"), Def.CoastBonusYield);
					(*ModObj)->TryGetNumberField(TEXT("lakeFood"), Def.LakeFood);
					(*ModObj)->TryGetNumberField(TEXT("lakeGold"), Def.LakeGold);
					(*ModObj)->TryGetNumberField(TEXT("farmBonusYield"), Def.FarmBonusYield);
					(*ModObj)->TryGetNumberField(TEXT("mineBonusYield"), Def.MineBonusYield);
					(*ModObj)->TryGetNumberField(TEXT("extraCapitalScience"), Def.ExtraCapitalScience);
					(*ModObj)->TryGetNumberField(TEXT("extraCapitalProd"), Def.ExtraCapitalProd);
					(*ModObj)->TryGetNumberField(TEXT("cityAttackBonusPercent"), Def.CityAttackBonusPercent);
					(*ModObj)->TryGetNumberField(TEXT("conqueredCityCulture"), Def.ConqueredCityCulture);
					(*ModObj)->TryGetNumberField(TEXT("conqueredCityHappiness"), Def.ConqueredCityHappiness);
					(*ModObj)->TryGetNumberField(TEXT("conqueredCityProd"), Def.ConqueredCityProd);
					(*ModObj)->TryGetBoolField(TEXT("healEmbarked"), Def.bHealEmbarked);
				}
				Obj->TryGetStringField(TEXT("startBias"), Def.StartBias);
				Civilizations.Add(Def.Id, Def);
				OrderedCivIds.Add(Def.Id);
			}
		}
	}

	// 6b. Tile Improvements & Unique Improvements
	{
		TSharedPtr<FJsonObject> Root;
		if (LoadJsonFile(TEXT("improvements.json"), Root))
		{
			const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
			if (Root->TryGetArrayField(TEXT("improvements"), Items))
			{
				for (const TSharedPtr<FJsonValue>& Val : *Items)
				{
					const TSharedPtr<FJsonObject> Obj = Val->AsObject();
					if (!Obj.IsValid()) continue;
					FImprovementDef Def;
					Def.Id = FName(*Obj->GetStringField(TEXT("id")));
					Def.DisplayName = Obj->GetStringField(TEXT("name"));
					FString CivRestr, PreTech, TRule;
					if (Obj->TryGetStringField(TEXT("civ"), CivRestr) && !CivRestr.IsEmpty()) Def.CivilizationRestriction = FName(*CivRestr);
					if (Obj->TryGetStringField(TEXT("prereqTech"), PreTech) && !PreTech.IsEmpty()) Def.PrereqTech = FName(*PreTech);
					if (Obj->TryGetStringField(TEXT("terrainRule"), TRule) && !TRule.IsEmpty()) Def.TerrainRule = FName(*TRule);
					const TSharedPtr<FJsonObject>* YObj = nullptr;
					if (Obj->TryGetObjectField(TEXT("yields"), YObj)) Def.Yields = ParseYieldObject(*YObj);
					Obj->TryGetNumberField(TEXT("defenseBonusPct"), Def.DefenseBonusPct);
					Obj->TryGetStringField(TEXT("description"), Def.Description);
					Improvements.Add(Def.Id, Def);
				}
			}
		}
	}

	// 7. Social Policies & Ideologies (optional for backward compat with minimal test directories)
	{
		TSharedPtr<FJsonObject> Root;
		if (LoadJsonFile(TEXT("policies.json"), Root))
		{
			const TArray<TSharedPtr<FJsonValue>>* Branches = nullptr;
			if (Root->TryGetArrayField(TEXT("branches"), Branches))
			{
				for (const TSharedPtr<FJsonValue>& BVal : *Branches)
				{
					const TSharedPtr<FJsonObject> BObj = BVal->AsObject();
					if (!BObj.IsValid()) continue;
					FPolicyBranchDef Br;
					Br.Id = FName(*BObj->GetStringField(TEXT("id")));
					Br.DisplayName = BObj->GetStringField(TEXT("name"));
					FString EraStr;
					if (BObj->TryGetStringField(TEXT("era"), EraStr)) Br.Era = FName(*EraStr);
					BObj->TryGetBoolField(TEXT("isIdeology"), Br.bIsIdeology);
					BObj->TryGetStringField(TEXT("openerDesc"), Br.OpenerDescription);
					BObj->TryGetStringField(TEXT("finisherDesc"), Br.FinisherDescription);

					const TArray<TSharedPtr<FJsonValue>>* Pols = nullptr;
					if (BObj->TryGetArrayField(TEXT("policies"), Pols))
					{
						for (const TSharedPtr<FJsonValue>& PVal : *Pols)
						{
							const TSharedPtr<FJsonObject> PObj = PVal->AsObject();
							if (!PObj.IsValid()) continue;
							FPolicyDef PDef;
							PDef.Id = FName(*PObj->GetStringField(TEXT("id")));
							PDef.BranchId = Br.Id;
							PDef.DisplayName = PObj->GetStringField(TEXT("name"));
							PObj->TryGetStringField(TEXT("desc"), PDef.Description);
							PObj->TryGetNumberField(TEXT("tier"), PDef.Tier);
							FString Pre;
							if (PObj->TryGetStringField(TEXT("prereq"), Pre) && !Pre.IsEmpty()) PDef.PrereqPolicy = FName(*Pre);
							const TSharedPtr<FJsonObject>* Eff = nullptr;
							if (PObj->TryGetObjectField(TEXT("effects"), Eff))
							{
								(*Eff)->TryGetNumberField(TEXT("capitalCulture"), PDef.CapitalCulture);
								(*Eff)->TryGetNumberField(TEXT("capitalFood"), PDef.CapitalFood);
								(*Eff)->TryGetNumberField(TEXT("capitalGold"), PDef.CapitalGold);
								(*Eff)->TryGetNumberField(TEXT("capitalScience"), PDef.CapitalScience);
								(*Eff)->TryGetNumberField(TEXT("foodPerCity"), PDef.FoodPerCity);
								(*Eff)->TryGetNumberField(TEXT("prodPerCity"), PDef.ProdPerCity);
								(*Eff)->TryGetNumberField(TEXT("goldPerCity"), PDef.GoldPerCity);
								(*Eff)->TryGetNumberField(TEXT("sciencePerCity"), PDef.SciencePerCity);
								(*Eff)->TryGetNumberField(TEXT("culturePerCity"), PDef.CulturePerCity);
								(*Eff)->TryGetNumberField(TEXT("faithPerCity"), PDef.FaithPerCity);
								(*Eff)->TryGetNumberField(TEXT("happiness"), PDef.Happiness);
								(*Eff)->TryGetNumberField(TEXT("happinessPerCity"), PDef.HappinessPerCity);
								(*Eff)->TryGetNumberField(TEXT("wonderProdPct"), PDef.WonderProdPct);
								(*Eff)->TryGetNumberField(TEXT("sciencePct"), PDef.SciencePct);
								(*Eff)->TryGetNumberField(TEXT("sciencePerSpecialist"), PDef.SciencePerSpecialist);
								(*Eff)->TryGetNumberField(TEXT("growthPct"), PDef.GrowthPct);
								(*Eff)->TryGetNumberField(TEXT("gpRatePct"), PDef.GPRatePct);
								(*Eff)->TryGetNumberField(TEXT("combatBonusPct"), PDef.CombatBonusPct);
								(*Eff)->TryGetNumberField(TEXT("tradeGoldBonus"), PDef.TradeGoldBonus);
								(*Eff)->TryGetBoolField(TEXT("freeWorker"), PDef.bFreeWorker);
								(*Eff)->TryGetBoolField(TEXT("freeSettler"), PDef.bFreeSettler);
								(*Eff)->TryGetBoolField(TEXT("triggerGoldenAge"), PDef.bTriggerGoldenAge);
								FString FGP;
								if ((*Eff)->TryGetStringField(TEXT("freeGreatPerson"), FGP) && !FGP.IsEmpty()) PDef.FreeGreatPerson = FName(*FGP);
							}
							Policies.Add(PDef.Id, PDef);
							Br.PolicyIds.Add(PDef.Id);
						}
					}
					PolicyBranches.Add(Br.Id, Br);
					OrderedPolicyBranchIds.Add(Br.Id);
				}
			}
		}
	}

	// 8. Religious Beliefs
	{
		TSharedPtr<FJsonObject> Root;
		if (LoadJsonFile(TEXT("beliefs.json"), Root))
		{
			const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
			if (Root->TryGetArrayField(TEXT("beliefs"), Items))
			{
				for (const TSharedPtr<FJsonValue>& Val : *Items)
				{
					const TSharedPtr<FJsonObject> Obj = Val->AsObject();
					if (!Obj.IsValid()) continue;
					FBeliefDef B;
					B.Id = FName(*Obj->GetStringField(TEXT("id")));
					B.Category = FName(*Obj->GetStringField(TEXT("category")));
					B.DisplayName = Obj->GetStringField(TEXT("name"));
					Obj->TryGetStringField(TEXT("desc"), B.Description);
					const TSharedPtr<FJsonObject>* Eff = nullptr;
					if (Obj->TryGetObjectField(TEXT("effects"), Eff))
					{
						(*Eff)->TryGetNumberField(TEXT("foodPerCity"), B.FoodPerCity);
						(*Eff)->TryGetNumberField(TEXT("prodPerCity"), B.ProdPerCity);
						(*Eff)->TryGetNumberField(TEXT("goldPerCity"), B.GoldPerCity);
						(*Eff)->TryGetNumberField(TEXT("sciencePerCity"), B.SciencePerCity);
						(*Eff)->TryGetNumberField(TEXT("culturePerCity"), B.CulturePerCity);
						(*Eff)->TryGetNumberField(TEXT("faithPerCity"), B.FaithPerCity);
						(*Eff)->TryGetNumberField(TEXT("capitalAll"), B.CapitalAll);
						(*Eff)->TryGetNumberField(TEXT("happiness"), B.Happiness);
						(*Eff)->TryGetNumberField(TEXT("combatBonusPct"), B.CombatBonusPct);
						FString UB;
						if ((*Eff)->TryGetStringField(TEXT("unlocksBuilding"), UB) && !UB.IsEmpty()) B.UnlocksBuilding = FName(*UB);
					}
					Beliefs.Add(B.Id, B);
					OrderedBeliefIds.Add(B.Id);
				}
			}
		}
	}

	ComputeHashFromPayload(HashAccumulator);
	UE_LOG(LogSocietyVCore, Log, TEXT("Loaded Ruleset %s (%d Civs, %d Techs, %d Units, %d Buildings, %d Resources, %d Policies, %d Beliefs) Hash=%s"),
		*RulesetVersion, Civilizations.Num(), Techs.Num(), Units.Num(), Buildings.Num(), Resources.Num(), Policies.Num(), Beliefs.Num(), *RulesetHash.Left(12));
	return true;
}

void USocietyRuleset::LoadBuiltInFallback()
{
	Techs.Reset();
	Units.Reset();
	Buildings.Reset();
	Resources.Reset();
	Civilizations.Reset();
	OrderedCivIds.Reset();
	Policies.Reset();
	PolicyBranches.Reset();
	OrderedPolicyBranchIds.Reset();
	Beliefs.Reset();
	OrderedBeliefIds.Reset();
	Improvements.Reset();

	// Minimal fallback units & civs so unit tests can always boot even without disk files
	auto AddUnit = [this](FName Id, const TCHAR* Name, EUnitCombatClass CC, int32 Cost, int32 Str, int32 RStr, int32 Range, int32 Moves, bool bSettle, bool bWork)
	{
		FUnitDef U;
		U.Id = Id;
		U.UnitClass = Id;
		U.DisplayName = Name;
		U.CombatClass = CC;
		U.ProductionCostQuick = Cost;
		U.CombatStrength = Str;
		U.RangedStrength = RStr;
		U.Range = Range;
		U.MaxMoves = Moves;
		U.bCanFoundCity = bSettle;
		U.bCanBuildImprovements = bWork;
		Units.Add(U.Id, U);
	};
	AddUnit(TEXT("UNIT_SETTLER"), TEXT("Settler"), EUnitCombatClass::Civilian, 71, 0, 0, 0, 2, true, false);
	AddUnit(TEXT("UNIT_WORKER"), TEXT("Worker"), EUnitCombatClass::Civilian, 32, 0, 0, 0, 2, false, true);
	AddUnit(TEXT("UNIT_WARRIOR"), TEXT("Warrior"), EUnitCombatClass::Melee, 26, 8, 0, 0, 2, false, false);
	AddUnit(TEXT("UNIT_SCOUT"), TEXT("Scout"), EUnitCombatClass::Recon, 16, 5, 0, 0, 2, false, false);
	AddUnit(TEXT("UNIT_ARCHER"), TEXT("Archer"), EUnitCombatClass::Archery, 26, 5, 7, 2, 2, false, false);

	FCivilizationDef Rome;
	Rome.Id = TEXT("CIV_ROME");
	Rome.DisplayName = TEXT("Rome");
	Rome.LeaderName = TEXT("Augustus Caesar");
	Rome.PrimaryColor = FLinearColor(0.45f, 0.12f, 0.55f);
	Rome.SecondaryColor = FLinearColor(0.95f, 0.78f, 0.18f);
	Rome.CityNames = { TEXT("Rome"), TEXT("Antium"), TEXT("Cumae"), TEXT("Neapolis") };
	Rome.CapitalBuildingProdBonusPercent = 25;
	Civilizations.Add(Rome.Id, Rome);
	OrderedCivIds.Add(Rome.Id);

	FCivilizationDef Carthage;
	Carthage.Id = TEXT("CIV_CARTHAGE");
	Carthage.DisplayName = TEXT("Carthage");
	Carthage.LeaderName = TEXT("Dido");
	Carthage.PrimaryColor = FLinearColor(0.92f, 0.90f, 0.85f);
	Carthage.SecondaryColor = FLinearColor(0.38f, 0.15f, 0.45f);
	Carthage.CityNames = { TEXT("Carthage"), TEXT("Utique"), TEXT("Hippo Regius"), TEXT("Gades") };
	Carthage.bCanCrossMountains = true;
	Carthage.bFreeHarborCoastal = true;
	Civilizations.Add(Carthage.Id, Carthage);
	OrderedCivIds.Add(Carthage.Id);

	ComputeHashFromPayload(TEXT("FALLBACK"));
}

const FUnitDef* USocietyRuleset::ResolveUnitForCiv(FName UnitClass, FName CivId) const
{
	if (!CivId.IsNone())
	{
		for (const TPair<FName, FUnitDef>& Pair : Units)
		{
			if (Pair.Value.UnitClass == UnitClass && Pair.Value.CivilizationRestriction == CivId)
			{
				return &Pair.Value;
			}
		}
	}
	for (const TPair<FName, FUnitDef>& Pair : Units)
	{
		if (Pair.Value.UnitClass == UnitClass && Pair.Value.CivilizationRestriction.IsNone())
		{
			return &Pair.Value;
		}
	}
	return Units.Find(UnitClass);
}

const FBuildingDef* USocietyRuleset::ResolveBuildingForCiv(FName BuildingClass, FName CivId) const
{
	if (!CivId.IsNone())
	{
		for (const TPair<FName, FBuildingDef>& Pair : Buildings)
		{
			if (Pair.Value.BuildingClass == BuildingClass && Pair.Value.CivilizationRestriction == CivId)
			{
				return &Pair.Value;
			}
		}
	}
	for (const TPair<FName, FBuildingDef>& Pair : Buildings)
	{
		if (Pair.Value.BuildingClass == BuildingClass && Pair.Value.CivilizationRestriction.IsNone())
		{
			return &Pair.Value;
		}
	}
	return Buildings.Find(BuildingClass);
}

const FImprovementDef* USocietyRuleset::FindUniqueImprovementForCiv(FName CivId) const
{
	if (CivId.IsNone()) return nullptr;
	for (const TPair<FName, FImprovementDef>& Pair : Improvements)
	{
		if (Pair.Value.CivilizationRestriction == CivId)
		{
			return &Pair.Value;
		}
	}
	return nullptr;
}

int32 USocietyRuleset::ScaleQuickCost(int32 QuickCost, EGameSpeed Speed) const
{
	switch (Speed)
	{
	case EGameSpeed::Quick:    return QuickCost;
	case EGameSpeed::Standard: return FMath::RoundToInt(QuickCost * 1.5f);
	case EGameSpeed::Epic:     return FMath::RoundToInt(QuickCost * 2.25f);
	case EGameSpeed::Marathon: return FMath::RoundToInt(QuickCost * 4.5f);
	default:                   return QuickCost;
	}
}

void USocietyRuleset::ComputeHashFromPayload(const FString& CombinedText)
{
	const FTCHARToUTF8 Utf8(*CombinedText);
	FSHA1 Sha1;
	Sha1.Update(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
	Sha1.Final();
	uint8 Digest[FSHA1::DigestSize];
	Sha1.GetHash(Digest);
	RulesetHash = BytesToHex(Digest, FSHA1::DigestSize).ToLower();
}
