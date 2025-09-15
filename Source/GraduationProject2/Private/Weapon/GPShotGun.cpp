// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/GPShotGun.h"

#include "GP2PlayerController.h"
#include "Character/GP2Character.h"
#include "Component/GPLagCompensationComponent.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundCue.h"

void AGPShotGun::FireShotGun(const TArray<FVector_NetQuantize>& HitTargets)
{
	AGPWeapon::Fire(FVector()); //Fire 애니메이션과 Casing Spawn
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if(OwnerPawn == nullptr) return;
	AController* InstigatorController = OwnerPawn->GetController();

	const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName("MuzzleFlash");
	if(MuzzleFlashSocket)
	{
		const FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
		const FVector Start = SocketTransform.GetLocation();

		//Hit 한 캐릭터들과 수 Map
		TMap<AGP2Character*, uint32> HitMap;
		TMap<AGP2Character*, uint32> HeadShotHitMap;
		for(FVector_NetQuantize HitTarget : HitTargets)
		{
			FHitResult FireHit;
			WeaponTraceHit(Start, HitTarget, FireHit);

			// Hit 했다면 해당 캐릭터의 Map 변수 ++
			AGP2Character* GP2Character = Cast<AGP2Character>(FireHit.GetActor());
			if(GP2Character)
			{
				const bool bHeadShot = FireHit.BoneName.ToString() == FString("head");
				if(bHeadShot)
				{
					if(HeadShotHitMap.Contains(GP2Character))
					{
						HeadShotHitMap[GP2Character]++;
					}
					else
					{
						HeadShotHitMap.Emplace(GP2Character, 1);
					}
				}
				else
				{
					if(HitMap.Contains(GP2Character))
					{
						HitMap[GP2Character]++;
					}
					else
					{
						HitMap.Emplace(GP2Character, 1);
					}
				}
				
				// Impact Particle 효과
				if(ImpactParticle)
				{
					UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ImpactParticle, FireHit.ImpactPoint, FireHit.ImpactNormal.Rotation());
				}
				if(HitSound)
				{
					UGameplayStatics::PlaySoundAtLocation(this, HitSound,
						FireHit.ImpactPoint, .5f, FMath::FRandRange(-5.f, -5.f));
				}
			}
		}
		TArray<AGP2Character*> HitCharacters;
		// 누적 데미지 계산 저장
		TMap<AGP2Character*, float> DamageMap;
		// HitMap 의 int 에 따라 Damage 를 결정
		// body shot 계산
		for (auto HitPair : HitMap)
		{
			if(HitPair.Key)
			{
				DamageMap.Emplace(HitPair.Key, HitPair.Value * Damage);
				
				HitCharacters.Add(HitPair.Key);
			}
		}
		// head shot 계산
		for (auto HeadShotPair : HeadShotHitMap)
		{
			if(HeadShotPair.Key)
			{
				if(DamageMap.Contains(HeadShotPair.Key))
				{
					DamageMap[HeadShotPair.Key] += HeadShotPair.Value * HeadShotDamage;
				}
				else
				{
					DamageMap.Emplace(HeadShotPair.Key, HeadShotPair.Value * HeadShotDamage);
				}
				
				HitCharacters.Add(HeadShotPair.Key);
			}
		}

		for(auto DamagePair : DamageMap)
		{
			if(DamagePair.Key && InstigatorController)
			{
				// 서버일 때 Apply Damage
				if(HasAuthority() && (!bUseServerSideRewind || OwnerPawn->IsLocallyControlled()))
				{
					UGameplayStatics::ApplyDamage(DamagePair.Key, Damage * DamagePair.Value, InstigatorController, this, UDamageType::StaticClass());
				}
			}
		}

		
		
		// ServerSideRewind 버전
		if(!HasAuthority() && bUseServerSideRewind)
		{
			GP2OwnerCharacter = GP2OwnerCharacter == nullptr ? Cast<AGP2Character>(OwnerPawn) : GP2OwnerCharacter;
			GP2OwnerPlayerController = GP2OwnerPlayerController == nullptr ? Cast<AGP2PlayerController>(InstigatorController) : GP2OwnerPlayerController;
			if(GP2OwnerCharacter && GP2OwnerPlayerController && GP2OwnerCharacter->GetLagCompensationComponent() && GP2OwnerCharacter->IsLocallyControlled())
			{
				// Server  Side Rewind 하여 Hit 여부 판정
				GP2OwnerCharacter->GetLagCompensationComponent()->ShotgunServerScoreRequest(HitCharacters, Start, HitTargets, GP2OwnerPlayerController->GetServerTime() - GP2OwnerPlayerController->STT);
			}
		}
	}
}

// HitTargets 배열 받아서 채워서 반환
void AGPShotGun::ShotgunScatterTrace(const FVector& HitTarget, TArray<FVector_NetQuantize>& HitTargets)
{
	const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName("MuzzleFlash");
	if(MuzzleFlashSocket == nullptr) return;

	const FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
	const FVector TraceStart = SocketTransform.GetLocation();
	
		
	//Start에서 HitTarget 벡터
	const FVector ToTargetNormalized = (HitTarget - TraceStart).GetSafeNormal();
	//HitTarget 방향으로 DistanceToSphere 만큼 향하는 벡터
	const FVector SphereCenter = TraceStart + ToTargetNormalized * DistanceToSphere;

	
	
	for(uint32 i = 0; i < NumberOfShot; i++)
	{
		//Sphere 안의 랜덤 포인트
		const FVector RandVector = UKismetMathLibrary::RandomUnitVector() * FMath::FRandRange(0.f, SphereRadius);
		const FVector EndLocation = SphereCenter + RandVector;
		FVector ToEndLocation = EndLocation - TraceStart;
		ToEndLocation = TraceStart + ToEndLocation * TRACE_LENGTH / ToEndLocation.Size();
		
		HitTargets.Add(ToEndLocation);
	}
}

