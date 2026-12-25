#include "Player/SocietyClientController.h"
#include "Camera/SocietyCameraPawn.h"
#include "Rendering/SocietyHexMapActor.h"
#include "Simulation/SocietySimulation.h"
#include "UI/SocietyHUD.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

ASocietyClientController::ASocietyClientController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void ASocietyClientController::BeginPlay()
{
	if (IsLocalController())
	{
		OnLocalViewUpdated.AddUObject(this, &ASocietyClientController::HandleViewUpdated);
		OnCommandAckReceived.AddUObject(this, &ASocietyClientController::HandleCommandAck);

		for (TActorIterator<ASocietyHexMapActor> It(GetWorld()); It; ++It)
		{
			HexMapActor = *It;
			break;
		}
		if (!HexMapActor && GetWorld())
		{
			HexMapActor = GetWorld()->SpawnActor<ASocietyHexMapActor>(FVector::ZeroVector, FRotator::ZeroRotator);
		}
	}

	Super::BeginPlay();

	if (IsLocalController())
	{
		// Suppress UE5 viewport debug messages ("Preparing Mesh Distance Fields", etc.) over Civ V HUD
		ConsoleCommand(TEXT("DisableAllScreenMessages"));
		if (LocalView.Tiles.Num() > 0)
		{
			HandleViewUpdated(LocalView);
		}
	}
}

void ASocietyClientController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (!InputComponent) return;

	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ASocietyClientController::OnLeftMousePressed);
	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Released, this, &ASocietyClientController::OnLeftMouseReleased);
	InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ASocietyClientController::OnRightMousePressed);
	InputComponent->BindKey(EKeys::RightMouseButton, IE_Released, this, &ASocietyClientController::OnRightMouseReleased);
	InputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &ASocietyClientController::OnZoomIn);
	InputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &ASocietyClientController::OnZoomOut);
	InputComponent->BindKey(EKeys::B, IE_Pressed, this, &ASocietyClientController::TriggerFoundCity);
	InputComponent->BindKey(EKeys::F, IE_Pressed, this, &ASocietyClientController::TriggerFortify);
	InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ASocietyClientController::TriggerSkipUnit);
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ASocietyClientController::TriggerEndTurnOrNextPrompt);
	InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ASocietyClientController::OnResetTimerPressed);
	InputComponent->BindKey(EKeys::I, IE_Pressed, this, &ASocietyClientController::TriggerBuildImprovement);
	InputComponent->BindKey(EKeys::G, IE_Pressed, this, &ASocietyClientController::TriggerToggleHexGrid);
	InputComponent->BindKey(EKeys::F6, IE_Pressed, this, &ASocietyClientController::OnEscapePressed);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ASocietyClientController::OnEscapePressed);
}

bool ASocietyClientController::IsCtrlHeld() const
{
	return IsInputKeyDown(EKeys::LeftControl) || IsInputKeyDown(EKeys::RightControl);
}

void ASocietyClientController::SetActiveScreen(ESocietyActiveScreen NewScreen)
{
	ActiveScreen = (ActiveScreen == NewScreen && NewScreen != ESocietyActiveScreen::WorldMap)
		? ESocietyActiveScreen::WorldMap
		: NewScreen;
	if (ActiveScreen != ESocietyActiveScreen::CityScreen)
	{
		bCityBuyTileMode = false;
		bCityProductionMenuOpen = false;
	}
	++HUDStateNonce;
}

void ASocietyClientController::OpenCityScreen(int32 CityId)
{
	SelectedCityId = CityId;
	SelectedUnitId = INDEX_NONE;
	BombardingCityId = INDEX_NONE;
	bCityProductionMenuOpen = false;
	bCityBuyTileMode = false;
	bCityPurchaseMode = false;
	for (const FCityState& C : LocalView.KnownCities)
	{
		if (C.CityId == CityId)
		{
			SelectedHex = C.Coord;
			bHasSelectedHex = true;
			FocusCameraOnHex(C.Coord);
			break;
		}
	}
	ActiveScreen = ESocietyActiveScreen::CityScreen;
	++HUDStateNonce;
	RefreshSelectionOverlay();
}

void ASocietyClientController::OpenChooseProductionScreen(int32 CityId)
{
	SelectedCityId = CityId;
	SelectedUnitId = INDEX_NONE;
	BombardingCityId = INDEX_NONE;
	bCityPurchaseMode = false;
	for (const FCityState& C : LocalView.KnownCities)
	{
		if (C.CityId == CityId)
		{
			SelectedHex = C.Coord;
			bHasSelectedHex = true;
			FocusCameraOnHex(C.Coord);
			break;
		}
	}
	ActiveScreen = ESocietyActiveScreen::ChooseProduction;
	++HUDStateNonce;
	RefreshSelectionOverlay();
}

void ASocietyClientController::TriggerCycleCity(int32 Direction)
{
	TArray<int32> MyCities;
	for (const FCityState& C : LocalView.KnownCities)
	{
		if (C.OwnerPlayerId == LocalView.ViewerPlayerId) MyCities.Add(C.CityId);
	}
	if (MyCities.Num() <= 1) return;
	int32 Idx = MyCities.IndexOfByKey(SelectedCityId);
	Idx = (Idx == INDEX_NONE) ? 0 : ((Idx + Direction + MyCities.Num()) % MyCities.Num());
	OpenCityScreen(MyCities[Idx]);
}

void ASocietyClientController::ToggleCityProductionMenu() { bCityProductionMenuOpen = !bCityProductionMenuOpen; ++HUDStateNonce; }
void ASocietyClientController::ToggleCityBuyTileMode()    { bCityBuyTileMode = !bCityBuyTileMode; ++HUDStateNonce; }
void ASocietyClientController::ToggleCityPurchaseMode()   { bCityPurchaseMode = !bCityPurchaseMode; ++HUDStateNonce; }
void ASocietyClientController::SetPolicyIdeologyTab(bool bIdeology) { bPolicyIdeologyTab = bIdeology; ++HUDStateNonce; }
void ASocietyClientController::SetSelectedPolicyBranch(FName BranchId) { SelectedPolicyBranch = BranchId; ++HUDStateNonce; }

