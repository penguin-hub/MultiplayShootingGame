// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CharacterOverlay.generated.h"

class UImage;
class UTextBlock;
class UProgressBar;
/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API UCharacterOverlay : public UUserWidget
{
	GENERATED_BODY()

public: //GPHUD 에서 접근할 것이기 때문에 public

	// Health
	UPROPERTY(meta=(BindWidget))
	UProgressBar* HealthBar;
	UPROPERTY(meta=(BindWidget))
	UTextBlock* HealthText;

	// Shield
	UPROPERTY(meta=(BindWidget))
	UProgressBar* ShieldBar;
	UPROPERTY(meta=(BindWidget))
	UTextBlock* ShieldText;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* ScoreAmount;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* DeathAmount;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* WeaponAmmoAmount;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* CarriedAmmoAmount;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* MatchTimeText;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* GrenadeAmount;

	UPROPERTY(meta=(BindWidget))
	UImage* HighPingImage;
	UPROPERTY(meta=(BindWidgetAnim), Transient)
	UWidgetAnimation* HighPingAnimation;

	
};
