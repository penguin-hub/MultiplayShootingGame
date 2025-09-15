// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GPLagCompensationComponent.generated.h"
class AGP2PlayerController;
class AGP2Character;
// Hit Box 에 대한 정보
USTRUCT(BlueprintType)
struct FBoxInformation
{
	GENERATED_BODY()

	UPROPERTY()
	FVector Location;
	UPROPERTY()
	FRotator Rotation;
	UPROPERTY()
	FVector BoxExtent;
};
// All Hit Boxes 와 Time 저장
USTRUCT(BlueprintType)
struct FFramePackage
{
	GENERATED_BODY()

	UPROPERTY()
	float Time;
	UPROPERTY()
	TMap<FName, FBoxInformation> HitBoxInfo;
	UPROPERTY()
	AGP2Character* Character;
};
// ServerSideRewind 결과를 저장, Hit 여부와 HeadShot 여부
USTRUCT(BlueprintType)
struct FServerSideRewindResult
{
	GENERATED_BODY()

	UPROPERTY()
	bool bHitConfirmed;
	UPROPERTY()
	bool bHeadShot;
};
USTRUCT(BlueprintType)
struct FShotgunServerSideRewindResult
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<AGP2Character*, uint32> HeadShots;
	UPROPERTY()
	TMap<AGP2Character*, uint32> BodyShots;
};



UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class GRADUATIONPROJECT2_API UGPLagCompensationComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UGPLagCompensationComponent();
	friend AGP2Character;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void ShowFramePackage(const FFramePackage& FramePackage, const FColor& Color);

	

	// ServerSideRewind
	// Hitscan
	FServerSideRewindResult ServerSideRewind(AGP2Character* HitCharacter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize& HitLocation, float HitTime);
	 // Projectile
	FServerSideRewindResult ProjectileServerSideRewind(AGP2Character* HitCharacter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize100& InitialVelocity, float HitTime);
	 // Shotgun
	FShotgunServerSideRewindResult ShotgunServerSideRewind(const TArray<AGP2Character*>& HitCharacters, const FVector_NetQuantize& TraceStart, const TArray<FVector_NetQuantize>& HitLocations, float HitTime);

	// Score Request, Server RPC
	// Hitscan
	UFUNCTION(Server, Reliable)
	void ServerScoreRequest(AGP2Character* HitCharacter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize& HitLocation, float HitTime);
	// Projectile
	UFUNCTION(Server, Reliable)
	void ProjectileServerScoreRequest(AGP2Character* HitCharacter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize100& InitialVelocity, float HitTime);
	// Shotgun
	UFUNCTION(Server, Reliable)
		void ShotgunServerScoreRequest(const TArray<AGP2Character*>& HitCharacters, const FVector_NetQuantize& TraceStart, const TArray<FVector_NetQuantize>& HitLocations, float HitTime);
protected:
	// ConfirmHit
	// Hitscan, Interplate 된 Package 받아 Hit 여부 확인
	FServerSideRewindResult ConfirmHit(const FFramePackage& Package, AGP2Character* HitCharacter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize& HitLocation);
	// Projectile
	FServerSideRewindResult ProjectileConfirmHit(const FFramePackage& Package, AGP2Character* HitCharacter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize100& InitialVelocity, float HitTime);
	// Shotgun
	FShotgunServerSideRewindResult ShotgunConfirmHit(const TArray<FFramePackage>& FramePackages, const FVector_NetQuantize& TraceStart, const TArray<FVector_NetQuantize>& HitLocations);
	
	virtual void BeginPlay() override;
	void SaveFramePackage(FFramePackage& FramePackage);
	// 저장된 프레임 시간의 사이의 HitTime 을 보간하여 프레임 정보 결정
	FFramePackage InterpBetweenFrames(const FFramePackage& OlderFrame, const FFramePackage& YoungerFrame, float HitTime);
	// HitCharacter 의 박스 정보들을 저장
	void CacheBoxPositions(AGP2Character* HitCharacter, FFramePackage& OutFramePackage);
	// HitCharacter 의 박스들을 Package 의 프레임 정보대로 Move
	void MoveBoxes(AGP2Character* HitCharacter, const FFramePackage& Package);
	// HitBoxes 원래 자지로 Reset 하고 NoCollision 
	void ResetHitBoxes(AGP2Character* HitCharacter, const FFramePackage& Package);
	void EnableCharacterMeshCollision(AGP2Character* HitCharacter, ECollisionEnabled::Type CollisionEnabled);
	void SaveFramePackage();

	FFramePackage GetFrameToCheck(AGP2Character* HitCharacter, float HitTime);

	
private:
	UPROPERTY()
	AGP2Character* GP2Character;
	UPROPERTY()
	AGP2PlayerController* GP2PlayerController;

	// 특정 시간 동안의 Frame 을 저장
	TDoubleLinkedList<FFramePackage> FrameHistory;
	UPROPERTY(EditAnywhere)
	float MaxRecordTime = 4.f;
public:	
	

		
};