int32 ASocietyClientController::ComputeLocalTileBuyCost(const FCityState& City, const FHexCoord& Hex) const
{
	const FPlayerViewTile* T = LocalView.GetTile(Hex);
	if (!T) return 9999;
	const int32 Dist = FHexCoord::WrappedDistance(City.Coord, Hex, LocalView.MapWidth, LocalView.bWrapX);
	int32 Base = 50 + City.TilesBoughtCount * 5;
	if (Dist == 2) Base += 20;
	else if (Dist >= 3) Base += 45;
	if (T->Elevation == EPlotElevation::Hill || T->Feature == EFeatureType::Forest || T->Feature == EFeatureType::Jungle) Base += 10;
	if (!T->ResourceId.IsNone()) Base += 15;
	if (ClientRuleset)
	{
		if (const FCivilizationDef* Civ = ClientRuleset->FindCivilization(LocalView.SelfPlayer.CivilizationId))
		{
			if (Civ->TilePurchaseDiscountPercent > 0) Base = (Base * (100 - Civ->TilePurchaseDiscountPercent)) / 100;
		}
	}
	return FMath::Max(25, ((Base + 2) / 5) * 5);
}

void ASocietyClientController::GetPurchasableTilesForCity(int32 CityId, TArray<TPair<FHexCoord, int32>>& OutTiles) const
{
	OutTiles.Reset();
	const FCityState* City = LocalView.KnownCities.FindByPredicate([&](const FCityState& C)
	{
		return C.CityId == CityId && C.OwnerPlayerId == LocalView.ViewerPlayerId;
	});
	if (!City) return;
	for (const FHexCoord& Hex : City->Coord.GetSpiral(3, LocalView.MapWidth, LocalView.MapHeight, LocalView.bWrapX))
	{
		const FPlayerViewTile* T = LocalView.GetTile(Hex);
		if (!T || T->Visibility == ETileVisibility::Unexplored || T->OwnerPlayerId != INDEX_NONE || T->Elevation == EPlotElevation::Mountain) continue;
		bool bAdj = false;
		for (const FHexCoord& N : Hex.GetNeighbors(LocalView.MapWidth, LocalView.MapHeight, LocalView.bWrapX))
		{
			if (const FPlayerViewTile* NT = LocalView.GetTile(N))
			{
				if (NT->OwnerPlayerId == LocalView.ViewerPlayerId) { bAdj = true; break; }
			}
		}
		if (bAdj) OutTiles.Add(TPair<FHexCoord, int32>(Hex, ComputeLocalTileBuyCost(*City, Hex)));
	}
}

