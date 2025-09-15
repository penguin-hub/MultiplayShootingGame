// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "GP2PlayerState.generated.h"

class AGP2PlayerController;
class AGP2Character;
/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API AGP2PlayerState : public APlayerState
{
	GENERATED_BODY()
public:
	virtual void OnRep_Score() override; //Score 변수 기본 내장
	UFUNCTION()
	virtual void OnRep_Death();
	void AddScore(float forAddScore); //OnRep은 서버->클라이언트 만 작동하기 때문에 서버에서 Score 를 바꿔줄 함수 필요
	void AddDeath(int32 DeathAmount);
	
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
private:
	UPROPERTY()
	AGP2Character* GP2Character;
	UPROPERTY()
	AGP2PlayerController* GP2PlayerController;

	UPROPERTY(ReplicatedUsing= OnRep_Death)
	int32 Death;
};
