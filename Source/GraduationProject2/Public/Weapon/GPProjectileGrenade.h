// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Weapon/GPProjectile.h"
#include "GPProjectileGrenade.generated.h"

/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API AGPProjectileGrenade : public AGPProjectile
{
	GENERATED_BODY()

public:
	AGPProjectileGrenade();
	virtual void Destroyed() override;
protected:
	virtual void BeginPlay() override;
	//OnProjectileBounceDelegate 에 연결하기 위한 함수
	UFUNCTION()
	void OnBounce(const FHitResult& ImpactResult, const FVector& ImpactVelocity);

private:
	UPROPERTY(EditAnywhere)
	USoundCue* BounceSoundCue;
};
