// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "WaitingMapGameMode.generated.h"

/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API AWaitingMapGameMode : public AGameMode
{
	GENERATED_BODY()

public:
	virtual void PostLogin(APlayerController* NewPlayer) override;
};
