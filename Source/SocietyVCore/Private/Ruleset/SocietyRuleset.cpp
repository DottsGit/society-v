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
				const TSharedPtr<FJsonObject>* YieldObj = nullptr;
				if (Obj->TryGetObjectField(TEXT("yields"), YieldObj)) Def.FlatYields = ParseYieldObject(*YieldObj);
				Obj->TryGetNumberField(TEXT("cityDefenseBonus"), Def.CityDefenseBonus);
				Obj->TryGetNumberField(TEXT("cityHPBonus"), Def.CityHPBonus);
				Obj->TryGetNumberField(TEXT("sciencePerTwoPop"), Def.SciencePerTwoPop);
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
				}
				Civilizations.Add(Def.Id, Def);
				OrderedCivIds.Add(Def.Id);
			}
		}
	}

	ComputeHashFromPayload(HashAccumulator);
	UE_LOG(LogSocietyVCore, Log, TEXT("Loaded Ruleset %s (%d Civs, %d Techs, %d Units, %d Buildings, %d Resources) Hash=%s"),
		*RulesetVersion, Civilizations.Num(), Techs.Num(), Units.Num(), Buildings.Num(), Resources.Num(), *RulesetHash.Left(12));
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
