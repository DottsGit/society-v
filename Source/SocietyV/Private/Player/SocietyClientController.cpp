#include "Player/SocietyClientController.h"
#include "Camera/SocietyCameraPawn.h"
#include "Rendering/SocietyHexMapActor.h"
#include "Simulation/SocietySimulation.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"

ASocietyClientController::ASocietyClientController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void ASocietyClientController::BeginPlay()
{
	Super::BeginPlay();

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
	InputComponent->BindKey(EKeys::B, IE_Pressed, this, &ASocietyClientController::OnFoundCityPressed);
	InputComponent->BindKey(EKeys::F, IE_Pressed, this, &ASocietyClientController::OnFortifyPressed);
	InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ASocietyClientController::OnSkipUnitPressed);
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ASocietyClientController::OnEndTurnPressed);
	InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ASocietyClientController::OnResetTimerPressed);
	InputComponent->BindKey(EKeys::I, IE_Pressed, this, &ASocietyClientController::OnBuildImprovementPressed);
	InputComponent->BindKey(EKeys::T, IE_Pressed, this, &ASocietyClientController::OnSetResearchMiningPressed);
}

void ASocietyClientController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	if (!IsLocalController())
	{
		return;
	}

	// Strategic camera WASD / Arrow pan & Q/E rotation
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

	const float T = (12.0f - WorldOrigin.Z) / WorldDir.Z;
	if (T <= 0.0f)
	{
		return false;
	}
	const FVector HitPoint = WorldOrigin + WorldDir * T;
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

void ASocietyClientController::HandleViewUpdated(const FSocietyPlayerView& View)
{
	// On initial join/hotjoin, focus camera on player's starting settler or capital
	if (!bHasFocusedInitialStart)
	{
		if (ASocietyCameraPawn* CamPawn = Cast<ASocietyCameraPawn>(GetPawn()))
		{
			const float Radius = HexMapActor ? HexMapActor->HexRadius : 100.0f;
			for (const FCityState& C : View.KnownCities)
			{
				if (C.OwnerPlayerId == View.ViewerPlayerId)
				{
					CamPawn->FocusWorldPosition(C.Coord.ToWorldPosition(Radius, 0.0f));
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
						CamPawn->FocusWorldPosition(U.Coord.ToWorldPosition(Radius, 0.0f));
						SelectedUnitId = U.UnitId;
						SelectedHex = U.Coord;
						bHasSelectedHex = true;
						bHasFocusedInitialStart = true;
						break;
					}
				}
			}
		}
	}

	// Verify selected unit still exists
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
}

void ASocietyClientController::HandleCommandAck(const FNetCommandAck& Ack)
{
	if (Ack.Result == ESocietyCommandResult::Success)
	{
		LastStatusBanner = FString::Printf(TEXT("Command #%d synced (Rev %lld)"), Ack.CommandId, Ack.NewRevision);
	}
	else
	{
		LastStatusBanner = FString::Printf(TEXT("Action rejected (%d): %s"), static_cast<int32>(Ack.Result), *Ack.Message);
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
					// Fog-safe client path check (impossible to radar hidden enemy units)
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
	FHexCoord Clicked;
	if (!PickHexUnderCursor(Clicked))
	{
		return;
	}

	SelectedHex = Clicked;
	bHasSelectedHex = true;
	SelectedUnitId = INDEX_NONE;
	SelectedCityId = INDEX_NONE;

	// Select own unit on clicked hex (preferring next unit if cycling)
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
	if (SelectedUnitId == INDEX_NONE)
	{
		return;
	}
	FHexCoord Target;
	if (!PickHexUnderCursor(Target))
	{
		return;
	}

	// Check if target contains an enemy unit or enemy city -> AttackHex, else MoveUnit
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
	if (ASocietyCameraPawn* Cam = Cast<ASocietyCameraPawn>(GetPawn())) Cam->AdjustZoom(1.0f);
}

void ASocietyClientController::OnZoomOut()
{
	if (ASocietyCameraPawn* Cam = Cast<ASocietyCameraPawn>(GetPawn())) Cam->AdjustZoom(-1.0f);
}

void ASocietyClientController::OnFoundCityPressed()
{
	if (SelectedUnitId == INDEX_NONE) return;
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::FoundCity;
	Cmd.ActorId = SelectedUnitId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::OnFortifyPressed()
{
	if (SelectedUnitId == INDEX_NONE) return;
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::FortifyUnit;
	Cmd.ActorId = SelectedUnitId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::OnSkipUnitPressed()
{
	if (SelectedUnitId == INDEX_NONE) return;
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::SkipUnit;
	Cmd.ActorId = SelectedUnitId;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::OnEndTurnPressed()
{
	FSocietyCommand Cmd;
	Cmd.Type = LocalView.SelfPlayer.bTurnReady ? ESocietyCommandType::UnreadyTurn : ESocietyCommandType::EndTurn;
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::OnResetTimerPressed()
{
	Server_RequestResetTurnTimer();
}

void ASocietyClientController::OnBuildImprovementPressed()
{
	if (SelectedUnitId == INDEX_NONE) return;
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::BuildImprovement;
	Cmd.ActorId = SelectedUnitId;
	Cmd.TargetDefId = TEXT("IMP_FARM");
	SubmitLocalCommand(Cmd);
}

void ASocietyClientController::OnSetResearchMiningPressed()
{
	FSocietyCommand Cmd;
	Cmd.Type = ESocietyCommandType::SetResearch;
	Cmd.TargetDefId = TEXT("TECH_MINING");
	SubmitLocalCommand(Cmd);
}
