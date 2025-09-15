// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Item/GPItem.h"
#include "GPShieldItem.generated.h"

/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API AGPShieldItem : public AGPItem
{
	GENERATED_BODY()

protected:
	virtual void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;

private:
	UPROPERTY(EditAnywhere)
	float ShieldAmount = 100.f;
	UPROPERTY(EditAnywhere)
	float ShieldTime = 5.f;
	
};
