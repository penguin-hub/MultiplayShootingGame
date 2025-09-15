// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GPItem.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class USoundCue;
class USphereComponent;

UCLASS()
class GRADUATIONPROJECT2_API AGPItem : public AActor
{
	GENERATED_BODY()
	
public:	
	AGPItem();
	virtual void Tick(float DeltaTime) override;
	virtual void Destroyed() override; // 사운드, 파티클 효과 등

protected:
	virtual void BeginPlay() override;

	
	UFUNCTION()
	virtual void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	// Item 회전 속도를 위한 변수
	UPROPERTY(EditAnywhere)
	float TurnRate = 45.f;
private:
	UPROPERTY(EditAnywhere)
	USphereComponent* ItemSphere;
	// Item 주울 때 나는 소리
	UPROPERTY(EditAnywhere)
	USoundCue* ItemSound;

	UPROPERTY(EditAnywhere)
	UStaticMeshComponent* ItemMesh;

	UPROPERTY(VisibleAnywhere)
	UNiagaraComponent* ItemEffectComponent;

	UPROPERTY(EditAnywhere)
	UNiagaraSystem* DestroyedEffect;

	FTimerHandle BindOverlapTimer;
	float BindOverlapTime = 0.25f;
	void BindOverlapTimerFinished();
public:	
	

};
