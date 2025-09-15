// Fill out your copyright notice in the Description page of Project Settings.


#include "Item/GPHealthItem.h"

#include "Character/GP2Character.h"
#include "Component/GPEffectComponent.h"

AGPHealthItem::AGPHealthItem()
{
	bReplicates = true;

	
}

void AGPHealthItem::Destroyed()
{
	Super::Destroyed();
}

void AGPHealthItem::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                         UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnSphereBeginOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

	AGP2Character* GP2Character = Cast<AGP2Character>(OtherActor);
	if(GP2Character)
	{
		// 체력 up
		UGPEffectComponent* EffectComponent = GP2Character->GetEffectComponent();
		if(EffectComponent)
		{
			EffectComponent->HPUp(HealAmount, HealingTime);
		}
	}

	Destroy();
}
