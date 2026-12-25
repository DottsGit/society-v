#include "Camera/SocietyCameraPawn.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"

ASocietyCameraPawn::ASocietyCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	PivotRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PivotRoot"));
	RootComponent = PivotRoot;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(PivotRoot);
	SpringArm->TargetArmLength = TargetZoom;
	SpringArm->bDoCollisionTest = false;
	SpringArm->SetRelativeRotation(FRotator(-44.0f, 0.0f, 0.0f));
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 12.0f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);
	Camera->FieldOfView = 38.0f; // Authentic Civ V panoramic tabletop FOV
}

void ASocietyCameraPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetZoom, DeltaSeconds, 10.0f);

	// Smoothly flatten pitch as you zoom closer (Civ V strategic feel: -36 deg close -> -56 deg high)
	const float ZoomAlpha = FMath::Clamp((SpringArm->TargetArmLength - MinZoom) / FMath::Max(1.0f, MaxZoom - MinZoom), 0.0f, 1.0f);
	const float Pitch = FMath::Lerp(-36.0f, -56.0f, ZoomAlpha);
	const FRotator CurRot = SpringArm->GetRelativeRotation();
	const FRotator DesiredRot(Pitch, TargetYaw, 0.0f);
	SpringArm->SetRelativeRotation(FMath::RInterpTo(CurRot, DesiredRot, DeltaSeconds, 10.0f));
}

void ASocietyCameraPawn::AddPanInput(const FVector2D& PanDir, float DeltaSeconds)
{
	if (PanDir.IsNearlyZero())
	{
		return;
	}
	const float ZoomScale = FMath::Clamp(SpringArm->TargetArmLength / 1200.0f, 0.45f, 2.8f);
	const FRotator YawRot(0.0f, TargetYaw, 0.0f);
	const FVector Forward = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

	const FVector Delta = (Forward * PanDir.Y + Right * PanDir.X) * PanSpeed * ZoomScale * DeltaSeconds;
	AddActorWorldOffset(FVector(Delta.X, Delta.Y, 0.0f));
}

void ASocietyCameraPawn::AddScreenDragPan(const FVector2D& ScreenDelta)
{
	if (ScreenDelta.IsNearlyZero()) return;
	// Screen-space drag panning (pulling map smoothly under cursor like grabbing a tabletop map!)
	const float ZoomScale = FMath::Clamp(SpringArm->TargetArmLength / 1100.0f, 0.45f, 3.0f);
	const FRotator YawRot(0.0f, TargetYaw, 0.0f);
	const FVector Forward = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
	const FVector Right   = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
	const FVector Offset  = (Forward * ScreenDelta.Y - Right * ScreenDelta.X) * (1.25f * ZoomScale);
	AddActorWorldOffset(FVector(Offset.X, Offset.Y, 0.0f));
}

void ASocietyCameraPawn::AdjustZoom(float ZoomDelta)
{
	TargetZoom = FMath::Clamp(TargetZoom - ZoomDelta * 180.0f, MinZoom, MaxZoom);
}

void ASocietyCameraPawn::AdjustYaw(float YawDeltaDegrees)
{
	TargetYaw += YawDeltaDegrees;
}

void ASocietyCameraPawn::FocusWorldPosition(const FVector& WorldPos)
{
	SetActorLocation(FVector(WorldPos.X, WorldPos.Y, 0.0f));
}
