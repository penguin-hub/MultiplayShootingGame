// Fill out your copyright notice in the Description page of Project Settings.


#include "Item/GPItem.h"

#include "Kismet/GameplayStatics.h"
#include "Sound/SoundCue.h"
#include "Components/SphereComponent.h"
#include "Weapon/WeaponType.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"

AGPItem::AGPItem()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true; // Destroyed 의 Replicated 기능을 활용하기 위해

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	ItemSphere = CreateDefaultSubobject<USphereComponent>(TEXT("ItemSphere"));
	ItemSphere->SetupAttachment(RootComponent);
	ItemSphere->SetSphereRadius(150.f);
	ItemSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ItemSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	ItemSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	ItemSphere->AddLocalOffset(FVector(0.f, 0.f, 85.f));

	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));
	ItemMesh->SetupAttachment(ItemSphere);
	ItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ItemMesh->SetRelativeScale3D(FVector(5.f, 5.f, 5.f));
	ItemMesh->SetRenderCustomDepth(true);
	ItemMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_PURPLE);

	ItemEffectComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ItemEffectComponent"));
	ItemEffectComponent->SetupAttachment(RootComponent);
}

void AGPItem::BeginPlay()
{
	Super::BeginPlay();

	// Server
	if(HasAuthority())
	{
		GetWorldTimerManager().SetTimer(BindOverlapTimer, this, &AGPItem::BindOverlapTimerFinished, BindOverlapTime);
	}
	
}

void AGPItem::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
}

void AGPItem::BindOverlapTimerFinished()
{
	// Bind Callback
	ItemSphere->OnComponentBeginOverlap.AddDynamic(this, &AGPItem::OnSphereBeginOverlap);
}

void AGPItem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	// Item 메쉬 회전
	if(ItemMesh)
	{
		ItemMesh->AddWorldRotation(FRotator(0.f, TurnRate * DeltaTime, 0.f));
	}
}

void AGPItem::Destroyed()
{
	Super::Destroyed();

	if(ItemSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ItemSound, GetActorLocation());
	}
	// Spawn 나이아가라 시스템
	if(DestroyedEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, DestroyedEffect, GetActorLocation(), GetActorRotation());
	}
}

