// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Item/GPItem.h"
#include "GPJumpItem.generated.h"

/**
 * 
 */
UCLASS()
class GRADUATIONPROJECT2_API AGPJumpItem : public AGPItem
{
	GENERATED_BODY()

protected:
	virtual void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;

private:
	UPROPERTY(EditAnywhere)
	float JumpUpAmount = 2000.f;

	UPROPERTY(EditAnywhere)
	float JumpUpTime = 15.f;
};
