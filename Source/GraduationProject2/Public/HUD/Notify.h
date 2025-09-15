// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Notify.generated.h"

class AGPHUD;
class UTextBlock;
/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API UNotify : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(meta=(BindWidget))
	UTextBlock* WarmupTime;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* NotifyText;

	UPROPERTY(meta=(BindWidget))
	UTextBlock* InfoText;
	UPROPERTY()
	AGPHUD* GPHUD;

};
