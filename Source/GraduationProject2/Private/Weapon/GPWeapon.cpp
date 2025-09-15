// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/GPWeapon.h"

#include "Weapon/WeaponType.h"
#include "GP2PlayerController.h"
#include "Character/GP2Character.h"
#include "Component/CombatComponent.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "Net/UnrealNetwork.h"
#include "Weapon/Casing.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Kismet/KismetMathLibrary.h"

AGPWeapon::AGPWeapon()
{
	PrimaryActorTick.bCanEverTick = false;
	//서버가 권한 가지도록 설정
	bReplicates = true;
	AActor::SetReplicateMovement(true);

	WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
	//WeaponMesh->SetupAttachment(RootComponent);
	SetRootComponent(WeaponMesh);

	WeaponMesh->SetCollisionResponseToAllChannels(ECR_Block);
	WeaponMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Custom Depth StencilValue
	WeaponMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_PURPLE);
	WeaponMesh->MarkRenderStateDirty();
	EnableCustomDepth(true);

	WeaponSphere = CreateDefaultSubobject<USphereComponent>(TEXT("AreaSphere"));
	WeaponSphere->SetupAttachment(RootComponent);
	//먼저 Enable 설정 후에 Server 에서만 Enable
	WeaponSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	WeaponSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PickupWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("PickupWidget"));
	PickupWidget->SetupAttachment(RootComponent);
}

void AGPWeapon::EnableCustomDepth(bool bEnable)
{
	if(WeaponMesh)
	{
		WeaponMesh->SetRenderCustomDepth(bEnable);
	}
}

FVector AGPWeapon::ScatterTrace(const FVector& HitTarget)
{
	const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName("MuzzleFlash");
	if(MuzzleFlashSocket == nullptr) return FVector();

	const FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
	const FVector TraceStart = SocketTransform.GetLocation();
	
		
	//Start에서 HitTarget 벡터
	const FVector ToTargetNormalized = (HitTarget - TraceStart).GetSafeNormal();
	//HitTarget 방향으로 DistanceToSphere 만큼 향하는 벡터
	const FVector SphereCenter = TraceStart + ToTargetNormalized * DistanceToSphere;
	//Sphere 안의 랜덤 포인트
	const FVector RandVector = UKismetMathLibrary::RandomUnitVector() * FMath::FRandRange(0.f, SphereRadius);
	const FVector EndLocation = SphereCenter + RandVector;
	const FVector ToEndLocation = EndLocation - TraceStart;
	
	return FVector(TraceStart + ToEndLocation * TRACE_LENGTH / ToEndLocation.Size());
}

void AGPWeapon::BeginPlay()
{
	Super::BeginPlay();

	if(PickupWidget)
	{
		PickupWidget->SetVisibility(false);
	}

	WeaponSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	WeaponSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	WeaponSphere->OnComponentBeginOverlap.AddDynamic(this, &AGPWeapon::OnSphereBeginOverlap);
	WeaponSphere->OnComponentEndOverlap.AddDynamic(this, &AGPWeapon::OnSphereEndOverlap);
}



void AGPWeapon::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                     UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AGP2Character* GPCharacter = Cast<AGP2Character>(OtherActor);
	if(GPCharacter)
	{
		GPCharacter->SetOverlappingWeapon(this);
	}
}

void AGPWeapon::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	AGP2Character* GPCharacter = Cast<AGP2Character>(OtherActor);
	if(GPCharacter)
	{
		GPCharacter->SetOverlappingWeapon(nullptr);
	}
}

void AGPWeapon::SpendRound()
{
	// Client Side Prediction
	//0 아래로 가지 않게 제한
	Ammo = FMath::Clamp(Ammo - 1, 0, MagCapactiy);
	SetHUDAmmo();
	
	// Server Authoriy 버전을 client 들에게 전달
	if(HasAuthority())
	{
		ClientUpdateAmmo(Ammo);
	}
	else
	{
		// Server replication 아직 오지 않음
		++Sequence;
	}
}

void AGPWeapon::ClientUpdateAmmo_Implementation(int32 ServerAmmo)
{
	if(HasAuthority()) return;
	// Server reconciliation 
	Ammo = ServerAmmo;
	--Sequence;
	Ammo -= Sequence;
	SetHUDAmmo();
}

