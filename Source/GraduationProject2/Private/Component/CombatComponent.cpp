// Fill out your copyright notice in the Description page of Project Settings.


#include "Component/CombatComponent.h"

#include "GP2PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Character/GP2Character.h"
#include "Engine/SkeletalMeshSocket.h"
#include "GameFramework/CharacterMovementComponent.h"
//#include "HUD/GPHUD.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Weapon/GPWeapon.h"
#include "Sound/SoundCue.h"
#include "Weapon/GPProjectile.h"
#include "Weapon/GPShotGun.h"
#include "Widgets/Text/ISlateEditableTextWidget.h"

UCombatComponent::UCombatComponent()
{
	
	PrimaryComponentTick.bCanEverTick = true;

	BaseWalkSpeed = 600.f;
	AimWalkSpeed = 400.f;
}

void UCombatComponent::PickupAmmoItem(EWeaponType WeaponType, int32 AmmoAmount)
{
	if(CarriedAmmoMap.Contains(WeaponType))
	{
		CarriedAmmoMap[WeaponType] = FMath::Clamp(CarriedAmmoMap[WeaponType] + AmmoAmount, 0, MaxCarriedAmmo);
		//Update HUD
		UpdateCarriedAmmo(); // Client 는 OnRep_CarriedAmmo 에서 관리
	}
	// EquippedWeapon 과 같은 타입이고 비어있는 상태라면 자동 Reload
	if(EquippedWeapon && EquippedWeapon->IsAmmoEmpty() && EquippedWeapon->GetWeaponType() == WeaponType)
	{
		Reload();
	}
}

void UCombatComponent::BeginPlay()
{
	Super::BeginPlay();
	
	if (GP2Character)
	{
		GP2Character->GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed;

		if(GP2Character->GetCamera())
		{
			DefaultFOV = GP2Character->GetCamera()->FieldOfView;
			CurrentFOV = DefaultFOV;
		}
		//CarriedAmmo 초기 값  Map 에 추가
		if(GP2Character->HasAuthority())
		{
			InitCarriedAmmo();
		}
	}
}

void UCombatComponent::InterpFOV(float DeltaTime)
{
	if(EquippedWeapon == nullptr) return;

	if(bAiming)
	{
		CurrentFOV = FMath::FInterpTo(CurrentFOV, EquippedWeapon->GetZoomedFOV(), DeltaTime, EquippedWeapon->GetZoomInterpSpeed());
	}
	else
	{
		//어떤 weapon 이든 unzoom 속도 같음, 원하면 다시 설정
		CurrentFOV = FMath::FInterpTo(CurrentFOV, DefaultFOV, DeltaTime, ZoomInterpSpeed);
	}
	if(GP2Character && GP2Character->GetCamera())
	{
		GP2Character->GetCamera()->SetFieldOfView(CurrentFOV);
	}
}

void UCombatComponent::StartFireTimer()
{
	if(EquippedWeapon == nullptr || GP2Character == nullptr) return;
	GP2Character->GetWorldTimerManager().SetTimer(FireTimer, this, &UCombatComponent::FireTimerFinished, EquippedWeapon->FireDelay);
}

void UCombatComponent::FireTimerFinished()
{
	if(EquippedWeapon == nullptr) return;
	bCanFire = true;
	if(bFireButtonPressed && EquippedWeapon->bAutomatic)
	{
		Fire();
	}
	// 총알이 없다면 자동 재장전
	ReloadEmptyWeapon();
}

void UCombatComponent::OnRep_CarriedAmmo()
{
	GP2PlayerController = GP2PlayerController == nullptr ? Cast<AGP2PlayerController>(GP2Character->Controller) : GP2PlayerController;
	if(GP2PlayerController)
	{
		GP2PlayerController->SetHUDCarriedAmmo(CarriedAmmo);
	}
	bool bJumpToShotgunEnd = CombatState == ECombatState::ECS_Reloading && EquippedWeapon != nullptr && EquippedWeapon->GetWeaponType() == EWeaponType::EWT_ShotGun && CarriedAmmo == 0;
	if(bJumpToShotgunEnd)
	{
		JumpToShotgunEnd();
	}
}

void UCombatComponent::InitCarriedAmmo()
{
	CarriedAmmoMap.Emplace(EWeaponType::EWT_AssaultRife, StartARAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_RocketLauncher, StartRocketAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_Pistol, StartPistolAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_SMG, StartSMGAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_ShotGun, StartShotGunAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_Sniper, StartSniperAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_GrenadeLauncher, StartGrenadeLauncherAmmo);
}

void UCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	//화면 가운데 트레이스 디버그 
	//FHitResult HitResult;
	//TraceForScreenCenter(HitResult);
	//DrawDebugSphere(GetWorld(), HitResult.ImpactPoint, 12.f, 12, FColor::Red);
	
	if(GP2Character && GP2Character->IsLocallyControlled())
	{
		FHitResult HitResult;
		TraceForScreenCenter(HitResult);
		HitTarget = HitResult.ImpactPoint;
		
		//화면의 조준점 Set
		SetHUDCrosshair(DeltaTime);
		//FOV Interplate
		InterpFOV(DeltaTime);
	}

	if(GP2PlayerController)
	{
		GP2PlayerController->SetHUDCarriedAmmo(CarriedAmmo);
		GP2PlayerController->SetHUDGrenadeAmount(Grenade);
		if(EquippedWeapon)
		{
			GP2PlayerController->SetHUDWeaponAmmo(EquippedWeapon->GetAmmo());
		}
		
	}
	
}

bool UCombatComponent::CanSwapWeapon()
{
	bool CanSwap = EquippedWeapon != nullptr && SecondWeapon != nullptr;
	return CanSwap;
}

void UCombatComponent::SetHUDCrosshair(float DeltaTime)
{
	if(GP2Character == nullptr || GP2Character->Controller == nullptr) return;

	GP2PlayerController = GP2PlayerController == nullptr ? Cast<AGP2PlayerController>(GP2Character->Controller) : GP2PlayerController;

	if(GP2PlayerController)
	{
		GPHUD = GPHUD == nullptr ? Cast<AGPHUD>(GP2PlayerController->GetHUD()) : GPHUD;
		if(GPHUD)
		{
			if(EquippedWeapon)
			{
				HUDPackage.CrosshairCenter = EquippedWeapon->CrosshairCenter;
				HUDPackage.CrosshairLeft = EquippedWeapon->CrosshairLeft;
				HUDPackage.CrosshairRight = EquippedWeapon->CrosshairRight;
				HUDPackage.CrosshairBottom = EquippedWeapon->CrosshairBottom;
				HUDPackage.CrosshairTop = EquippedWeapon->CrosshairTop;
			}
			else
			{
				HUDPackage.CrosshairCenter = nullptr;
				HUDPackage.CrosshairLeft = nullptr;
				HUDPackage.CrosshairRight = nullptr;
				HUDPackage.CrosshairBottom = nullptr;
				HUDPackage.CrosshairTop = nullptr;
			}
			
			// Calculate crosshair spread, 캐릭터가 빠르게 움직이면 조금 벌어진다.
			// WalkSpeed range [0, 600] -> [0, 1]
			FVector2D WalkSpeedRange(0.f, GP2Character->GetCharacterMovement()->MaxWalkSpeed);
			FVector2D VelocityMultiplierRange(0.f, 1.f);
			FVector Velocity = GP2Character->GetVelocity();
			Velocity.Z = 0.f;
			//range [0, 600] -> [0, 1]
			CrosshairVelocityFactor = FMath::GetMappedRangeValueClamped(WalkSpeedRange, VelocityMultiplierRange, Velocity.Size());

			//캐릭터가 공중에 있다면 더 벌어진다.
			if(GP2Character->GetCharacterMovement()->IsFalling())
			{
				CrosshairInAirFactor = FMath::FInterpTo(CrosshairInAirFactor, 2.25f, DeltaTime, 2.25f);
			}
			else //땅에 착지했을 때 원래대로
			{
				CrosshairInAirFactor = FMath::FInterpTo(CrosshairInAirFactor, 0.f, DeltaTime, 30.f);
			}

			
			if(bAiming)
			{
				CrosshairAimFactor = FMath::FInterpTo(CrosshairAimFactor, 0.58f, DeltaTime, 30.f);
			}
			else
			{
				CrosshairAimFactor = FMath::FInterpTo(CrosshairAimFactor, 0.f, DeltaTime, 30.f);
			}

			CrosshairShootingFactor = FMath::FInterpTo(CrosshairShootingFactor, 0.f, DeltaTime, 40.f);
			
			
			HUDPackage.CrosshairSpread =
				0.5f +
				CrosshairVelocityFactor +
					CrosshairInAirFactor -
						CrosshairAimFactor +
							CrosshairShootingFactor;
			
			GPHUD->SetHUDPackage(HUDPackage);
		}
	}
}

void UCombatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UCombatComponent, EquippedWeapon);
	DOREPLIFETIME(UCombatComponent, SecondWeapon);
	DOREPLIFETIME(UCombatComponent, bAiming);
	DOREPLIFETIME_CONDITION(UCombatComponent, CarriedAmmo, COND_OwnerOnly);
	DOREPLIFETIME(UCombatComponent, CombatState);
	DOREPLIFETIME(UCombatComponent, Grenade);
}

void UCombatComponent::ShowAttachedGrenade(bool bShowGrenade)
{
	if(GP2Character && GP2Character->GetAttachedGrenade())
	{
		GP2Character->GetAttachedGrenade()->SetVisibility(bShowGrenade);
	}
}

void UCombatComponent::DropEquippedWeapon()
{
	if(EquippedWeapon)
	{
		EquippedWeapon->Dropped();
	}
}

void UCombatComponent::Reload()
{
	//Server와 Client 모두 Reload 버튼 누르면 실행가능
	
	if(CarriedAmmo > 0 && CombatState == ECombatState::ECS_Unoccupied && EquippedWeapon && !EquippedWeapon->IsAmmoFull() && !bLocallyReloading)
	{
		ServerReload();
		HandleReload();
		bLocallyReloading = true;
	}
	
}

//server: server에서만 실행 Client: server에서 실행
void UCombatComponent::ServerReload_Implementation()
{
	if(GP2Character == nullptr || EquippedWeapon == nullptr) return;
	
	CombatState = ECombatState::ECS_Reloading; //Replicated
	if(!GP2Character->IsLocallyControlled())
	{
		HandleReload();
	}
		
}

void UCombatComponent::HandleReload()
{
	if(GP2Character)
	{
		GP2Character->PlayReloadMontage();
	}
	
}

int32 UCombatComponent::AmountToReload()
{
	if(EquippedWeapon == nullptr) return 0;
	//무기에 비어있는 탄창 수
	int32 RoomInMag = EquippedWeapon->GetMagCapacity() - EquippedWeapon->GetAmmo();
	if(CarriedAmmoMap.Contains(EquippedWeapon->GetWeaponType()))
	{
		// 무기에 대해 가지고 있는 CarriedAmmo 수
		int32 AmmountCarried = CarriedAmmoMap[EquippedWeapon->GetWeaponType()];
		// 비어 있는 탄창 수 와 CarriedAmmo 비교하여 작은 것
		int32 Least = FMath::Min(RoomInMag, AmmountCarried);
		return FMath::Clamp(RoomInMag, 0, Least);
	}
	return 0;
}

void UCombatComponent::FinishReload()
{
	if(GP2Character == nullptr) return;
	bLocallyReloading = false;
	if(GP2Character->HasAuthority())
	{
		CombatState = ECombatState::ECS_Unoccupied;
		UpdateAmmoValue();
	}
	if(bFireButtonPressed)
	{
		Fire();
	}
	
}

void UCombatComponent::FinishSwap()
{
	if(GP2Character && GP2Character->HasAuthority())
	{
		CombatState = ECombatState::ECS_Unoccupied;
	}

	if(GP2Character)
	{
		GP2Character->bFinishSwap = true;
	}

	if(SecondWeapon)
		SecondWeapon->EnableCustomDepth(true);
}

void UCombatComponent::SwapAttachWeapon()
{
	EquippedWeapon->SetWeaponState(EWeaponState::EWS_Equipped);
	AttachActorToRightHand(EquippedWeapon);
	EquippedWeapon->SetHUDAmmo();
	UpdateCarriedAmmo();
	PlayEquipWeaponSound(EquippedWeapon);

	SecondWeapon->SetWeaponState(EWeaponState::EWS_EquippedSecond);
	AttachActorToBack(SecondWeapon);
}

void UCombatComponent::OnRep_CombatState()
{
	switch (CombatState)
	{
	case ECombatState::ECS_Reloading:
		if(GP2Character && !GP2Character->IsLocallyControlled())
		{
			HandleReload();
		}
		
		break;
	case ECombatState::ECS_Unoccupied:
		if(bFireButtonPressed)
		{
			Fire();
		}
		break;
	case ECombatState::ECS_ThrowingGrenade:
		if(GP2Character && !GP2Character->IsLocallyControlled())
		{
			GP2Character->PlayThrowGrenadeMontage();
			AttachActorToLeftHand(EquippedWeapon);
			ShowAttachedGrenade(true);
		}
		break;
	case ECombatState::ECS_SwapWeapon:
		if(GP2Character && !GP2Character->IsLocallyControlled())
		{
			GP2Character->PlaySwapMontage();
		}
		break;
	}
}

