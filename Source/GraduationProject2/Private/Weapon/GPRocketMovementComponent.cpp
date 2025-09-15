// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/GPRocketMovementComponent.h"

UProjectileMovementComponent::EHandleBlockingHitResult UGPRocketMovementComponent::HandleBlockingHit(
	const FHitResult& Hit, float TimeTick, const FVector& MoveDelta, float& SubTickTimeRemaining)
{
	Super::HandleBlockingHit(Hit, TimeTick, MoveDelta, SubTickTimeRemaining);
	return EHandleBlockingHitResult::AdvanceNextSubstep;
}

void UGPRocketMovementComponent::HandleImpact(const FHitResult& Hit, float TimeSlice, const FVector& MoveDelta)
{
	// 로켓이 멈추지 않고 폭발만 한다.
}