void AGPWeapon::AddAmmo(int32 AmmoToAdd)
{
	Ammo = FMath::Clamp(Ammo + AmmoToAdd, 0, MagCapactiy);
	SetHUDAmmo(); //Server HUD 업데이트용
	ClientAddAmmo(AmmoToAdd);
}

void AGPWeapon::ClientAddAmmo_Implementation(int32 AmmoToAdd)
{
	if(HasAuthority()) return;
	Ammo = FMath::Clamp(Ammo + AmmoToAdd, 0, MagCapactiy);
	GP2OwnerCharacter = GP2OwnerCharacter == nullptr ? Cast<AGP2Character>(GetOwner()) : GP2OwnerCharacter;
	if(GP2OwnerCharacter && GP2OwnerCharacter->GetCombatComponent() && IsAmmoFull())
	{
		GP2OwnerCharacter->GetCombatComponent()->JumpToShotgunEnd();
	}
	SetHUDAmmo();
}

void AGPWeapon::OnRep_Owner()
{
	Super::OnRep_Owner();
	if(Owner == nullptr)
	{
		GP2OwnerCharacter = nullptr;
		GP2OwnerPlayerController = nullptr;
	}
	else
	{
		GP2OwnerCharacter = GP2OwnerCharacter == nullptr ? Cast<AGP2Character>(Owner) : GP2OwnerCharacter;
		if(GP2OwnerCharacter && GP2OwnerCharacter->GetEquippedWeapon() && GP2OwnerCharacter->GetEquippedWeapon() == this)
		{
			//Server 는 CombatComponent 의 EquipWeapon() 에서 처리
			SetHUDAmmo();
		}
	}
}

void AGPWeapon::SetHUDAmmo()
{
	GP2OwnerCharacter = GP2OwnerCharacter == nullptr ? Cast<AGP2Character>(GetOwner()) : GP2OwnerCharacter;
	if(GP2OwnerCharacter)
	{
		GP2OwnerPlayerController = GP2OwnerPlayerController == nullptr ? Cast<AGP2PlayerController>(GP2OwnerCharacter->Controller) : GP2OwnerPlayerController;
		if(GP2OwnerPlayerController)
		{
			GP2OwnerPlayerController->SetHUDWeaponAmmo(Ammo);
		}
	}
}

//Server
void AGPWeapon::SetWeaponState(EWeaponState State)
{
	WeaponState = State;
	OnWeaponStateSet();
}

void AGPWeapon::OnPingHigh(bool bPingisHigh)
{
	// Ping 이 기준 보다 높으면 ServerSideRewind 사용하지 않는다.
	bUseServerSideRewind = !bPingisHigh;
}

//Client
void AGPWeapon::OnRep_WeaponState()
{
	OnWeaponStateSet();
}

void AGPWeapon::OnWeaponStateSet()
{
	switch (WeaponState)
	{
	case EWeaponState::EWS_Equipped:
		OnEquipped();
		break;
	case EWeaponState::EWS_EquippedSecond:
		OnEquippedSecond();
		break;
	case EWeaponState::EWS_Dropped:
		OnDropped();
		break;
	}
}

void AGPWeapon::OnEquipped()
{
	ShowPickupWidget(false);
	WeaponSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMesh->SetSimulatePhysics(false);
	WeaponMesh->SetEnableGravity(false);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	//SMG 일 때 끈의 물리 활성화
	if(WeaponType == EWeaponType::EWT_SMG)
	{
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		WeaponMesh->SetEnableGravity(true);
		WeaponMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	}
	EnableCustomDepth(false);

	GP2OwnerCharacter = GP2OwnerCharacter == nullptr ? Cast<AGP2Character>(GetOwner()) : GP2OwnerCharacter;
	if(GP2OwnerCharacter && bUseServerSideRewind)
	{
		GP2OwnerPlayerController = GP2OwnerPlayerController == nullptr ? Cast<AGP2PlayerController>(GP2OwnerCharacter->Controller) : GP2OwnerPlayerController;
		if(GP2OwnerPlayerController && HasAuthority() && !GP2OwnerPlayerController->HighPingDelegate.IsBound())
		{
			GP2OwnerPlayerController->HighPingDelegate.AddDynamic(this, &AGPWeapon::OnPingHigh);
		}
	}
}