void ASocietyClientController::TriggerBuyTile(int32 CityId, const FHexCoord& Hex)
{
	FSocietyCommand Cmd; Cmd.Type = ESocietyCommandType::BuyTile; Cmd.ActorId = CityId; Cmd.TargetHex = Hex;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerToggleWorkTile(int32 CityId, const FHexCoord& Hex)
{
	FSocietyCommand Cmd; Cmd.Type = ESocietyCommandType::ToggleWorkTile; Cmd.ActorId = CityId; Cmd.TargetHex = Hex;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerSetCityFocus(int32 CityId, int32 FocusInt)
{
	FSocietyCommand Cmd; Cmd.Type = ESocietyCommandType::SetCityFocus; Cmd.ActorId = CityId; Cmd.TargetPlayerId = FocusInt;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerAssignSpecialist(int32 CityId, FName BuildingId, int32 Delta)
{
	FSocietyCommand Cmd; Cmd.Type = ESocietyCommandType::AssignSpecialist; Cmd.ActorId = CityId; Cmd.TargetDefId = BuildingId; Cmd.TargetPlayerId = Delta;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerAdoptIdeology(FName IdeologyId)
{
	FSocietyCommand Cmd; Cmd.Type = ESocietyCommandType::AdoptIdeology; Cmd.TargetDefId = IdeologyId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerChooseBelief(FName BeliefId)
{
	FSocietyCommand Cmd; Cmd.Type = ESocietyCommandType::ChooseBelief; Cmd.TargetDefId = BeliefId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerPurchaseWithFaith(int32 CityId, EProductionKind Kind, FName DefId)
{
	FSocietyCommand Cmd; Cmd.Type = ESocietyCommandType::PurchaseWithFaith; Cmd.ActorId = CityId; Cmd.ProductionKind = Kind; Cmd.TargetDefId = DefId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerEstablishTradeRoute(int32 UnitId, int32 DestCityId, FName RouteKind)
{
	FSocietyCommand Cmd; Cmd.Type = ESocietyCommandType::EstablishTradeRoute; Cmd.ActorId = UnitId; Cmd.TargetPlayerId = DestCityId; Cmd.TargetDefId = RouteKind;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerActivateGreatPerson()
{
	if (SelectedUnitId == INDEX_NONE) return;
	FSocietyCommand Cmd; Cmd.Type = ESocietyCommandType::ActivateGreatPerson; Cmd.ActorId = SelectedUnitId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::OnEscapePressed()
{
	if (BombardingCityId != INDEX_NONE)
	{
		CancelCityBombard();
		return;
	}
	if (bCityBuyTileMode)
	{
		bCityBuyTileMode = false;
		++HUDStateNonce;
		return;
	}
	if (ActiveScreen != ESocietyActiveScreen::WorldMap)
	{
		ActiveScreen = ESocietyActiveScreen::WorldMap;
		bCityProductionMenuOpen = false;
		++HUDStateNonce;
	}
	else
	{
		ActiveScreen = ESocietyActiveScreen::MainMenu;
		++HUDStateNonce;
	}
}

void ASocietyClientController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (!IsLocalController()) return;

	if (ActiveScreen == ESocietyActiveScreen::WorldMap || ActiveScreen == ESocietyActiveScreen::CityScreen)
	{
		if (ASocietyCameraPawn* CamPawn = Cast<ASocietyCameraPawn>(GetPawn()))
		{
			FVector2D Pan = FVector2D::ZeroVector;
			if (IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Up))    Pan.Y += 1.0f;
			if (IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down))  Pan.Y -= 1.0f;
			if (IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right)) Pan.X += 1.0f;
			if (IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left))  Pan.X -= 1.0f;
			CamPawn->AddPanInput(Pan, DeltaTime);

			if (IsInputKeyDown(EKeys::Q)) CamPawn->AdjustYaw(-65.0f * DeltaTime);
			if (IsInputKeyDown(EKeys::E)) CamPawn->AdjustYaw(65.0f * DeltaTime);

			// Left-mouse-hold & drag map panning!
			if (bLeftMouseHeld && ActiveScreen == ESocietyActiveScreen::WorldMap)
			{
				float MX = 0.0f, MY = 0.0f;
				if (GetMousePosition(MX, MY))
				{
					const FVector2D CurPos(MX, MY);
					if (!bIsDraggingMap && FVector2D::Distance(CurPos, LeftDownScreenPos) > 6.0f)
					{
						bIsDraggingMap = true;
					}
					if (bIsDraggingMap)
					{
						const FVector2D DragDelta = CurPos - LastDragScreenPos;
						CamPawn->AddScreenDragPan(DragDelta);
					}
					LastDragScreenPos = CurPos;
				}
			}
		}
	}

	FHexCoord Picked;
	const bool bPrevHov = bHasHoveredHex;
	const FHexCoord PrevCoord = HoveredHex;
	bHasHoveredHex = PickHexUnderCursor(Picked);
	if (bHasHoveredHex) HoveredHex = Picked;
	if (bRightMouseHeld && (bHasHoveredHex != bPrevHov || HoveredHex != PrevCoord))
	{
		UpdateMovePreviewPath();
	}
}

bool ASocietyClientController::PickHexUnderCursor(FHexCoord& OutHex) const
{
	if (LocalView.MapWidth <= 0 || LocalView.MapHeight <= 0) return false;
	FVector WorldOrigin, WorldDir;
	if (!DeprojectMousePositionToWorld(WorldOrigin, WorldDir) || FMath::IsNearlyZero(WorldDir.Z)) return false;

	// Instant analytic ray-heightfield intersection (0.002ms, ZERO Chaos physics mesh overhead!)
	FVector HitPoint = FVector::ZeroVector;
	const float TPlane = (12.0f - WorldOrigin.Z) / WorldDir.Z;
	if (TPlane <= 0.0f) return false;
	HitPoint = WorldOrigin + WorldDir * TPlane;

	if (HexMapActor)
	{
		// 4-step iterative refinement against SampleTerrainHeight for accurate hill picking!
		float T = TPlane;
		for (int32 Iter = 0; Iter < 4; ++Iter)
		{
			const FVector P = WorldOrigin + WorldDir * T;
			const float SurfZ = FMath::Max(0.0f, HexMapActor->SampleTerrainHeight(P.X, P.Y));
			const float ErrZ = P.Z - SurfZ;
			if (FMath::Abs(ErrZ) < 1.5f) { HitPoint = P; break; }
			T = FMath::Max(1.0f, T - (ErrZ / WorldDir.Z) * 0.8f);
			HitPoint = WorldOrigin + WorldDir * T;
		}
	}

	const float HexRadius = HexMapActor ? HexMapActor->HexRadius : 100.0f;
	FHexCoord Coord = FHexCoord::FromWorldPosition(HitPoint, HexRadius);
	if (Coord.Y < 0 || Coord.Y >= LocalView.MapHeight) return false;
	if (LocalView.bWrapX) Coord = Coord.WrapX(LocalView.MapWidth);
	else if (Coord.X < 0 || Coord.X >= LocalView.MapWidth) return false;
	OutHex = Coord;
	return true;
}

void ASocietyClientController::FocusCameraOnHex(const FHexCoord& Coord)
{
	if (ASocietyCameraPawn* CamPawn = Cast<ASocietyCameraPawn>(GetPawn()))
	{
		const float Radius = HexMapActor ? HexMapActor->HexRadius : 100.0f;
		CamPawn->FocusWorldPosition(Coord.ToWorldPosition(Radius, 0.0f));
	}
}

void ASocietyClientController::HandleViewUpdated(const FSocietyPlayerView& View)
{
	if (!bHasFocusedInitialStart)
	{
		for (const FCityState& C : View.KnownCities)
		{
			if (C.OwnerPlayerId == View.ViewerPlayerId)
			{
				FocusCameraOnHex(C.Coord);
				bHasFocusedInitialStart = true;
				break;
			}
		}
		if (!bHasFocusedInitialStart)
		{
			for (const FUnitState& U : View.VisibleUnits)
			{
				if (U.OwnerPlayerId == View.ViewerPlayerId)
				{
					FocusCameraOnHex(U.Coord);
					SelectedUnitId = U.UnitId;
					SelectedHex = U.Coord;
					bHasSelectedHex = true;
					bHasFocusedInitialStart = true;
					break;
				}
			}
		}
	}

	if (SelectedUnitId != INDEX_NONE)
	{
		const FUnitState* Tracked = View.VisibleUnits.FindByPredicate([&](const FUnitState& U)
		{
			return U.UnitId == SelectedUnitId && U.OwnerPlayerId == View.ViewerPlayerId;
		});
		if (Tracked)
		{
			// Selector ALWAYS follows the selected unit as it moves!
			SelectedHex = Tracked->Coord;
			bHasSelectedHex = true;
		}
		else
		{
			SelectedUnitId = INDEX_NONE;
			bHasSelectedHex = false;
			// Auto-select next ready unit (faithful Civ V UX)
			for (const FUnitState& U : View.VisibleUnits)
			{
				if (U.OwnerPlayerId == View.ViewerPlayerId && U.MovesRemaining60 > 0)
				{
					SelectedUnitId = U.UnitId;
					SelectedHex = U.Coord;
					bHasSelectedHex = true;
					break;
				}
			}
		}
	}
	else if (SelectedCityId == INDEX_NONE)
	{
		// Never leave a stray selector ring on a random empty tile!
		bHasSelectedHex = false;
	}

	// Cancel bombard mode if that city already attacked this turn or disappeared
	if (BombardingCityId != INDEX_NONE)
	{
		const FCityState* BC = View.KnownCities.FindByPredicate([&](const FCityState& C) { return C.CityId == BombardingCityId && C.OwnerPlayerId == View.ViewerPlayerId && !C.bHasAttackedThisTurn; });
		if (!BC || !HasAnyCityBombardTarget(BombardingCityId))
		{
			BombardingCityId = INDEX_NONE;
		}
	}

	RefreshSelectionOverlay();

	static bool bScheduledAutoShot = false;
	if (!bScheduledAutoShot && FParse::Param(FCommandLine::Get(), TEXT("AutoScreenshot")))
	{
		bScheduledAutoShot = true;
		// Keep Map Options Popout open on screenshot so we visually verify Yield Icons, Resource Icons, and Popout!
		bMapOptionsOpen = true;
		bShowResourceIcons = true;
		bShowYieldIcons = true;
		++HUDStateNonce;
		TriggerSelectResearch(TEXT("TECH_POTTERY"));
		FTimerHandle ShotTimer, CityShotTimer, CityCapTimer, CityScreenOpenTimer, CityScreenCapTimer, TechOpenTimer, QuitTimer;
		GetWorldTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (SelectedUnitId == INDEX_NONE) TriggerCycleUnit(0);
			ConsoleCommand(TEXT("Shot showui"));
		}), 11.2f, false);
		GetWorldTimerManager().SetTimer(CityShotTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			bMapOptionsOpen = false;
			if (SelectedUnitId == INDEX_NONE) TriggerCycleUnit(0);
			if (SelectedUnitId != INDEX_NONE) TriggerFoundCity();
			++HUDStateNonce;
		}), 11.9f, false);
		GetWorldTimerManager().SetTimer(CityCapTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			ConsoleCommand(TEXT("Shot showui"));
		}), 13.0f, false);
		GetWorldTimerManager().SetTimer(CityScreenOpenTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			for (const FCityState& C : LocalView.KnownCities)
			{
				if (C.OwnerPlayerId == LocalView.ViewerPlayerId) { OpenCityScreen(C.CityId); break; }
			}
		}), 13.6f, false);
		GetWorldTimerManager().SetTimer(CityScreenCapTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			ConsoleCommand(TEXT("Shot showui"));
		}), 14.3f, false);
		GetWorldTimerManager().SetTimer(TechOpenTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			SetActiveScreen(ESocietyActiveScreen::TechTree);
		}), 14.9f, false);
		GetWorldTimerManager().SetTimer(QuitTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			ConsoleCommand(TEXT("Shot showui"));
			FTimerHandle ExitHandle;
			GetWorldTimerManager().SetTimer(ExitHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				ConsoleCommand(TEXT("Quit"));
			}), 0.8f, false);
		}), 15.6f, false);
	}
}

