// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Weapon/GPWeapon.h"
#include "GPProjectileWeapon.generated.h"

class AGPProjectile;

/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API AGPProjectileWeapon : public AGPWeapon
{
	GENERATED_BODY()
public:
	virtual void Fire(const FVector& HitTarget) override;
private:
	// Replicated 버전
	UPROPERTY(EditAnywhere, Category= Weapon)
	TSubclassOf<AGPProjectile> ProjectileClass;
	// not replicated 버전
	UPROPERTY(EditAnywhere, Category= Weapon)
	TSubclassOf<AGPProjectile> ServerSideRewindProjectileClass;
};
