// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/GPHitScanWeapon.h"

#include "Character/GP2Character.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundCue.h"
#include "Weapon/WeaponType.h"

#include "DrawDebugHelpers.h"
#include "GP2PlayerController.h"
#include "Component/GPLagCompensationComponent.h"

void AGPHitScanWeapon::Fire(const FVector& HitTarget)
{
	Super::Fire(HitTarget);
	
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if(OwnerPawn == nullptr) return;
	AController* InstigatorController = OwnerPawn->GetController();

	const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName("MuzzleFlash");
	if(MuzzleFlashSocket)
	{
		FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
		FVector Start = SocketTransform.GetLocation();

		FHitResult FireHit;
		WeaponTraceHit(Start, HitTarget, FireHit);

		// Applay Damage
		AGP2Character* GP2Character = Cast<AGP2Character>(FireHit.GetActor());
		if(GP2Character && InstigatorController)
		{
			
			// Server
			if(HasAuthority() && (!bUseServerSideRewind || OwnerPawn->IsLocallyControlled()))
			{

				const float CheckDamage = FireHit.BoneName.ToString() == FString("head") ? HeadShotDamage : Damage;
				
				
				UGameplayStatics::ApplyDamage(GP2Character, CheckDamage, InstigatorController, this, UDamageType::StaticClass());
			}
			// Client, ServerSideRewind
			if (!HasAuthority() && bUseServerSideRewind)
			{
				GP2OwnerCharacter = GP2OwnerCharacter == nullptr ? Cast<AGP2Character>(OwnerPawn) : GP2OwnerCharacter;
				GP2OwnerPlayerController = GP2OwnerPlayerController == nullptr ? Cast<AGP2PlayerController>(InstigatorController) : GP2OwnerPlayerController;
				if(GP2OwnerCharacter && GP2OwnerPlayerController && GP2OwnerCharacter->GetLagCompensationComponent() && GP2OwnerCharacter->IsLocallyControlled())
				{
					// Server  Side Rewind 하여 Hit 여부 판정
					GP2OwnerCharacter->GetLagCompensationComponent()->ServerScoreRequest(GP2Character, Start, HitTarget, GP2OwnerPlayerController->GetServerTime() - GP2OwnerPlayerController->STT);
				}
			}
			
		}
		// Impact Particle 효과
		if(ImpactParticle)
		{
			UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ImpactParticle, FireHit.ImpactPoint, FireHit.ImpactNormal.Rotation());
		}
		if(HitSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, HitSound, FireHit.ImpactPoint);
		}
		
		if(MuzzleFlash)
		{
			UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), MuzzleFlash, SocketTransform);
		}
		if(FireSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, FireSound, GetActorLocation());
		}
	}
}

void AGPHitScanWeapon::WeaponTraceHit(const FVector& TraceStart, const FVector& HitTarget, FHitResult& OutHitResult)
{
	UWorld* World = GetWorld();
	if(World)
	{
		FVector End;
		
		End = TraceStart + (HitTarget - TraceStart) * 1.25f; // Hit 표면 보다는 좀 더 멀리하여 안정적으로함
		
		// 라인 트레이싱
		World->LineTraceSingleByChannel(OutHitResult, TraceStart, End, ECC_Visibility);
		FVector BeamEnd = End;
		
		if(OutHitResult.bBlockingHit)
		{
			BeamEnd = OutHitResult.ImpactPoint;
		}
		else
		{
			OutHitResult.ImpactPoint = End;
		}

		// Draw Debug Sphere
		DrawDebugSphere(GetWorld(), BeamEnd, 16.f, 12, FColor::Orange, true);
		
		// Beam Particle
		if(BeamParticle)
		{
			UParticleSystemComponent* Beam = UGameplayStatics::SpawnEmitterAtLocation(World, BeamParticle, TraceStart, FRotator::ZeroRotator, true);
			if(Beam)
			{
				Beam->SetVectorParameter(FName("Target"), BeamEnd);
			}
		}
	}
}