void ASocietyClientController::HandleCommandAck(const FNetCommandAck& Ack)
{
	if (Ack.Result == ESocietyCommandResult::Success)
	{
		LastStatusBanner = FString::Printf(TEXT("Turn %d synced (Rev #%lld)"), LocalView.CurrentTurn, Ack.NewRevision);
	}
	else
	{
		LastStatusBanner = FString::Printf(TEXT("Action rejected: %s"), *Ack.Message);
	}
}

void ASocietyClientController::RefreshSelectionOverlay()
{
	CachedReachableHexes.Reset();
	if (SelectedUnitId != INDEX_NONE && ClientRuleset)
	{
		if (const FUnitState* Unit = LocalView.VisibleUnits.FindByPredicate([&](const FUnitState& U) { return U.UnitId == SelectedUnitId; }))
		{
			if (Unit->MovesRemaining60 > 0)
			{
				const int32 MaxStepRadius = FMath::Max(1, Unit->MovesRemaining60 / FMath::Max(1, ClientRuleset->GetMovementDenominator()));
				for (const FHexCoord& Cand : Unit->Coord.GetSpiral(MaxStepRadius, LocalView.MapWidth, LocalView.MapHeight, LocalView.bWrapX))
				{
					if (Cand == Unit->Coord) continue;
					TArray<FHexCoord> Path;
					int32 Cost60 = 0;
					if (USocietySimulation::FindPathForPlayerView(LocalView, ClientRuleset, *Unit, Cand, Path, Cost60) && Cost60 <= Unit->MovesRemaining60)
					{
						CachedReachableHexes.Add(Cand);
					}
				}
			}
		}
	}

	if (HexMapActor)
	{
		HexMapActor->RebuildFromPlayerView(LocalView, ClientRuleset, SelectedHex, bHasSelectedHex, CachedReachableHexes);
	}
}

void ASocietyClientController::StartCityBombard(int32 CityId)
{
	if (!HasAnyCityBombardTarget(CityId)) return;
	// Toggle cleanly on click!
	if (BombardingCityId == CityId)
	{
		CancelCityBombard();
		return;
	}
	BombardingCityId = CityId;
	SelectedCityId = CityId;
	SelectedUnitId = INDEX_NONE;
	for (const FCityState& C : LocalView.KnownCities)
	{
		if (C.CityId == CityId) { SelectedHex = C.Coord; bHasSelectedHex = true; FocusCameraOnHex(C.Coord); break; }
	}
	ActiveScreen = ESocietyActiveScreen::WorldMap;
	++HUDStateNonce;
	RefreshSelectionOverlay();
}

void ASocietyClientController::CancelCityBombard()
{
	BombardingCityId = INDEX_NONE;
	++HUDStateNonce;
	RefreshSelectionOverlay();
}

void ASocietyClientController::GetCityBombardTargets(int32 CityId, TArray<FHexCoord>& OutTargets) const
{
	OutTargets.Reset();
	const FCityState* City = LocalView.KnownCities.FindByPredicate([&](const FCityState& C)
	{
		return C.CityId == CityId && C.OwnerPlayerId == LocalView.ViewerPlayerId && !C.bHasAttackedThisTurn;
	});
	if (!City) return;

	for (const FUnitState& U : LocalView.VisibleUnits)
	{
		if (U.OwnerPlayerId != LocalView.ViewerPlayerId)
		{
			const int32 Dist = FHexCoord::WrappedDistance(City->Coord, U.Coord, LocalView.MapWidth, LocalView.bWrapX);
			if (Dist >= 1 && Dist <= 2) OutTargets.AddUnique(U.Coord);
		}
	}
	for (const FPlayerViewTile& T : LocalView.Tiles)
	{
		if (T.Visibility == ETileVisibility::Visible && T.bHasBarbarianCamp)
		{
			const int32 Dist = FHexCoord::WrappedDistance(City->Coord, T.Coord, LocalView.MapWidth, LocalView.bWrapX);
			if (Dist >= 1 && Dist <= 2) OutTargets.AddUnique(T.Coord);
		}
	}
}

bool ASocietyClientController::HasAnyCityBombardTarget(int32 CityId) const
{
	TArray<FHexCoord> Targets;
	GetCityBombardTargets(CityId, Targets);
	return Targets.Num() > 0;
}

