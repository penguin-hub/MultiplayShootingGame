// Fill out your copyright notice in the Description page of Project Settings.


#include "HUD/GPHUD.h"

#include "GP2PlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Chaos/ChaosPerfTest.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "GameFramework/PlayerController.h"
#include "HUD/CharacterOverlay.h"
#include "HUD/InformTextWidget.h"
#include "HUD/Notify.h"


void AGPHUD::BeginPlay()
{
	Super::BeginPlay();
}

void AGPHUD::AddCharacterOverlay()
{
	if(CharacterOverlay)
	{
		return;
	}
	AGP2PlayerController* PlayerController =  Cast<AGP2PlayerController>(GetOwningPlayerController());
	if(PlayerController && CharacterOverlayClass)
	{
		CharacterOverlay = CreateWidget<UCharacterOverlay>(PlayerController, CharacterOverlayClass);
		CharacterOverlay->AddToViewport();
	}
}

void AGPHUD::AddNotify()
{
	if(Notify)
	{
		return;
	}
	APlayerController* PlayerController =  GetOwningPlayerController();
	if(PlayerController && NotifyClass)
	{
		Notify = CreateWidget<UNotify>(PlayerController, NotifyClass);
		Notify->AddToViewport();
		Notify->GPHUD = this;
		bInitNotify = true;
	}
}

void AGPHUD::AddInformAnnouncement(FString Kill, FString Death)
{
	OwningController = OwningController == nullptr ? GetOwningPlayerController() : OwningController;
	if(OwningController && InformTextWidgetClass)
	{
		UInformTextWidget* InformTextWidget = CreateWidget<UInformTextWidget>(OwningController, InformTextWidgetClass);
		if(InformTextWidget)
		{
			InformTextWidget->SetElimInformText(Kill, Death);
			InformTextWidget->AddToViewport();

			// UInformTextWidget 의 Inform Box 위치 조정
			for(auto Msg : ElimMsgs)
			{
				if(Msg && Msg->InformBox)
				{
					UCanvasPanelSlot* CanvasPanelSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(Msg->InformBox);
					if(CanvasPanelSlot)
					{
						FVector2D Position = CanvasPanelSlot->GetPosition();
						FVector2D NewPosition(CanvasPanelSlot->GetPosition().X, Position.Y - CanvasPanelSlot->GetSize().Y);
						CanvasPanelSlot->SetPosition(NewPosition);
					}
				}
			}
			
			ElimMsgs.Add(InformTextWidget);

			FTimerHandle ElimMsgTimer;
			FTimerDelegate ElimMsgDelegate;
			ElimMsgDelegate.BindUFunction(this, FName("ElimInformTimerFinished"), InformTextWidget);
			GetWorldTimerManager().SetTimer(ElimMsgTimer, ElimMsgDelegate, ElimInformTIme, false);
		}
	}
}

//called every frame
void AGPHUD::DrawHUD()
{
	Super::DrawHUD();

	FVector2D ViewportSize;
	if(GEngine)
	{
		//Get Viewport Center
		GEngine->GameViewport->GetViewportSize(ViewportSize);
		const FVector2D ViewportCenter(ViewportSize.X / 2.f, ViewportSize.Y / 2.f);

		float SpreadSclaed = CrosshairSpreadMax * HUDPackage.CrosshairSpread;
		
		if(HUDPackage.CrosshairCenter)
		{
			FVector2D Spread(0.f, 0.f);
			DrawCrosshair(HUDPackage.CrosshairCenter, ViewportCenter, Spread, HUDPackage.CrosshairColor);
		}
		if(HUDPackage.CrosshairLeft)
		{
			FVector2D Spread(-SpreadSclaed, 0.f);
			DrawCrosshair(HUDPackage.CrosshairLeft, ViewportCenter, Spread, HUDPackage.CrosshairColor);
		}
		if(HUDPackage.CrosshairRight)
		{
			FVector2D Spread(SpreadSclaed, 0.f);
			DrawCrosshair(HUDPackage.CrosshairRight, ViewportCenter, Spread, HUDPackage.CrosshairColor);
		}
		if(HUDPackage.CrosshairBottom)
		{
			FVector2D Spread(0.f, SpreadSclaed);
			DrawCrosshair(HUDPackage.CrosshairBottom, ViewportCenter, Spread, HUDPackage.CrosshairColor);
		}
		if(HUDPackage.CrosshairTop)
		{
			FVector2D Spread(0.f, -SpreadSclaed);
			DrawCrosshair(HUDPackage.CrosshairTop, ViewportCenter, Spread, HUDPackage.CrosshairColor);
		}
	}
}



void AGPHUD::DrawCrosshair(UTexture2D* Texture, FVector2D ViewportCenter, FVector2D Spread, FLinearColor CrosshairColor)
{
	//왼쪽위가 중앙에 오게 됨 따라서 왼쪽 과 위로 절반씩 이동해주어야함
	//UV coordinates left top (0,0)
	const float TextureWidth = Texture->GetSizeX();
	const float TextureHeight = Texture->GetSizeY();
	const FVector2D TextureDrawPoint(ViewportCenter.X - (TextureWidth/2.f) + Spread.X, ViewportCenter.Y - (TextureHeight/2.f) + Spread.Y);

	DrawTexture(Texture, TextureDrawPoint.X, TextureDrawPoint.Y, TextureWidth, TextureHeight, 0.f, 0.f, 1.f, 1.f, CrosshairColor);	
}

void AGPHUD::ElimInformTimerFinished(UInformTextWidget* MsgToRemove)
{
	if(MsgToRemove)
	{
		MsgToRemove->RemoveFromParent();
	}
}
