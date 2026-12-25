#include "UI/SocietyHUD.h"
#include "UI/SSocietyCivHUD.h"
#include "Player/SocietyClientController.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWeakWidget.h"

void ASocietyHUD::BeginPlay()
{
	Super::BeginPlay();

	if (GEngine && GEngine->GameViewport)
	{
		ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
		if (PC && PC->IsLocalController())
		{
			SAssignNew(SlateHUD, SSocietyCivHUD).Controller(PC);
			GEngine->GameViewport->AddViewportWidgetContent(
				SNew(SWeakWidget).PossiblyNullContent(SlateHUD.ToSharedRef()), 10);
		}
	}
}

void ASocietyHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (SlateHUD.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveAllViewportWidgets();
		SlateHUD.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

void ASocietyHUD::RefreshSlateHUD()
{
	if (SlateHUD.IsValid())
	{
		SlateHUD->RefreshFromController();
	}
}

void ASocietyHUD::DrawHUD()
{
	Super::DrawHUD();

	const ASocietyClientController* PC = Cast<ASocietyClientController>(GetOwningPlayerController());
	if (!PC || !SlateHUD.IsValid()) return;

	const int64 Rev = PC->GetLocalView().StateRevision;
	const int32 Scr = static_cast<int32>(PC->GetActiveScreen());
	const int32 UnitId = PC->GetSelectedUnitId();
	const FHexCoord Hov = PC->HasHoveredHex() ? PC->GetHoveredHex() : FHexCoord(-999, -999);
	const bool bCtrl = PC->IsCtrlHeld();

	const int32 Nonce = PC->GetHUDStateNonce();
	const bool bMainDirty = (Rev != LastRenderedRevision || Scr != LastRenderedScreen || UnitId != LastRenderedUnit || Nonce != LastHUDNonce);
	const bool bHoverDirty = (Hov != LastHoveredHex || bCtrl != LastCtrlState);

	if (bMainDirty)
	{
		LastRenderedRevision = Rev;
		LastRenderedScreen = Scr;
		LastRenderedUnit = UnitId;
		LastHUDNonce = Nonce;
		LastHoveredHex = Hov;
		LastCtrlState = bCtrl;
		SlateHUD->RefreshFromController();
	}
	else if (bHoverDirty)
	{
		// Performance fix: mouse hovering ONLY updates lightweight tooltip/combat box, NEVER rebuilds the entire HUD!
		LastHoveredHex = Hov;
		LastCtrlState = bCtrl;
		SlateHUD->RefreshHoverWidgets();
	}
}