void ASocietyClientController::TriggerCityBombard(int32 CityId, const FHexCoord& TargetHex)
{
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::CityBombard;
	Cmd.ActorId = CityId;
	Cmd.TargetHex = TargetHex;
	BombardingCityId = INDEX_NONE;
	++HUDStateNonce;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::OnLeftMousePressed()
{
	if (ActiveScreen != ESocietyActiveScreen::WorldMap && ActiveScreen != ESocietyActiveScreen::CityScreen) return;
	float MX = 0.0f, MY = 0.0f;
	if (GetMousePosition(MX, MY))
	{
		bLeftMouseHeld = true;
		bIsDraggingMap = false;
		LeftDownScreenPos = FVector2D(MX, MY);
		LastDragScreenPos = LeftDownScreenPos;
	}
}

void ASocietyClientController::OnLeftMouseReleased()
{
	// CRITICAL: If Slate UI handled MouseButtonDown (e.g. clicking Bombard button), do NOT treat release as a world click!
	if (!bLeftMouseHeld) return;
	const bool bWasDragging = bIsDraggingMap;
	bLeftMouseHeld = false;
	bIsDraggingMap = false;
	if (!bWasDragging)
	{
		HandleWorldLeftClick();
	}
}

void ASocietyClientController::HandleWorldLeftClick()
{
	float MouseX = 0.0f, MouseY = 0.0f;
	if (GetMousePosition(MouseX, MouseY))
	{
		if (ASocietyHUD* SocHUD = Cast<ASocietyHUD>(GetHUD()))
		{
			if (SocHUD->HandleLeftClick(MouseX, MouseY)) return;
		}
	}
	if (ActiveScreen == ESocietyActiveScreen::CityScreen)
	{
		FHexCoord Clicked;
		if (!PickHexUnderCursor(Clicked)) return;
		if (bCityBuyTileMode)
		{
			TriggerBuyTile(SelectedCityId, Clicked);
			return;
		}
		TriggerToggleWorkTile(SelectedCityId, Clicked);
		return;
	}
	if (ActiveScreen != ESocietyActiveScreen::WorldMap) return;

	FHexCoord Clicked;
	if (!PickHexUnderCursor(Clicked)) return;

	// If in City Bombard targeting mode, clicking a valid enemy/barb-camp target fires immediately!
	if (BombardingCityId != INDEX_NONE)
	{
		TArray<FHexCoord> Targets;
		GetCityBombardTargets(BombardingCityId, Targets);
		if (Targets.Contains(Clicked))
		{
			TriggerCityBombard(BombardingCityId, Clicked);
			return;
		}
		CancelCityBombard();
	}

	SelectedUnitId = INDEX_NONE;
	SelectedCityId = INDEX_NONE;
	bHasSelectedHex = false; // Clicking an empty random tile does NOT stick a selector on it!

	for (const FUnitState& U : LocalView.VisibleUnits)
	{
		if (U.OwnerPlayerId == LocalView.ViewerPlayerId && U.Coord == Clicked)
		{
			SelectedUnitId = U.UnitId;
			SelectedHex = U.Coord;
			bHasSelectedHex = true;
			break;
		}
	}
	for (const FCityState& C : LocalView.KnownCities)
	{
		if (C.OwnerPlayerId == LocalView.ViewerPlayerId && C.Coord == Clicked)
		{
			SelectedCityId = C.CityId;
			SelectedHex = C.Coord;
			bHasSelectedHex = true;
			if (SelectedUnitId == INDEX_NONE)
			{
				OpenCityScreen(C.CityId);
				return;
			}
			break;
		}
	}

	++HUDStateNonce;
	RefreshSelectionOverlay();
}

void ASocietyClientController::UpdateMovePreviewPath()
{
	MovePreviewPath.Reset();
	MovePreviewTurns = 0;
	bMovePreviewIsAttack = false;
	if (!bRightMouseHeld || SelectedUnitId == INDEX_NONE || !bHasHoveredHex || !ClientRuleset) return;

	const FUnitState* Unit = LocalView.VisibleUnits.FindByPredicate([&](const FUnitState& U)
	{
		return U.UnitId == SelectedUnitId && U.OwnerPlayerId == LocalView.ViewerPlayerId;
	});
	if (!Unit || HoveredHex == Unit->Coord) return;

	for (const FUnitState& U : LocalView.VisibleUnits)
	{
		if (U.Coord == HoveredHex && U.OwnerPlayerId != LocalView.ViewerPlayerId) { bMovePreviewIsAttack = true; break; }
	}
	if (!bMovePreviewIsAttack)
	{
		for (const FCityState& C : LocalView.KnownCities)
		{
			if (C.Coord == HoveredHex && C.OwnerPlayerId != LocalView.ViewerPlayerId) { bMovePreviewIsAttack = true; break; }
		}
	}

	int32 TotalCost60 = 0;
	if (USocietySimulation::FindPathForPlayerView(LocalView, ClientRuleset, *Unit, HoveredHex, MovePreviewPath, TotalCost60) && MovePreviewPath.Num() >= 1)
	{
		// CRITICAL: Always start the path directly from the tile the unit is currently standing on!
		if (MovePreviewPath[0] != Unit->Coord)
		{
			MovePreviewPath.Insert(Unit->Coord, 0);
		}
		const int32 Rem60 = FMath::Max(0, Unit->MovesRemaining60);
		const int32 Max60 = FMath::Max(60, Unit->MaxMoves60);
		if (Rem60 > 0 && TotalCost60 <= Rem60)
		{
			MovePreviewTurns = 1;
		}
		else if (Rem60 > 0)
		{
			MovePreviewTurns = 1 + FMath::CeilToInt(static_cast<float>(TotalCost60 - Rem60) / static_cast<float>(Max60));
		}
		else
		{
			MovePreviewTurns = 1 + FMath::CeilToInt(static_cast<float>(TotalCost60) / static_cast<float>(Max60));
		}
	}
	else if (bMovePreviewIsAttack)
	{
		MovePreviewPath.Reset();
		MovePreviewPath.Add(Unit->Coord);
		MovePreviewPath.Add(HoveredHex);
		MovePreviewTurns = 1;
	}
}

void ASocietyClientController::OnRightMousePressed()
{
	if (ActiveScreen != ESocietyActiveScreen::WorldMap) return;
	if (BombardingCityId != INDEX_NONE)
	{
		FHexCoord Target;
		if (PickHexUnderCursor(Target))
		{
			TArray<FHexCoord> Targets;
			GetCityBombardTargets(BombardingCityId, Targets);
			if (Targets.Contains(Target)) { TriggerCityBombard(BombardingCityId, Target); return; }
		}
		CancelCityBombard();
		return;
	}
	if (SelectedUnitId == INDEX_NONE) return;
	bRightMouseHeld = true;
	UpdateMovePreviewPath();
}

void ASocietyClientController::OnRightMouseReleased()
{
	if (!bRightMouseHeld) return;
	bRightMouseHeld = false;
	MovePreviewPath.Reset();
	MovePreviewTurns = 0;
	bMovePreviewIsAttack = false;

	if (ActiveScreen != ESocietyActiveScreen::WorldMap || SelectedUnitId == INDEX_NONE) return;
	FHexCoord Target;
	if (!PickHexUnderCursor(Target)) return;

	bool bEnemyTarget = false;
	for (const FUnitState& U : LocalView.VisibleUnits)
	{
		if (U.Coord == Target && U.OwnerPlayerId != LocalView.ViewerPlayerId) { bEnemyTarget = true; break; }
	}
	if (!bEnemyTarget)
	{
		for (const FCityState& C : LocalView.KnownCities)
		{
			if (C.Coord == Target && C.OwnerPlayerId != LocalView.ViewerPlayerId) { bEnemyTarget = true; break; }
		}
	}

	FSocietyCommand Cmd;
	Cmd.Type = bEnemyTarget ? ESocietyCommandType::AttackHex : ESocietyCommandType::MoveUnit;
	Cmd.ActorId = SelectedUnitId;
	Cmd.TargetHex = Target;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::OnZoomIn()
{
	if (ActiveScreen == ESocietyActiveScreen::WorldMap || ActiveScreen == ESocietyActiveScreen::CityScreen)
	{
		if (ASocietyCameraPawn* Cam = Cast<ASocietyCameraPawn>(GetPawn())) Cam->AdjustZoom(1.0f);
	}
}

void ASocietyClientController::OnZoomOut()
{
	if (ActiveScreen == ESocietyActiveScreen::WorldMap || ActiveScreen == ESocietyActiveScreen::CityScreen)
	{
		if (ASocietyCameraPawn* Cam = Cast<ASocietyCameraPawn>(GetPawn())) Cam->AdjustZoom(-1.0f);
	}
}

void ASocietyClientController::TriggerEndTurnOrNextPrompt()
{
	if (LocalView.SelfPlayer.CurrentResearchTech.IsNone() && LocalView.KnownCities.ContainsByPredicate([&](const FCityState& C) { return C.OwnerPlayerId == LocalView.ViewerPlayerId; }))
	{
		ActiveScreen = ESocietyActiveScreen::TechTree;
		++HUDStateNonce;
		return;
	}
	for (const FCityState& C : LocalView.KnownCities)
	{
		if (C.OwnerPlayerId == LocalView.ViewerPlayerId && C.CurrentProductionId.IsNone())
		{
			OpenChooseProductionScreen(C.CityId);
			return;
		}
	}
	TriggerEndTurn();
}

void ASocietyClientController::TriggerEndTurn()
{
	FSocietyCommand Cmd;
	Cmd.Type = LocalView.SelfPlayer.bTurnReady ? ESocietyCommandType::UnreadyTurn : ESocietyCommandType::EndTurn;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerFoundCity()
{
	if (SelectedUnitId == INDEX_NONE) return;
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::FoundCity;
	Cmd.ActorId = SelectedUnitId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerFortify()
{
	if (SelectedUnitId == INDEX_NONE) return;
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::FortifyUnit;
	Cmd.ActorId = SelectedUnitId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerSkipUnit()
{
	if (SelectedUnitId == INDEX_NONE) return;
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::SkipUnit;
	Cmd.ActorId = SelectedUnitId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerBuildImprovement()
{
	if (SelectedUnitId == INDEX_NONE) return;
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::BuildImprovement;
	Cmd.ActorId = SelectedUnitId;
	Cmd.TargetDefId = TEXT("IMP_AUTO");
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerToggleHexGrid()
{
	if (HexMapActor)
	{
		HexMapActor->bShowHexGrid = !HexMapActor->bShowHexGrid;
		++HUDStateNonce;
		RefreshSelectionOverlay();
	}
}

bool ASocietyClientController::GetShowHexGrid() const
{
	return HexMapActor ? HexMapActor->bShowHexGrid : false;
}

void ASocietyClientController::TriggerToggleResourceIcons()
{
	bShowResourceIcons = !bShowResourceIcons;
	++HUDStateNonce;
}

void ASocietyClientController::TriggerToggleYieldIcons()
{
	bShowYieldIcons = !bShowYieldIcons;
	++HUDStateNonce;
}

void ASocietyClientController::TriggerToggleTradeRoutes()
{
	bShowTradeRoutes = !bShowTradeRoutes;
	if (HexMapActor)
	{
		HexMapActor->bShowTradeRoutes = bShowTradeRoutes;
		RefreshSelectionOverlay();
	}
	++HUDStateNonce;
}

void ASocietyClientController::TriggerToggleHideRecommendations()
{
	bHideRecommendations = !bHideRecommendations;
	++HUDStateNonce;
}

void ASocietyClientController::TriggerToggleMapOptionsPopout()
{
	bMapOptionsOpen = !bMapOptionsOpen;
	++HUDStateNonce;
}

void ASocietyClientController::TriggerToggleTechCollapsed()
{
	bTechPanelCollapsed = !bTechPanelCollapsed;
	++HUDStateNonce;
}

void ASocietyClientController::TriggerCycleUnit(int32 Direction)
{
	TArray<int32> MyUnits;
	for (const FUnitState& U : LocalView.VisibleUnits)
	{
		if (U.OwnerPlayerId == LocalView.ViewerPlayerId) MyUnits.Add(U.UnitId);
	}
	if (MyUnits.Num() == 0) return;
	int32 Idx = MyUnits.IndexOfByKey(SelectedUnitId);
	Idx = (Idx == INDEX_NONE) ? 0 : ((Idx + Direction + MyUnits.Num()) % MyUnits.Num());
	SelectedUnitId = MyUnits[Idx];
	if (const FUnitState* U = LocalView.VisibleUnits.FindByPredicate([&](const FUnitState& Item) { return Item.UnitId == SelectedUnitId; }))
	{
		SelectedHex = U->Coord;
		bHasSelectedHex = true;
		FocusCameraOnHex(U->Coord);
	}
	++HUDStateNonce;
	RefreshSelectionOverlay();
}

int32 ASocietyClientController::GetStrategicResourceCount(FName ResourceId) const
{
	int32 Count = 0;
	for (const FPlayerViewTile& Tile : LocalView.Tiles)
	{
		if (Tile.OwnerPlayerId == LocalView.ViewerPlayerId && Tile.ResourceId == ResourceId)
		{
			Count += 4;
		}
	}
	return Count;
}

void ASocietyClientController::TriggerSelectResearch(FName TechId)
{
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::SetResearch;
	Cmd.TargetDefId = TechId;
	SubmitLocalCommand(Cmd);
	if (ActiveScreen == ESocietyActiveScreen::TechTree) ActiveScreen = ESocietyActiveScreen::WorldMap;
}

void ASocietyClientController::TriggerGiftCityStateGold(int32 CityStateId, int32 GoldAmount)
{
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::GiftCityStateGold;
	Cmd.ActorId = CityStateId;
	Cmd.TargetPlayerId = GoldAmount;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerDemandCityStateTribute(int32 CityStateId, bool bDemandWorker)
{
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::DemandCityStateTribute;
	Cmd.ActorId = CityStateId;
	Cmd.TargetDefId = bDemandWorker ? TEXT("WORKER") : TEXT("GOLD");
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerPledgeProtectCityState(int32 CityStateId)
{
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::PledgeProtectCityState;
	Cmd.ActorId = CityStateId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerSetCityProduction(int32 CityId, EProductionKind Kind, FName DefId)
{
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::SetCityProduction;
	Cmd.ActorId = CityId;
	Cmd.ProductionKind = Kind;
	Cmd.TargetDefId = DefId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerPurchaseWithGold(int32 CityId, EProductionKind Kind, FName DefId)
{
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::PurchaseWithGold;
	Cmd.ActorId = CityId;
	Cmd.ProductionKind = Kind;
	Cmd.TargetDefId = DefId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerAdoptPolicy(FName PolicyId)
{
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::AdoptPolicy;
	Cmd.TargetDefId = PolicyId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerDeclareWar(int32 TargetPlayerId)
{
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::DeclareWar;
	Cmd.TargetPlayerId = TargetPlayerId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerOfferPeace(int32 TargetPlayerId)
{
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::OfferPeace;
	Cmd.TargetPlayerId = TargetPlayerId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::OnResetTimerPressed()
{
	Server_RequestResetTurnTimer();
}

FName ASocietyClientController::GetLobbyCivId() const
{
	if (ClientRuleset)
	{
		const TArray<FName> AllCivs = ClientRuleset->GetOrderedCivilizationIds();
		if (AllCivs.Num() > 0) return AllCivs[LobbyCivIndex % AllCivs.Num()];
	}
	return TEXT("CIV_ROME");
}

FString ASocietyClientController::GetLobbyMapSizeLabel() const
{
	static const TCHAR* Labels[] = { TEXT("Duel (32x20, 2 Empires)"), TEXT("Small (44x28, 6 Empires)"), TEXT("Standard (56x36, 8 Empires)"), TEXT("Large (68x44, 12 Empires)") };
	return Labels[LobbyMapSizeIndex % 4];
}

FString ASocietyClientController::GetLobbyTurnModeLabel() const
{
	static const TCHAR* Labels[] = { TEXT("Simultaneous (MP Standard)"), TEXT("Hybrid (War Sequential)"), TEXT("Sequential (Classic)") };
	return Labels[LobbyTurnModeIndex % 3];
}

void ASocietyClientController::CycleLobbyCiv()
{
	const int32 N = ClientRuleset ? FMath::Max(1, ClientRuleset->GetOrderedCivilizationIds().Num()) : 43;
	LobbyCivIndex = (LobbyCivIndex + 1) % N;
}
void ASocietyClientController::CycleLobbyMapSize() { LobbyMapSizeIndex = (LobbyMapSizeIndex + 1) % 4; }
void ASocietyClientController::CycleLobbyTurnMode() { LobbyTurnModeIndex = (LobbyTurnModeIndex + 1) % 3; }
void ASocietyClientController::ToggleLobbyNoDestructiveRecapture() { bLobbyNoDestructiveRecapture = !bLobbyNoDestructiveRecapture; }
void ASocietyClientController::ToggleLobbyRandomActivation() { bLobbyRandomActivation = !bLobbyRandomActivation; }

void ASocietyClientController::CycleJoinHostPreset()
{
	static const TCHAR* Presets[] = { TEXT("127.0.0.1"), TEXT("192.168.1.10"), TEXT("localhost:7777") };
	JoinHostPresetIndex = (JoinHostPresetIndex + 1) % 3;
	JoinHostIP = Presets[JoinHostPresetIndex];
}

FString ASocietyClientController::BuildMatchOptionsUrl(bool bListen) const
{
	static const int32 MapWs[] = { 32, 44, 56, 68 };
	static const int32 MapHs[] = { 20, 28, 36, 44 };
	static const int32 Players[] = { 2, 6, 8, 12 };
	const int32 Idx = LobbyMapSizeIndex % 4;
	const int32 NewSeed = FMath::RandRange(1000, 999999);
	return FString::Printf(TEXT("%sPlayers=%d?MapW=%d?MapH=%d?Seed=%d?Civ=%s?TurnMode=%d?NoDestruct=%d?RandAct=%d"),
		bListen ? TEXT("listen?") : TEXT(""),
		Players[Idx], MapWs[Idx], MapHs[Idx], NewSeed,
		*GetLobbyCivId().ToString(), LobbyTurnModeIndex % 3,
		bLobbyNoDestructiveRecapture ? 1 : 0,
		bLobbyRandomActivation ? 1 : 0);
}

void ASocietyClientController::StartNewSingleplayerGame()
{
	ActiveScreen = ESocietyActiveScreen::WorldMap;
	UGameplayStatics::OpenLevel(this, TEXT("/Game/Maps/SocietyV_Main"), true, BuildMatchOptionsUrl(false));
}

void ASocietyClientController::HostMultiplayerListenGame()
{
	ActiveScreen = ESocietyActiveScreen::WorldMap;
	UGameplayStatics::OpenLevel(this, TEXT("/Game/Maps/SocietyV_Main"), true, BuildMatchOptionsUrl(true));
}

void ASocietyClientController::JoinMultiplayerServer()
{
	ActiveScreen = ESocietyActiveScreen::WorldMap;
	ClientTravel(JoinHostIP, TRAVEL_Absolute);
}

FYieldBundle ASocietyClientController::EvaluateLocalTileYield(const FPlayerViewTile& Tile) const
{
	FYieldBundle Y;
	if (Tile.Elevation == EPlotElevation::Mountain) return Y;
	if (Tile.Elevation == EPlotElevation::Water)
	{
		Y.Food = Tile.bIsLake ? 3 : 1; // Lekmod Lake = 3 Food
		Y.Gold = (Tile.Terrain == ETerrainType::Coast && !Tile.bIsLake) ? 1 : 0;
	}
	else if (Tile.Elevation == EPlotElevation::Hill)
	{
		Y.Production = 2;
		if (Tile.Terrain == ETerrainType::Grassland) Y.Food = 1;
	}
	else
	{
		switch (Tile.Terrain)
		{
		case ETerrainType::Grassland: Y.Food = 2; break;
		case ETerrainType::Plains:    Y.Food = 1; Y.Production = 1; break;
		case ETerrainType::Tundra:    Y.Food = 1; break;
		default: break;
		}
	}

	if (Tile.Feature == EFeatureType::Forest) { Y.Food = 1; Y.Production = 1; }
	else if (Tile.Feature == EFeatureType::Jungle) { Y.Food = 2; Y.Production = 0; }
	else if (Tile.Feature == EFeatureType::Oasis) { Y.Food = 3; Y.Gold = 1; }
	else if (Tile.Feature == EFeatureType::Marsh) { Y.Food = FMath::Max(0, Y.Food - 1); }

	if (Tile.RiverEdgeMask != 0) Y.Gold += 1;
	if (Tile.ImprovementId == TEXT("IMP_FARM")) Y.Food += (Tile.RiverEdgeMask != 0) ? 2 : 1;
	else if (Tile.ImprovementId == TEXT("IMP_MINE")) Y.Production += 1;

	if (ClientRuleset && !Tile.ResourceId.IsNone())
	{
		if (const FResourceDef* Res = ClientRuleset->FindResource(Tile.ResourceId))
		{
			Y += Res->BaseYield;
		}
	}
	return Y;
}

bool ASocietyClientController::ComputeHoveredCombatPreview(FCombatPreview& OutPreview, FString& OutAttackerName, FString& OutDefenderName, bool& OutIsReversed) const
{
	if (!bHasHoveredHex || SelectedUnitId == INDEX_NONE || !ClientRuleset) return false;
	const FUnitState* SelUnit = LocalView.VisibleUnits.FindByPredicate([&](const FUnitState& U) { return U.UnitId == SelectedUnitId && U.OwnerPlayerId == LocalView.ViewerPlayerId; });
	if (!SelUnit) return false;
	const FUnitDef* SelDef = ClientRuleset->FindUnit(SelUnit->UnitDefId);
	if (!SelDef || (SelDef->CombatStrength <= 0 && SelDef->RangedStrength <= 0)) return false;

	const FUnitState* EnemyUnit = LocalView.VisibleUnits.FindByPredicate([&](const FUnitState& U) { return U.Coord == HoveredHex && U.OwnerPlayerId != LocalView.ViewerPlayerId; });
	const FCityState* EnemyCity = LocalView.KnownCities.FindByPredicate([&](const FCityState& C) { return C.Coord == HoveredHex && C.OwnerPlayerId != LocalView.ViewerPlayerId; });
	if (!EnemyUnit && !EnemyCity) return false;

	const FPlayerViewTile* TargetTile = LocalView.GetTile(HoveredHex);
	const FPlayerViewTile* SelfTile = LocalView.GetTile(SelUnit->Coord);
	if (!TargetTile || !SelfTile) return false;

	// Lekmod v35.4 Reverse Combat Preview when CTRL is held (only for enemy units)
	OutIsReversed = IsCtrlHeld() && (EnemyUnit != nullptr) && (EnemyCity == nullptr);

	const FUnitState* AttUnit = OutIsReversed ? EnemyUnit : SelUnit;
	const FUnitState* DefUnit = OutIsReversed ? SelUnit : EnemyUnit;
	const FPlayerViewTile* DefTile = OutIsReversed ? SelfTile : TargetTile;
	const FUnitDef* AttDef = ClientRuleset->FindUnit(AttUnit->UnitDefId);
	const FUnitDef* DefDef = DefUnit ? ClientRuleset->FindUnit(DefUnit->UnitDefId) : nullptr;
	if (!AttDef) return false;

	OutAttackerName = AttDef->DisplayName;
	OutDefenderName = (!OutIsReversed && EnemyCity) ? EnemyCity->Name : (DefDef ? DefDef->DisplayName : TEXT("Defender"));

	const bool bRanged = (AttDef->RangedStrength > 0 && AttDef->Range >= 1);
	int32 AttStr100 = (bRanged ? AttDef->RangedStrength : AttDef->CombatStrength) * 100;
	int32 AttBonus = -((100 - AttUnit->Health) / 2);
	if (AttBonus < 0) OutPreview.Modifiers.Add(FString::Printf(TEXT("Wounded: %d%%"), AttBonus));
	OutPreview.AttackerEffectiveStrength100 = FMath::Max(100, AttStr100 * (100 + AttBonus) / 100);

	int32 DefStr100 = 800;
	int32 DefBonus = 0;
	if (!OutIsReversed && EnemyCity)
	{
		DefStr100 = (8 + FMath::RoundToInt(EnemyCity->Population * 0.6f) + (DefTile->Elevation == EPlotElevation::Hill ? 3 : 0)) * 100;
		OutPreview.Modifiers.Add(TEXT("City Defenses"));
	}
	else if (DefUnit && DefDef)
	{
		DefStr100 = DefDef->CombatStrength * 100;
		DefBonus -= (100 - DefUnit->Health) / 2;
		if (DefTile->Elevation == EPlotElevation::Hill) { DefBonus += 25; OutPreview.Modifiers.Add(TEXT("Defender Hill: +25%")); }
		if (DefTile->Feature == EFeatureType::Forest || DefTile->Feature == EFeatureType::Jungle) { DefBonus += 25; OutPreview.Modifiers.Add(TEXT("Defender Woods: +25%")); }
		else if (DefTile->Feature == EFeatureType::Marsh) { DefBonus -= 15; OutPreview.Modifiers.Add(TEXT("Defender Marsh: -15%")); }
		if (DefUnit->FortifyTurns > 0 && (DefDef->CombatClass == EUnitCombatClass::Melee || DefDef->CombatClass == EUnitCombatClass::Recon))
		{
			const int32 FortPct = DefUnit->FortifyTurns >= 2 ? 40 : 20;
			DefBonus += FortPct;
			OutPreview.Modifiers.Add(FString::Printf(TEXT("Fortified: +%d%%"), FortPct));
		}
	}
	OutPreview.DefenderEffectiveStrength100 = FMath::Max(100, DefStr100 * (100 + DefBonus) / 100);

	const double Ratio = static_cast<double>(OutPreview.AttackerEffectiveStrength100) / static_cast<double>(OutPreview.DefenderEffectiveStrength100);
	OutPreview.EstimatedDamageToDefender = FMath::Clamp(FMath::RoundToInt(30.0 * FMath::Exp((Ratio - 1.0) * 0.5)), 1, 100);
	OutPreview.EstimatedDamageToAttacker = bRanged ? 0 : FMath::Clamp(FMath::RoundToInt(30.0 * FMath::Exp(((1.0 / Ratio) - 1.0) * 0.5)), 1, 100);
	OutPreview.bIsRanged = bRanged;
	OutPreview.bValid = true;
	return true;
}