void UCombatComponent::UpdateAmmoValue()
{
	if(GP2Character == nullptr || EquippedWeapon == nullptr) return;
	//재장전, Update Carried Ammo
	int32 ReloadAmount = AmountToReload();
	if(CarriedAmmoMap.Contains(EquippedWeapon->GetWeaponType()))
	{
		CarriedAmmoMap[EquippedWeapon->GetWeaponType()] -= ReloadAmount;
		CarriedAmmo = CarriedAmmoMap[EquippedWeapon->GetWeaponType()];
	}
	GP2PlayerController = GP2PlayerController == nullptr ? Cast<AGP2PlayerController>(GP2Character->Controller) : GP2PlayerController;
	if(GP2PlayerController)
	{
		GP2PlayerController->SetHUDCarriedAmmo(CarriedAmmo);
	}
	EquippedWeapon->AddAmmo(ReloadAmount);
}

void UCombatComponent::JumpToShotgunEnd()
{
	UAnimInstance* AnimInstance = GP2Character->GetMesh()->GetAnimInstance();
	if(AnimInstance && GP2Character->GetReloadMontage())
	{
		AnimInstance->Montage_JumpToSection(FName("ShotgunEnd"));
	}
}

void UCombatComponent::ThrowGrenadeFinished()
{
	CombatState = ECombatState::ECS_Unoccupied;
	AttachActorToRightHand(EquippedWeapon);
}

void UCombatComponent::LaunchGrenade()
{
	ShowAttachedGrenade(false);
	if(GP2Character && GP2Character->IsLocallyControlled())
	{
		//HitTarget 은 Tick 에서 계산됨
		ServerLaunchGrenade(HitTarget);
	}
}

void UCombatComponent::ServerLaunchGrenade_Implementation(const FVector_NetQuantize& Target)
{
	if(GP2Character && ThrowGrenadeClass && GP2Character->GetAttachedGrenade())
	{
		const FVector StartingLocation = GP2Character->GetAttachedGrenade()->GetComponentLocation();
		// HitTarget 은 Local 로 생성되기 때문에 서버가 알아야 한다
		FVector ToTarget = Target - StartingLocation;
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = GP2Character;
		SpawnParameters.Instigator = GP2Character;
		UWorld* World = GetWorld();
		if(World)
		{
			World->SpawnActor<AGPProjectile>(ThrowGrenadeClass, StartingLocation, ToTarget.Rotation(), SpawnParameters);
		}
	}
}

// 1씩 처리
void UCombatComponent::UpdateShotgunAmmoValues()
{
	if(GP2Character == nullptr || EquippedWeapon == nullptr) return;
	if(CarriedAmmoMap.Contains(EquippedWeapon->GetWeaponType()))
	{
		CarriedAmmoMap[EquippedWeapon->GetWeaponType()] -= 1;
		CarriedAmmo = CarriedAmmoMap[EquippedWeapon->GetWeaponType()];
	}
	GP2PlayerController = GP2PlayerController == nullptr ? Cast<AGP2PlayerController>(GP2Character->Controller) : GP2PlayerController;
	if(GP2PlayerController)
	{
		GP2PlayerController->SetHUDCarriedAmmo(CarriedAmmo);
	}
	EquippedWeapon->AddAmmo(1);
	bCanFire = true;
	// Full 또는 CarriedAmmo 가 0 이면 ShotgunEnd 로 넘어간다.
	if(EquippedWeapon->IsAmmoFull() || CarriedAmmo == 0)
	{
		JumpToShotgunEnd();
		//서버는 여기서, 클라이언트는 GPWeapon 의 OnRep_Ammo 과 이 클래스의 OnRep_CarriedAmmo 에서
	}
}

//ThrowGrenade 버튼 입력 시 실행
// locally, locally 아닌 case 는 OnRep_CombatState 에서 처리
void UCombatComponent::ThrowGrenade()
{
	if(Grenade == 0) return;
	if(CombatState != ECombatState::ECS_Unoccupied || EquippedWeapon == nullptr) return;
	CombatState = ECombatState::ECS_ThrowingGrenade;
	if(GP2Character)
	{
		GP2Character->PlayThrowGrenadeMontage();
		AttachActorToLeftHand(EquippedWeapon);
		ShowAttachedGrenade(true);
	}
	if(GP2Character && !GP2Character->HasAuthority())
	{
		ServerThrowGrenade();
	}
	if(GP2Character && GP2Character->HasAuthority())
	{
		Grenade = FMath::Clamp(Grenade - 1, 0, MaxGrenade);
		UpdateHUDGrenade();
	}
	
}

