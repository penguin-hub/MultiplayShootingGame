// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/GPProjectileGrenade.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundCue.h"

AGPProjectileGrenade::AGPProjectileGrenade()
{
	ProjectileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Grenade Mesh"));
	ProjectileMesh->SetupAttachment(RootComponent);
	ProjectileMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovementComponent"));
	ProjectileMovementComponent->bRotationFollowsVelocity = true;
	ProjectileMovementComponent->SetIsReplicated(true);
	// Grenade 이기 때문에 Bounce 가능하도록 설정
	ProjectileMovementComponent->bShouldBounce = true;
}

void AGPProjectileGrenade::Destroyed()
{
	// Apply Damage
	ExplodeDamage();
	
	Super::Destroyed();
}

void AGPProjectileGrenade::BeginPlay()
{
	AActor::BeginPlay();

	SpawnTrail();
	StartDestroyTimer(); // Destroy Timer 끝난 후 GPProejctile 에서 Destroyed 실행되며 ImpactParticle 과 ImpactSound 재생
	//OnProjectileBounce 델리게이트에 함수 Binding
	ProjectileMovementComponent->OnProjectileBounce.AddDynamic(this, &AGPProjectileGrenade::OnBounce);
}

void AGPProjectileGrenade::OnBounce(const FHitResult& ImpactResult, const FVector& ImpactVelocity)
{
	// Bounce 될 때 BounceSound 재생
	if(BounceSoundCue)
	{
		UGameplayStatics::PlaySoundAtLocation(this, BounceSoundCue, GetActorLocation());
	}
}
