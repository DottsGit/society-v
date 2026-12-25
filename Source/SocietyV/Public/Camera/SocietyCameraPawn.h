#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SocietyCameraPawn.generated.h"

class USpringArmComponent;
class UCameraComponent;

/**
 * Civ V-faithful strategic overhead camera pawn.
 * Smooth WASD/arrow panning, zoom curve pitching flatter near ground, Q/E yaw rotation,
 * and automatic focus onto starting settler / selected unit.
 */
UCLASS()
class SOCIETYV_API ASocietyCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	ASocietyCameraPawn();

	virtual void Tick(float DeltaSeconds) override;

	void AddPanInput(const FVector2D& PanDir, float DeltaSeconds);
	void AddScreenDragPan(const FVector2D& ScreenDelta);
	void AdjustZoom(float ZoomDelta);
	void AdjustYaw(float YawDeltaDegrees);
	void FocusWorldPosition(const FVector& WorldPos);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USceneComponent> PivotRoot = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> SpringArm = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float MinZoom = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float MaxZoom = 3400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float TargetZoom = 1780.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float PanSpeed = 1600.0f;

	float TargetYaw = 0.0f;
};