// server 에서 실행, client 는 OnRep_CombatState 에서 처리
void UCombatComponent::ServerThrowGrenade_Implementation()
{
	if(Grenade == 0) return;
	CombatState = ECombatState::ECS_ThrowingGrenade;
	if(GP2Character)
	{
		GP2Character->PlayThrowGrenadeMontage();
		AttachActorToLeftHand(EquippedWeapon);
		ShowAttachedGrenade(true);
	}
	Grenade = FMath::Clamp(Grenade - 1, 0, MaxGrenade);
	UpdateHUDGrenade();
}

void UCombatComponent::OnRep_Grenade()
{
	UpdateHUDGrenade();
}

void UCombatComponent::UpdateHUDGrenade()
{
	GP2PlayerController = GP2PlayerController == nullptr ? Cast<AGP2PlayerController>(GP2Character->Controller) : GP2PlayerController;
	if(GP2PlayerController)
	{
		GP2PlayerController->SetHUDGrenadeAmount(Grenade);
	}
}

void UCombatComponent::AttachActorToRightHand(AActor* ActorToAttach)
{
	if(GP2Character == nullptr || GP2Character->GetMesh() == nullptr || ActorToAttach == nullptr) return;
	const USkeletalMeshSocket* RightHandSocket = GP2Character->GetMesh()->GetSocketByName(FName("RightHandSocket"));
	if(RightHandSocket)
	{
		RightHandSocket->AttachActor(ActorToAttach, GP2Character->GetMesh()); //replicated
	}
	
}

void UCombatComponent::AttachActorToLeftHand(AActor* ActorToAttach)
{
	if(GP2Character == nullptr || GP2Character->GetMesh() == nullptr || ActorToAttach == nullptr || EquippedWeapon == nullptr) return;
	bool bUsePistolSocket = EquippedWeapon->GetWeaponType() == EWeaponType::EWT_Pistol || EquippedWeapon->GetWeaponType() == EWeaponType::EWT_SMG;
	FName SocketName = bUsePistolSocket ? FName("PistolSocket") : FName("LeftHandSocket");
	const USkeletalMeshSocket* RightHandSocket = GP2Character->GetMesh()->GetSocketByName(SocketName);
	if(RightHandSocket)
	{
		RightHandSocket->AttachActor(ActorToAttach, GP2Character->GetMesh()); //replicated
	}
}

void UCombatComponent::AttachActorToBack(AActor* ActorToAttach)
{
	if(GP2Character == nullptr || GP2Character->GetMesh() == nullptr || ActorToAttach == nullptr) return;
	const USkeletalMeshSocket* BackSocket = GP2Character->GetMesh()->GetSocketByName(FName("BackSocket"));
	if(BackSocket)
	{
		BackSocket->AttachActor(ActorToAttach, GP2Character->GetMesh());
	}
}

void UCombatComponent::UpdateCarriedAmmo()
{
	if(EquippedWeapon == nullptr) return;
	if(CarriedAmmoMap.Contains(EquippedWeapon->GetWeaponType()))
	{
		CarriedAmmo = CarriedAmmoMap[EquippedWeapon->GetWeaponType()]; // CarriedAmmo 변수 Replicated
	}
	
	GP2PlayerController = GP2PlayerController == nullptr ? Cast<AGP2PlayerController>(GP2Character->Controller) : GP2PlayerController;
	if(GP2PlayerController)
	{
		GP2PlayerController->SetHUDCarriedAmmo(CarriedAmmo);
	}
}

void UCombatComponent::PlayEquipWeaponSound(AGPWeapon* WeaponToEquip)
{
	if(GP2Character && WeaponToEquip && WeaponToEquip->EquipSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, WeaponToEquip->EquipSound, GP2Character->GetActorLocation());
	}
}

void UCombatComponent::ReloadEmptyWeapon()
{
	// Lag 이 크면 AutoReload 가 안 될 수 있다.
	if(EquippedWeapon && EquippedWeapon->IsAmmoEmpty())
	{
		Reload();
	}
}

