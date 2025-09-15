// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Item/GPItem.h"
#include "GPSpeedItem.generated.h"

/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API AGPSpeedItem : public AGPItem
{
	GENERATED_BODY()


protected:
	virtual void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;

private:
	UPROPERTY(EditAnywhere)
	float BaseSpeedUp = 1600.f;

	UPROPERTY(EditAnywhere)
	float CrouchSpeedUp = 850.f;

	UPROPERTY(EditAnywhere)
	float SpeedUpTime = 30.f;
};
