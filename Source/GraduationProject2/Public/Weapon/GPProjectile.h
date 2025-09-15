// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GPProjectile.generated.h"

class UNiagaraSystem;
class USoundCue;
class UProjectileMovementComponent;
class UBoxComponent;
class UParticleSystem;
class UParticleSystemComponent;
class UGPRocketMovementComponent;
class UNiagaraComponent;

UCLASS()
class GRADUATIONPROJECT2_API AGPProjectile : public AActor
{
	GENERATED_BODY()
	
public:	
	AGPProjectile();
	virtual void Tick(float DeltaTime) override;
	virtual void Destroyed() override;

	// ServerSideRewind 를 위한 변수
	bool bUseServerSideRewind = false;
	FVector_NetQuantize TraceStart;
	FVector_NetQuantize100 InitialVelocity;

	UPROPERTY(EditAnywhere)
	float InitialSpeed = 15000.f;

	// Grenades and Rockets 에서만 사용
	UPROPERTY(EditAnywhere)
	float Damage = 20.f;
	// HeadShot 데미지를 위해 사용, Grenades and Rockets X
	UPROPERTY(EditAnywhere)
	float HeadShotDamage = 40.f;

	UPROPERTY(EditAnywhere)
	UParticleSystem* ImpactParticles;

	UPROPERTY(EditAnywhere)
	USoundCue* ImpactSound;
protected:
	virtual void BeginPlay() override;
	
	//Collision Box 에 바인딩 하기 위한 델리게이트 함수
	UFUNCTION()
	virtual void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);
	
	UPROPERTY(EditAnywhere)
	UBoxComponent* CollisionBox;

	//Projectile 의 Movement 관리
	UPROPERTY(VisibleAnywhere)
	UProjectileMovementComponent* ProjectileMovementComponent;

	UPROPERTY(EditAnywhere)
	UNiagaraSystem* TrailSystem;
	UPROPERTY()
	UNiagaraComponent* TrailSystemComponent;
	void SpawnTrail();

	void DestroyTimerFinished();
	void StartDestroyTimer();

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* ProjectileMesh;

	void ExplodeDamage();

	UPROPERTY(EditAnywhere)
	float DamageInnerRadius = 200.f;
	UPROPERTY(EditAnywhere)
	float DamageOuterRadius = 500.f;

	
private:
	UPROPERTY(EditAnywhere)
	UParticleSystem* ProjectileTraceEffect;

	UPROPERTY()
	UParticleSystemComponent* ProjectileTraceEffectComponent;

	FTimerHandle DestroyTimer;

	UPROPERTY(EditAnywhere)
	float DestroyTime = 3.f;

	
public:	
	

};
