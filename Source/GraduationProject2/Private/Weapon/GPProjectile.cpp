// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/GPProjectile.h"

#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "Character/GP2Character.h"
#include "Components/BoxComponent.h"

#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundCue.h"
#include "GraduationProject2/GraduationProject2.h"

AGPProjectile::AGPProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBox"));
	SetRootComponent(CollisionBox);
	CollisionBox->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	CollisionBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	CollisionBox->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	CollisionBox->SetCollisionResponseToChannel(ECC_SkeletalMesh, ECR_Block); //커스텀 채널을 사용
	
	//ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovementComponent"));
	//ProjectileMovementComponent->bRotationFollowsVelocity = true;
}

void AGPProjectile::BeginPlay()
{
	Super::BeginPlay();


	if (ProjectileTraceEffect)
	{
		ProjectileTraceEffectComponent = UGameplayStatics::SpawnEmitterAttached(ProjectileTraceEffect, CollisionBox, FName(),
			GetActorLocation(), GetActorRotation(), EAttachLocation::KeepWorldPosition);
	}

	if(HasAuthority())
	{
		//서버에서만 바인딩 Hit 이벤트 서버에서만 발생
		CollisionBox->OnComponentHit.AddDynamic(this, &AGPProjectile::OnHit);
	}
}

void AGPProjectile::Destroyed()
{
	Super::Destroyed();
	
	if(ImpactParticles)
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ImpactParticles, GetActorTransform());
	}
	if(ImpactSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ImpactSound, GetActorLocation());
	}
}

//서버에서만 call
void AGPProjectile::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
                          FVector NormalImpulse, const FHitResult& Hit)
{

	/* OnRep_Health 로 대체
	AGP2Character* GP2Character = Cast<AGP2Character>(OtherActor);
	if(GP2Character)
	{
		GP2Character->MulticastHit();
	}
	*/
	
	
	//replicated actor 의 Destruction 은 클라이언트들에게 모두 propagate 된다
	Destroy();
}

void AGPProjectile::SpawnTrail()
{
	if(TrailSystem)
	{
		TrailSystemComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(TrailSystem, GetRootComponent(), FName(), GetActorLocation(), GetActorRotation(), EAttachLocation::KeepWorldPosition, false);
	}
}

void AGPProjectile::DestroyTimerFinished()
{
	Destroy();
}

void AGPProjectile::StartDestroyTimer()
{
	//타이머 이후에 나이아가라 시스템 사라지게
	GetWorldTimerManager().SetTimer(DestroyTimer, this, &AGPProjectile::DestroyTimerFinished,DestroyTime);
}

void AGPProjectile::ExplodeDamage()
{
	
	//Weapon 에서 Fire 할 때 Owner 설정
	APawn* FirePawn = GetInstigator();
	if(FirePawn && HasAuthority())
	{
		AController* FireController = FirePawn->GetController();
		if(FireController)
		{
			//inner Radius 와 outer raidus 반경의 액터들 거리에 따라 대미지를 받음
			UGameplayStatics::ApplyRadialDamageWithFalloff(this, Damage, 10.f, GetActorLocation(),
				DamageInnerRadius, DamageOuterRadius, 1.f, UDamageType::StaticClass(), TArray<AActor*>(), this, FireController);
			
		}
	}
}

void AGPProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

