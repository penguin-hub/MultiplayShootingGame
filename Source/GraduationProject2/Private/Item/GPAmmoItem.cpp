// Fill out your copyright notice in the Description page of Project Settings.


#include "Item/GPAmmoItem.h"

#include "Character/GP2Character.h"
#include "Component/CombatComponent.h"

void AGPAmmoItem::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                       UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnSphereBeginOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

	AGP2Character* GP2Character = Cast<AGP2Character>(OtherActor);
	if(GP2Character)
	{
		UCombatComponent* CombatComponent = GP2Character->GetCombatComponent();
		if(CombatComponent)
		{
			// 플레이어의 carried ammo 추가
			CombatComponent->PickupAmmoItem(WeaponType, AmmoAmount);
		}
	}

	Destroy(); // GPItem Destroyed 에서 사운드 재생
	
		
	
}
