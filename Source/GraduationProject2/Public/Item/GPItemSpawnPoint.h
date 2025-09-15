// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GPItemSpawnPoint.generated.h"

class AGPItem;

UCLASS()
class GRADUATIONPROJECT2_API AGPItemSpawnPoint : public AActor
{
	GENERATED_BODY()
	
public:	
	AGPItemSpawnPoint();
	virtual void Tick(float DeltaTime) override;
protected:
	virtual void BeginPlay() override;

	// Spawn 할 Item Class 들
	UPROPERTY(EditAnywhere)
	TArray<TSubclassOf<AGPItem>> ItemClasses;
	UPROPERTY()
	AGPItem* SpawnedItem;
	void SpawnItem();
	void SpawnItemTimerFinished();
	UFUNCTION()
	void StartSpawnItemTimer(AActor* DestroyedActor);

private:

	FTimerHandle SpawnItemTimer;
	UPROPERTY(EditAnywhere)
	float SpawnItemTimeMin;
	UPROPERTY(EditAnywhere)
	float SpawnItemTimeMax;
public:	
	

};
