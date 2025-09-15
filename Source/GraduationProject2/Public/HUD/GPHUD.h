// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GPHUD.generated.h"

class AGP2PlayerController;
class UInformTextWidget;
class UNotify;
class UCharacterOverlay;

//어떤 텍스쳐를 조준점으로 사용할지 알기 위한 구조체
USTRUCT()
struct FHUDPackage
{
	GENERATED_BODY()

public:
	UTexture2D* CrosshairCenter;
	UTexture2D* CrosshairLeft;
	UTexture2D* CrosshairRight;
	UTexture2D* CrosshairTop;
	UTexture2D* CrosshairBottom;
	float CrosshairSpread; // 어떻게 spread 해야 하는지
	FLinearColor CrosshairColor; //Combat Component 에서 set
};

/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API AGPHUD : public AHUD
{
	GENERATED_BODY()

public:

	//called every frame
	virtual void DrawHUD() override;

	UPROPERTY(EditAnywhere)
	TSubclassOf<UUserWidget> CharacterOverlayClass;
	UPROPERTY()
	UCharacterOverlay* CharacterOverlay;

	void AddCharacterOverlay();

	UPROPERTY(EditAnywhere)
	TSubclassOf<UUserWidget> NotifyClass;
	UPROPERTY()
	UNotify* Notify;

	void AddNotify();

	// Kill, Death 정보 화면에 제공
	void AddInformAnnouncement(FString Kill, FString Death);

	bool bInitNotify = false;
protected:
	virtual void BeginPlay() override;
	

private:
	UPROPERTY()
	APlayerController* OwningController;
	//어떤 텍스쳐를 조준점으로 사용할지 알기 위한 구조체
	FHUDPackage HUDPackage;

	void DrawCrosshair(UTexture2D* Texture, FVector2D ViewportCenter, FVector2D Spread, FLinearColor CrosshairColor);

	UPROPERTY(EditAnywhere)
	float CrosshairSpreadMax = 16.f;
	UPROPERTY(EditAnywhere)
	TSubclassOf<UInformTextWidget> InformTextWidgetClass;

	UPROPERTY(EditAnywhere)
	float ElimInformTIme = 3.f;
	// ElimInformTIme 만큼의 시간이 지난 후 메시지 remove
	UFUNCTION()
	void ElimInformTimerFinished(UInformTextWidget* MsgToRemove);
	UPROPERTY()
	TArray<UInformTextWidget*> ElimMsgs;
public:
	FORCEINLINE void SetHUDPackage(const FHUDPackage Package){ HUDPackage = Package;}
};