//Server
void UCombatComponent::EquipWeapon(AGPWeapon* WeaponToEquip)
{
	if(GP2Character == nullptr || WeaponToEquip == nullptr) return;
	if(CombatState != ECombatState::ECS_Unoccupied) return;
	
	if(EquippedWeapon != nullptr && SecondWeapon == nullptr)
	{
		EquipSecondWeapon(WeaponToEquip);
	}
	else
	{
		EquipFirstWeapon(WeaponToEquip);
	}
	
	
	GP2Character->GetCharacterMovement()->bOrientRotationToMovement = false;
	GP2Character->bUseControllerRotationYaw = true;
}

void UCombatComponent::SwapWeapon()
{
	if(CombatState != ECombatState::ECS_Unoccupied || GP2Character == nullptr)
		return;
	
	GP2Character->PlaySwapMontage();
	CombatState = ECombatState::ECS_SwapWeapon;
	GP2Character->bFinishSwap = false;

	if(SecondWeapon)
		SecondWeapon->EnableCustomDepth(false);
	
	AGPWeapon* Temp = EquippedWeapon;
	// Second -> First Weapon
	EquippedWeapon = SecondWeapon;
	// First -> Second Weapon
	SecondWeapon = Temp;
}

// Server
void UCombatComponent::EquipFirstWeapon(AGPWeapon* WeaponToEquip)
{
	if(WeaponToEquip == nullptr)
		return;
	//Equipped Weapon 있다면 Drop
	DropEquippedWeapon();
	// Equipped Weapon Set
	EquippedWeapon = WeaponToEquip;
	EquippedWeapon->SetWeaponState(EWeaponState::EWS_Equipped);
	// 오른손에 Attach
	AttachActorToRightHand(EquippedWeapon);
	//Owner 설정
	EquippedWeapon->SetOwner(GP2Character); //replicated
	// Update HUD
	EquippedWeapon->SetHUDAmmo();
	UpdateCarriedAmmo();
	PlayEquipWeaponSound(WeaponToEquip);
	// 총알이 없다면 자동 재장전
	ReloadEmptyWeapon();
	
}

// Server
void UCombatComponent::EquipSecondWeapon(AGPWeapon* WeaponToEquip)
{
	if(WeaponToEquip == nullptr)
		return;
	SecondWeapon = WeaponToEquip;
	SecondWeapon->SetWeaponState(EWeaponState::EWS_EquippedSecond);
	AttachActorToBack(WeaponToEquip);
	SecondWeapon->SetOwner(GP2Character);
	PlayEquipWeaponSound(WeaponToEquip);
}

// Client
void UCombatComponent::OnRep_EquippedWeapon()
{
	if(EquippedWeapon && GP2Character)
	{
		EquippedWeapon->SetWeaponState(EWeaponState::EWS_Equipped);
		AttachActorToRightHand(EquippedWeapon);
		GP2Character->GetCharacterMovement()->bOrientRotationToMovement = false;
		GP2Character->bUseControllerRotationYaw = true;

		PlayEquipWeaponSound(EquippedWeapon);
		EquippedWeapon->EnableCustomDepth(false);
		EquippedWeapon->SetHUDAmmo();
	}
}

// Client
void UCombatComponent::OnRep_SecondWeapon()
{
	if(SecondWeapon && GP2Character)
	{
		SecondWeapon->SetWeaponState(EWeaponState::EWS_EquippedSecond);
		AttachActorToBack(SecondWeapon);
		PlayEquipWeaponSound(EquippedWeapon);
	}
}

void UCombatComponent::SetAiming(bool bIsAiming)
{
	if(GP2Character == nullptr || EquippedWeapon == nullptr) return;
	bAiming = bIsAiming;
	//Server인지 확인할 필요 없이 실행, RPC 문서 참조
	ServerSetAiming(bIsAiming);
	
	if(GP2Character)
	{
		GP2Character->GetCharacterMovement()->MaxWalkSpeed = bIsAiming ? AimWalkSpeed : BaseWalkSpeed;
	}
	//Sniper 라면 Scope 추가
	if(GP2Character->IsLocallyControlled() && EquippedWeapon->GetWeaponType() == EWeaponType::EWT_Sniper)
	{
		GP2Character->ShowScopeWidget(bIsAiming);
	}
	if(GP2Character->IsLocallyControlled())
	{
		bAimButtonPressed = bIsAiming;
	}
}

