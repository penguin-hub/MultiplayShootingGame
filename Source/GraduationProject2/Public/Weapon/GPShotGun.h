// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Weapon/GPHitScanWeapon.h"
#include "GPShotGun.generated.h"

/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API AGPShotGun : public AGPHitScanWeapon
{
	GENERATED_BODY()

public:
	virtual void FireShotGun(const TArray<FVector_NetQuantize>& HitTargets);
	void ShotgunScatterTrace(const FVector& HitTarget, TArray<FVector_NetQuantize>& HitTargets);

private:

	UPROPERTY(EditAnywhere, Category= "Scatter")
	uint32 NumberOfShot = 10;

	
};
