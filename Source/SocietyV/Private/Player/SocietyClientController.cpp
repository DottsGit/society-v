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

	// If a synchronous local-server snapshot arrived during PostLogin before BeginPlay, render it immediately
	if (IsLocalController() && LocalView.Tiles.Num() > 0)
	{
		HandleViewUpdated(LocalView);
	}
}

void ASocietyClientController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (!InputComponent)
	{
		return;
	}

	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ASocietyClientController::OnLeftClick);
	InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ASocietyClientController::OnRightClick);
	InputComponent->BindKey(EKeys::MouseScrollUp, IE_Pressed, this, &ASocietyClientController::OnZoomIn);
	InputComponent->BindKey(EKeys::MouseScrollDown, IE_Pressed, this, &ASocietyClientController::OnZoomOut);
	InputComponent->BindKey(EKeys::B, IE_Pressed, this, &ASocietyClientController::TriggerFoundCity);
	InputComponent->BindKey(EKeys::F, IE_Pressed, this, &ASocietyClientController::TriggerFortify);
	InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ASocietyClientController::TriggerSkipUnit);
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ASocietyClientController::TriggerEndTurn);
	InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ASocietyClientController::OnResetTimerPressed);
	InputComponent->BindKey(EKeys::I, IE_Pressed, this, &ASocietyClientController::TriggerBuildImprovement);
	InputComponent->BindKey(EKeys::T, IE_Pressed, this, &ASocietyClientController::OnSetResearchMiningPressed);
	InputComponent->BindKey(EKeys::G, IE_Pressed, this, &ASocietyClientController::TriggerToggleHexGrid);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ASocietyClientController::TriggerToggleMenu);
}

void ASocietyClientController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	if (!IsLocalController())
	{
		return;
	}

	if (!bMenuOpen)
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
		}
	}

	FHexCoord Picked;
	bHasHoveredHex = PickHexUnderCursor(Picked);
	if (bHasHoveredHex)
	{
		HoveredHex = Picked;
	}
}

bool ASocietyClientController::PickHexUnderCursor(FHexCoord& OutHex) const
{
	if (LocalView.MapWidth <= 0 || LocalView.MapHeight <= 0)
	{
		return false;
	}

	FVector WorldOrigin, WorldDir;
	if (!DeprojectMousePositionToWorld(WorldOrigin, WorldDir) || FMath::IsNearlyZero(WorldDir.Z))
	{
		return false;
	}

	// Raycast against sculpted terrain surface first, falling back to Z=12 plane
	FHitResult Hit;
	FVector HitPoint = FVector::ZeroVector;
	if (GetWorld() && GetWorld()->LineTraceSingleByChannel(Hit, WorldOrigin, WorldOrigin + WorldDir * 25000.0f, ECC_Visibility))
	{
		HitPoint = Hit.ImpactPoint;
	}
	else
	{
		const float T = (12.0f - WorldOrigin.Z) / WorldDir.Z;
		if (T <= 0.0f) return false;
		HitPoint = WorldOrigin + WorldDir * T;
	}

	const float HexRadius = HexMapActor ? HexMapActor->HexRadius : 100.0f;
	FHexCoord Coord = FHexCoord::FromWorldPosition(HitPoint, HexRadius);
	if (Coord.Y < 0 || Coord.Y >= LocalView.MapHeight)
	{
		return false;
	}
	if (LocalView.bWrapX)
	{
		Coord = Coord.WrapX(LocalView.MapWidth);
	}
	else if (Coord.X < 0 || Coord.X >= LocalView.MapWidth)
	{
		return false;
	}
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
		const bool bStillExists = View.VisibleUnits.ContainsByPredicate([&](const FUnitState& U)
		{
			return U.UnitId == SelectedUnitId && U.OwnerPlayerId == View.ViewerPlayerId;
		});
		if (!bStillExists)
		{
			SelectedUnitId = INDEX_NONE;
		}
	}

	RefreshSelectionOverlay();

	// Optional headless/CI visual verification hook: pass -AutoScreenshot on command line
	static bool bScheduledAutoShot = false;
	if (!bScheduledAutoShot && FParse::Param(FCommandLine::Get(), TEXT("AutoScreenshot")))
	{
		bScheduledAutoShot = true;
		// Found capital immediately so screenshot showcases a Classical City, Cultural Borders, and Units!
		if (SelectedUnitId != INDEX_NONE)
		{
			TriggerFoundCity();
		}
		FTimerHandle ShotTimer, QuitTimer;
		GetWorldTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			ConsoleCommand(TEXT("Shot showui"));
		}), 8.0f, false);
		GetWorldTimerManager().SetTimer(QuitTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			ConsoleCommand(TEXT("Quit"));
		}), 10.0f, false);
	}
}