void UCombatComponent::OnRep_Aiming()
{
	if(GP2Character && GP2Character->IsLocallyControlled())
	{
		bAiming = bAimButtonPressed;
	}
}

void UCombatComponent::ServerSetAiming_Implementation(bool bIsAiming)
{
	bAiming = bIsAiming;
	if(GP2Character)
	{
		GP2Character->GetCharacterMovement()->MaxWalkSpeed = bIsAiming ? AimWalkSpeed : BaseWalkSpeed;
	}
}

void UCombatComponent::FireButtonPressed(bool bPressed)
{
	bFireButtonPressed = bPressed;

	if(bFireButtonPressed)
	{
		Fire();
	}
}

void UCombatComponent::Fire()
{
	if(CanFire())
	{
		bCanFire = false;
		
		if(EquippedWeapon)
		{
			//조준점 조금 벌어지게
			CrosshairShootingFactor = .9f;

			switch (EquippedWeapon->FireType)
			{
			case EFireType::EFT_Projectile:
				FireProjectileWeapon();
				break;
			case EFireType::EFT_HitScan:
				FireHitscanWeapon();
				break;
			case EFireType::EFT_Shotgun:
				FireShotgunWeapon();
				break;
			}
		}
		StartFireTimer();
	}
}

bool UCombatComponent::CanFire()
{
	if(EquippedWeapon == nullptr) return false;
	if(!EquippedWeapon->IsAmmoEmpty() && bCanFire && CombatState == ECombatState::ECS_Reloading && EquippedWeapon->GetWeaponType() == EWeaponType::EWT_ShotGun)
		return true;
	if(bLocallyReloading) return false;
	return !EquippedWeapon->IsAmmoEmpty() && bCanFire && CombatState == ECombatState::ECS_Unoccupied;
}

void UCombatComponent::FireProjectileWeapon()
{
	// ServerFire 하기 전에 Scatter 계산
	if(EquippedWeapon && GP2Character)
	{
		HitTarget = EquippedWeapon->bUseScatter ? EquippedWeapon->ScatterTrace(HitTarget) : HitTarget;
		if(!GP2Character->HasAuthority())
		{
			// Local 버전
			LocalFire(HitTarget);
		}
		
		// Server Authrative 버전
		ServerFire(HitTarget, EquippedWeapon->FireDelay);
	}
}

void UCombatComponent::FireHitscanWeapon()
{
	// ServerFire 하기 전에 Scatter 계산
	if(EquippedWeapon && GP2Character)
	{
		HitTarget = EquippedWeapon->bUseScatter ? EquippedWeapon->ScatterTrace(HitTarget) : HitTarget;
		// HitTarget 이 Scatter 됨
		if(!GP2Character->HasAuthority())
		{
			LocalFire(HitTarget);
		}
		
		ServerFire(HitTarget, EquippedWeapon->FireDelay);
	}
}

void UCombatComponent::FireShotgunWeapon()
{
	AGPShotGun* GPShotGun = Cast<AGPShotGun>(EquippedWeapon);
	if(GPShotGun && GP2Character)
	{
		TArray<FVector_NetQuantize> HitTargets;
		GPShotGun->ShotgunScatterTrace(HitTarget, HitTargets);
		// Server 가 받고 멀티캐스트 RPC
		if(!GP2Character->HasAuthority())
		{
			LocalShotGunFire(HitTargets);
		}
		
		ServerShoutGunFire(HitTargets, EquippedWeapon->FireDelay);
	}
}

void UCombatComponent::LocalFire(const FVector_NetQuantize& TraceHitTarget)
{
	if(EquippedWeapon == nullptr) return;
	
	if(GP2Character && CombatState == ECombatState::ECS_Unoccupied)
	{
		GP2Character->PlayFireMontage(bAiming);
		EquippedWeapon->Fire(TraceHitTarget);
	}
}

void UCombatComponent::LocalShotGunFire(const TArray<FVector_NetQuantize>& TraceHitTargets)
{
	AGPShotGun* GPShoutGun = Cast<AGPShotGun>(EquippedWeapon);
	if(GPShoutGun == nullptr || GP2Character == nullptr) return;
	if(CombatState == ECombatState::ECS_Reloading || CombatState == ECombatState::ECS_Unoccupied)
	{
		bLocallyReloading = false;
		GP2Character->PlayFireMontage(bAiming);
		GPShoutGun->FireShotGun(TraceHitTargets);
		CombatState = ECombatState::ECS_Unoccupied;
	}
}

