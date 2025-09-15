// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GPEffectComponent.generated.h"


class AGP2Character;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class GRADUATIONPROJECT2_API UGPEffectComponent : public UActorComponent // 캐릭터에 컴포넌트 추가하여 특정 효과를 주는 컴포넌트
{
	GENERATED_BODY()

public:	
	UGPEffectComponent();
	friend AGP2Character;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	void HPUp(float HealAmount, float HealingTime);
	void Shield(float ShieldAmount, float ShieldTime);
	void SpeedUP(float UpBaseSpeed, float UpCrouchSpeed, float UpTime);
	void JumpUp(float UpJump, float JumpUpTime);
	void SetInitSpeed(float BaseSpeed, float CrouchSpeed);
	void SetInitJump(float Jump);
protected:
	virtual void BeginPlay() override;
	// HealingRate 에 따라 체력 서서히 업, Tick 에서 실행
	void HealRampUp(float DeltaTime);
	void ShieldRampUp(float DeltaTime);
private:
	UPROPERTY()
	AGP2Character* GP2Character;

	// HP Up
	bool bHealing = false;
	float HealingRate = 0.f;
	float AmountToHeal = 0.f;

	// Shield
	bool bShield = false;
	float ShieldRate = 0.f;
	float AmountToShield = 0.f;

	// Speed up
	FTimerHandle SpeedUpTimer;
	void ResetSpeed();
	float InitBaseSpeed;
	float InitCrouchSpeed;
	UFUNCTION(NetMulticast, Reliable)
	void MulticastSpeedUp(float BaseSpeed, float CrouchSpeed);

	// Jump up
	FTimerHandle JumpUpTimer;
	void ResetJump();
	float InitJump;
	UFUNCTION(NetMulticast, Reliable)
	void MulticastJumpUp(float UpJump);
public:	
	

		
};
