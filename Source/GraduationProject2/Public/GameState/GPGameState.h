// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "GPGameState.generated.h"

class AGP2PlayerState;
/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API AGPGameState : public AGameState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	void UpdateTopScore(AGP2PlayerState* ScoringPlayer);
	
	UPROPERTY(Replicated)
	TArray<AGP2PlayerState*> TopScoringPlayers;
private:

	float TopScore = 0.f;
};
