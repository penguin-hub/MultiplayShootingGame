// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "GPGameMode.generated.h"

class AGP2PlayerState;

namespace MatchState
{
	extern GRADUATIONPROJECT2_API const FName Cooldown; // 매치 시간 끝나고 누가 winner 인지 표시, 그리고 쿨다운 타이머 시작
}

/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API AGPGameMode : public AGameMode
{
	GENERATED_BODY()


public:
	AGPGameMode();
	virtual void Tick(float DeltaSeconds) override;
	virtual void PlayerEliminated(class AGP2Character* ElimmedCharacter, class AGP2PlayerController* VictimController, AGP2PlayerController* AttackerController);
	virtual void RequestRespawn(ACharacter* ElimmedCharacter, AController* ElimmedController);
	void PlayerQuitGame(AGP2PlayerState* QuitPlayer);
	UPROPERTY(EditDefaultsOnly)
	float WarmupTime = 10.f;
	
	UPROPERTY(EditDefaultsOnly)
	float MatchTime = 120.f;

	UPROPERTY(EditDefaultsOnly)
	float CooldownTime = 15.f;
	
	float LevelStartingTime = 0.f;
protected:
	virtual void BeginPlay() override;

	virtual void OnMatchStateSet() override;
private:
	float CountdownTime = 0.f;

	AGP2PlayerController* BaseController;
public:
	FORCEINLINE float GetCountdownTime() const {return CountdownTime;}
};
