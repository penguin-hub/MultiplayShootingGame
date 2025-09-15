// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/GPProjectileWeapon.h"

#include "Engine/SkeletalMeshSocket.h"
#include "Weapon/GPProjectile.h"

void AGPProjectileWeapon::Fire(const FVector& HitTarget)
{
	Super::Fire(HitTarget); 
	
	APawn* InstigatorPawn = Cast<APawn>(GetOwner());
	//총의 끝 부분 소켓
	const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName(FName("MuzzleFlash"));
	UWorld* World = GetWorld();
	if(MuzzleFlashSocket && World && InstigatorPawn)
	{
		//어디에 projectile spawn 할 지
		FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
		// 총 끝 부분에서 HitTarget 까지의 방향벡터
		FVector ToHitTarget = HitTarget - SocketTransform.GetLocation();
		FRotator HitTargetRotation = ToHitTarget.Rotation();

		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = GetOwner();
		SpawnParameters.Instigator = InstigatorPawn;

		AGPProjectile* SpawnedProjectile = nullptr;
		if(bUseServerSideRewind)
		{
			if(InstigatorPawn->HasAuthority()) // 서버
			{
				if(InstigatorPawn->IsLocallyControlled()) // 서버에서 컨트롤 중인 폰, Replicated Projectile Spawn, no SSR
				{
					SpawnedProjectile = World->SpawnActor<AGPProjectile>(ProjectileClass, SocketTransform.GetLocation(), HitTargetRotation, SpawnParameters);
					SpawnedProjectile->bUseServerSideRewind = false;
					SpawnedProjectile->Damage = Damage;
					SpawnedProjectile->HeadShotDamage = HeadShotDamage;
				}
				else // 서버의 not locally controlled, no replicatedBullet, SSR
				{
					SpawnedProjectile = World->SpawnActor<AGPProjectile>(ServerSideRewindProjectileClass, SocketTransform.GetLocation(), HitTargetRotation, SpawnParameters);
					SpawnedProjectile->bUseServerSideRewind = true;
				}
			}
			else // 클라이언트
			{
				if(InstigatorPawn->IsLocallyControlled()) // 클라이언트에서 컨트롤 중인 폰, Use ReplicatedBullet and SSR
				{
					SpawnedProjectile = World->SpawnActor<AGPProjectile>(ServerSideRewindProjectileClass, SocketTransform.GetLocation(), HitTargetRotation, SpawnParameters);
					SpawnedProjectile->bUseServerSideRewind = true;
					SpawnedProjectile->TraceStart = SocketTransform.GetLocation();
					SpawnedProjectile->InitialVelocity = SpawnedProjectile->GetActorForwardVector() * SpawnedProjectile->InitialSpeed;
				}
				else //  클라이언트의 not locally controlled, no replicatedBullet, no SSR
				{
					SpawnedProjectile = World->SpawnActor<AGPProjectile>(ServerSideRewindProjectileClass, SocketTransform.GetLocation(), HitTargetRotation, SpawnParameters);
					SpawnedProjectile->bUseServerSideRewind = false;
				}
			}
		}
		else // Weapon 이 ServerSideRewind 사용하지 않을 경우
		{
			if(InstigatorPawn->HasAuthority())
			{
				SpawnedProjectile = World->SpawnActor<AGPProjectile>(ProjectileClass, SocketTransform.GetLocation(), HitTargetRotation, SpawnParameters);
				SpawnedProjectile->bUseServerSideRewind = false;
				SpawnedProjectile->Damage = Damage;

				SpawnedProjectile->HeadShotDamage = HeadShotDamage;
			}
		}
	}
}