// Server
void UCombatComponent::ServerFire_Implementation(const FVector_NetQuantize& TraceHitTarget, float FireDelay)
{
	//Server 에서 실행, Server와 모든 Client 들에서 실행
	MulticastFire(TraceHitTarget);
}

bool UCombatComponent::ServerFire_Validate(const FVector_NetQuantize& TraceHitTarget, float FireDelay)
{
	if(EquippedWeapon)
	{
		bool bTooFastFireDelay = FMath::IsNearlyEqual(EquippedWeapon->FireDelay, FireDelay, 0.001f);
		return bTooFastFireDelay; // 치팅 감지, 플레이어 추방
	}
	return true;
}

// Client, RTT 후에 실행, local 에게는 실행 안되게 해야 한다.
void UCombatComponent::MulticastFire_Implementation(const FVector_NetQuantize& TraceHitTarget)
{
	// Server 또는 loacl 이 아닌 클라리언트 일 때 실행
	if(GP2Character && GP2Character->IsLocallyControlled() && !GP2Character->HasAuthority()) return;

	LocalFire(TraceHitTarget);
	
}

// Server
void UCombatComponent::ServerShoutGunFire_Implementation(const TArray<FVector_NetQuantize>& TraceHitTargets, float FireDelay)
{
	MulticastShoutGunFire(TraceHitTargets);
}

bool UCombatComponent::ServerShoutGunFire_Validate(const TArray<FVector_NetQuantize>& TraceHitTargets, float FireDelay)
{
	if(EquippedWeapon)
	{
		bool bTooFastFireDelay = FMath::IsNearlyEqual(EquippedWeapon->FireDelay, FireDelay, 0.001f);
		return bTooFastFireDelay; // 치팅 감지, 플레이어 추방
	}
	return true;
}

// Client
void UCombatComponent::MulticastShoutGunFire_Implementation(const TArray<FVector_NetQuantize>& TraceHitTargets)
{
	// Server 또는 loacl 이 아닌 클라리언트 일 때 실행
	if(GP2Character && GP2Character->IsLocallyControlled() && !GP2Character->HasAuthority()) return;
	LocalShotGunFire(TraceHitTargets);
}

void UCombatComponent::ShotgunShellReload()
{
	if(GP2Character && GP2Character->HasAuthority())
	{
		UpdateShotgunAmmoValues();
	}
}

void UCombatComponent::TraceForScreenCenter(FHitResult& TraceHitResult)
{

	//화면의 가운데를 구하기 위해 먼저 Viewport 정보 필요
	FVector2D ViewportSize;
	if(GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->GetViewportSize(ViewportSize);
	}

	//Viewport 의 Center Screen Space 의 X Y 좌표
	FVector2D CrosshairLocation(ViewportSize.X / 2.f, ViewportSize.Y / 2.f);
	FVector CrosshairWorldPosition;
	FVector CrosshairWorldDirection;
	//2D screen space -> 3D world space
	bool bScreenToWorld = UGameplayStatics::DeprojectScreenToWorld(
		UGameplayStatics::GetPlayerController(this, 0),
		CrosshairLocation,
		CrosshairWorldPosition,
		CrosshairWorldDirection
		);
	// Deproject 성공
	if(bScreenToWorld)
	{
		
		FVector Start = CrosshairWorldPosition;
		
		if(GP2Character)
		{
			float DistanceToCharacter = (GP2Character->GetActorLocation() - Start).Size(); //카메라 캐릭터 사이의 거리
			Start += CrosshairWorldDirection * (DistanceToCharacter + 80.f); //캐릭터의 약간 앞에서 트레이스 시작
			//DrawDebugSphere(GetWorld(), Start, 10.f, 12, FColor::Red);
		}
		
		FVector End = Start + CrosshairWorldDirection * TRACE_LENGTH;
		//line trace 실행
		GetWorld()->LineTraceSingleByChannel(TraceHitResult, Start, End, ECC_Visibility);
		if(!TraceHitResult.bBlockingHit)
			TraceHitResult.ImpactPoint = End;

		//Crosshair Interface 를 상속했는지 확인
		if(TraceHitResult.GetActor() && TraceHitResult.GetActor()->Implements<UCrosshairInterface>())
		{
			//조준점 색상 변경 CrosshairInterface 가지고 있을 시 빨간색
			HUDPackage.CrosshairColor = FLinearColor::Red;
		}
		else
		{
			HUDPackage.CrosshairColor = FLinearColor::White;
		}
	}
}











