// Fill out your copyright notice in the Description page of Project Settings.


#include "Item/GPItemSpawnPoint.h"

#include "Item/GPItem.h"

AGPItemSpawnPoint::AGPItemSpawnPoint()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
}

void AGPItemSpawnPoint::BeginPlay()
{
	Super::BeginPlay();
	StartSpawnItemTimer((AActor*)nullptr);
}

void AGPItemSpawnPoint::SpawnItem()
{
	int32 NumOfItemClass = ItemClasses.Num();
	if(NumOfItemClass > 0)
	{
		int32 RandSelect = FMath::RandRange(0, NumOfItemClass - 1);
		SpawnedItem = GetWorld()->SpawnActor<AGPItem>(ItemClasses[RandSelect], GetActorTransform());

		if(HasAuthority() && SpawnedItem)
		{
			SpawnedItem->OnDestroyed.AddDynamic(this, &AGPItemSpawnPoint::StartSpawnItemTimer);
		}
	}
}

void AGPItemSpawnPoint::SpawnItemTimerFinished()
{
	if(HasAuthority())
	{
		SpawnItem();
	}
}

void AGPItemSpawnPoint::StartSpawnItemTimer(AActor* DestroyedActor)
{
	const float SpawnTime = FMath::FRandRange(SpawnItemTimeMin, SpawnItemTimeMax);
	GetWorldTimerManager().SetTimer(SpawnItemTimer, this, &AGPItemSpawnPoint::SpawnItemTimerFinished, SpawnTime);
}

void AGPItemSpawnPoint::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