void AGPWeapon::OnEquippedSecond()
{
	ShowPickupWidget(false);
	WeaponSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMesh->SetSimulatePhysics(false);
	WeaponMesh->SetEnableGravity(false);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	//SMG 일 때 끈의 물리 활성화
	if(WeaponType == EWeaponType::EWT_SMG)
	{
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		WeaponMesh->SetEnableGravity(true);
		WeaponMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	}
	if(WeaponMesh)
	{
		// CustomDepth 색상 변경
		WeaponMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_TAN);
		WeaponMesh->MarkRenderStateDirty();
	}

	GP2OwnerCharacter = GP2OwnerCharacter == nullptr ? Cast<AGP2Character>(GetOwner()) : GP2OwnerCharacter;
	if(GP2OwnerCharacter)
	{
		GP2OwnerPlayerController = GP2OwnerPlayerController == nullptr ? Cast<AGP2PlayerController>(GP2OwnerCharacter->Controller) : GP2OwnerPlayerController;
		if(GP2OwnerPlayerController && HasAuthority() && GP2OwnerPlayerController->HighPingDelegate.IsBound())
		{
			GP2OwnerPlayerController->HighPingDelegate.RemoveDynamic(this, &AGPWeapon::OnPingHigh);
		}
	}
}

void AGPWeapon::OnDropped()
{
	if(HasAuthority())
	{
		WeaponSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	WeaponMesh->SetSimulatePhysics(true);
	WeaponMesh->SetEnableGravity(true);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	WeaponMesh->SetCollisionResponseToAllChannels(ECR_Block);
	WeaponMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	WeaponMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	// CustomDepth 활성화
	WeaponMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_PURPLE);
	WeaponMesh->MarkRenderStateDirty();
	EnableCustomDepth(true);

	GP2OwnerCharacter = GP2OwnerCharacter == nullptr ? Cast<AGP2Character>(GetOwner()) : GP2OwnerCharacter;
	if(GP2OwnerCharacter)
	{
		GP2OwnerPlayerController = GP2OwnerPlayerController == nullptr ? Cast<AGP2PlayerController>(GP2OwnerCharacter->Controller) : GP2OwnerPlayerController;
		if(GP2OwnerPlayerController && HasAuthority() && GP2OwnerPlayerController->HighPingDelegate.IsBound())
		{
			GP2OwnerPlayerController->HighPingDelegate.RemoveDynamic(this, &AGPWeapon::OnPingHigh);
		}
	}
}

bool AGPWeapon::IsAmmoEmpty()
{
	return Ammo <= 0;
}

bool AGPWeapon::IsAmmoFull()
{
	return Ammo == MagCapactiy;
}

void AGPWeapon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AGPWeapon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AGPWeapon, WeaponState);
	DOREPLIFETIME_CONDITION(AGPWeapon, bUseServerSideRewind, COND_OwnerOnly);
}

void AGPWeapon::ShowPickupWidget(bool bShowWidget)
{
	if (PickupWidget)
	{
		PickupWidget->SetVisibility(bShowWidget);
	}
}

void AGPWeapon::Dropped()
{
	SetWeaponState(EWeaponState::EWS_Dropped);
	FDetachmentTransformRules DetachmentTransformRules(EDetachmentRule::KeepWorld, true);
	WeaponMesh->DetachFromComponent(DetachmentTransformRules);
	SetOwner(nullptr);
	GP2OwnerCharacter = nullptr;
	GP2OwnerPlayerController = nullptr;
}

void AGPWeapon::Fire(const FVector& HitTarget)
{
	// Locally 실행
	if(FireAnimation)
	{
		//애니메이션 재생, 루프 false
		WeaponMesh->PlayAnimation(FireAnimation, false);
	}
	if(CasingClass)
	{
		const USkeletalMeshSocket* AmmoEjectSocket = WeaponMesh->GetSocketByName(FName("AmmoEject"));
		if(AmmoEjectSocket)
		{
			//어디에 Casing spawn 할 지
			FTransform SocketTransform = AmmoEjectSocket->GetSocketTransform(WeaponMesh);
			
			UWorld* World = GetWorld();
			if(World)
			{
				World->SpawnActor<ACasing>(CasingClass, SocketTransform.GetLocation(),
					SocketTransform.GetRotation().Rotator());
			}
		}
	}
	// Client Prediction 사용
	//Ammo 사용
	SpendRound();
}