void ASocietyClientController::HandleCommandAck(const FNetCommandAck& Ack)
{
	if (Ack.Result == ESocietyCommandResult::Success)
	{
		LastStatusBanner = FString::Printf(TEXT("Synced Turn %d (Rev #%lld)"), LocalView.CurrentTurn, Ack.NewRevision);
	}
	else
	{
		LastStatusBanner = FString::Printf(TEXT("Action blocked: %s"), *Ack.Message);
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
				const TArray<FHexCoord> Spiral = Unit->Coord.GetSpiral(MaxStepRadius, LocalView.MapWidth, LocalView.MapHeight, LocalView.bWrapX);
				for (const FHexCoord& Cand : Spiral)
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

void ASocietyClientController::OnLeftClick()
{
	// Let clickable Art Deco HUD buttons & minimap handle click first
	float MouseX = 0.0f, MouseY = 0.0f;
	if (GetMousePosition(MouseX, MouseY))
	{
		if (ASocietyHUD* SocHUD = Cast<ASocietyHUD>(GetHUD()))
		{
			if (SocHUD->HandleLeftClick(MouseX, MouseY))
			{
				return;
			}
		}
	}
	if (bMenuOpen)
	{
		return;
	}

	FHexCoord Clicked;
	if (!PickHexUnderCursor(Clicked))
	{
		return;
	}

	SelectedHex = Clicked;
	bHasSelectedHex = true;
	SelectedUnitId = INDEX_NONE;
	SelectedCityId = INDEX_NONE;

	for (const FUnitState& U : LocalView.VisibleUnits)
	{
		if (U.OwnerPlayerId == LocalView.ViewerPlayerId && U.Coord == Clicked)
		{
			SelectedUnitId = U.UnitId;
			break;
		}
	}
	for (const FCityState& C : LocalView.KnownCities)
	{
		if (C.OwnerPlayerId == LocalView.ViewerPlayerId && C.Coord == Clicked)
		{
			SelectedCityId = C.CityId;
			break;
		}
	}

	RefreshSelectionOverlay();
}

void ASocietyClientController::OnRightClick()
{
	if (bMenuOpen || SelectedUnitId == INDEX_NONE)
	{
		return;
	}
	FHexCoord Target;
	if (!PickHexUnderCursor(Target))
	{
		return;
	}

	bool bEnemyTarget = false;
	for (const FUnitState& U : LocalView.VisibleUnits)
	{
		if (U.Coord == Target && U.OwnerPlayerId != LocalView.ViewerPlayerId)
		{
			bEnemyTarget = true;
			break;
		}
	}
	if (!bEnemyTarget)
	{
		for (const FCityState& C : LocalView.KnownCities)
		{
			if (C.Coord == Target && C.OwnerPlayerId != LocalView.ViewerPlayerId)
			{
				bEnemyTarget = true;
				break;
			}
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
	if (!bMenuOpen)
	{
		if (ASocietyCameraPawn* Cam = Cast<ASocietyCameraPawn>(GetPawn())) Cam->AdjustZoom(1.0f);
	}
}

void ASocietyClientController::OnZoomOut()
{
	if (!bMenuOpen)
	{
		if (ASocietyCameraPawn* Cam = Cast<ASocietyCameraPawn>(GetPawn())) Cam->AdjustZoom(-1.0f);
	}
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

void ASocietyClientController::TriggerEndTurn()
{
	FSocietyCommand Cmd;
	Cmd.Type = LocalView.SelfPlayer.bTurnReady ? ESocietyCommandType::UnreadyTurn : ESocietyCommandType::EndTurn;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerBuildImprovement()
{
	if (SelectedUnitId == INDEX_NONE) return;
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::BuildImprovement;
	Cmd.ActorId = SelectedUnitId;
	Cmd.TargetDefId = TEXT("IMP_FARM");
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::TriggerToggleHexGrid()
{
	if (HexMapActor)
	{
		HexMapActor->bShowHexGrid = !HexMapActor->bShowHexGrid;
		RefreshSelectionOverlay();
	}
}

void ASocietyClientController::TriggerToggleMenu()
{
	bMenuOpen = !bMenuOpen;
}

void ASocietyClientController::OnResetTimerPressed()
{
	Server_RequestResetTurnTimer();
}

void ASocietyClientController::OnSetResearchMiningPressed()
{
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::SetResearch;
	Cmd.TargetDefId = TEXT("TECH_MINING");
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::StartNewSingleplayerGame()
{
	bMenuOpen = false;
	const int32 NewSeed = FMath::RandRange(1000, 999999);
	UGameplayStatics::OpenLevel(this, TEXT("/Game/Maps/SocietyV_Main"), true, FString::Printf(TEXT("Players=6?Seed=%d"), NewSeed));
}

void ASocietyClientController::HostMultiplayerListenGame()
{
	bMenuOpen = false;
	const int32 NewSeed = FMath::RandRange(1000, 999999);
	UGameplayStatics::OpenLevel(this, TEXT("/Game/Maps/SocietyV_Main"), true, FString::Printf(TEXT("listen?Players=6?Seed=%d"), NewSeed));
}

void ASocietyClientController::JoinMultiplayerLocalhost()
{
	bMenuOpen = false;
	ClientTravel(TEXT("127.0.0.1"), TRAVEL_Absolute);
}
