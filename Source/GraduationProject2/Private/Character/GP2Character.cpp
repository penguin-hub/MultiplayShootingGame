// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/GP2Character.h"

#include "GP2PlayerController.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "Component/CombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"
#include "Weapon/GPWeapon.h"
#include "Character/GP2AnimInstance.h"
#include "GameMode/GPGameMode.h"
#include "TimerManager.h"
#include "Component/GPEffectComponent.h"
#include "Component/GPLagCompensationComponent.h"
#include "Components/BoxComponent.h"
#include "GraduationProject2/GraduationProject2.h"
#include "HUD/GPQuit.h"
#include "Kismet/GameplayStatics.h"
#include "PlayerState/GP2PlayerState.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "GameState/GPGameState.h"

AGP2Character::AGP2Character()
{
	PrimaryActorTick.bCanEverTick = true;
	SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn; //충돌로 인해 리소폰 되지 않는 일이 없게 설정
	
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(GetMesh());
	SpringArm->TargetArmLength = 600.f;
	SpringArm->bUsePawnControlRotation = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;
	
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;

	OverheadWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("OverheadWidget"));
	OverheadWidget->SetupAttachment(RootComponent);

	CombatComponent = CreateDefaultSubobject<UCombatComponent>(TEXT("CombatComponent"));
	//Component 는 따로 Register 필요 X
	CombatComponent->SetIsReplicated(true);

	EffectComponent = CreateDefaultSubobject<UGPEffectComponent>(TEXT("EffectComponent"));
	EffectComponent->SetIsReplicated(true);

	LagCompensationComponent = CreateDefaultSubobject<UGPLagCompensationComponent>(TEXT("LagCompensationComponent"));
	
	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionObjectType(ECC_SkeletalMesh);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetCharacterMovement()->RotationRate = FRotator(0.f, 0.f, 600.f);

	TurningInPlace = ETurningInPlace::ETIP_NotTurning;
	NetUpdateFrequency = 66.f;
	MinNetUpdateFrequency = 33.f;

	DissolveTimeline = CreateDefaultSubobject<UTimelineComponent>(TEXT("DissolveTimelineComponent"));

	AttachedGrenade = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Attached Grenade"));
	AttachedGrenade->SetupAttachment(GetMesh(), FName("GrenadeSocket"));
	AttachedGrenade->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	//Hit boxes for server-side rewind

	head = CreateDefaultSubobject<UBoxComponent>(TEXT("head"));
	head->SetupAttachment(GetMesh(), FName("head"));
	HitCollisionBoxes.Add(FName("head"), head);

	Pelvis = CreateDefaultSubobject<UBoxComponent>(TEXT("Pelvis"));
	Pelvis->SetupAttachment(GetMesh(), FName("Pelvis"));
	HitCollisionBoxes.Add(FName("Pelvis"), Pelvis);

	spine_02 = CreateDefaultSubobject<UBoxComponent>(TEXT("spine_02"));
	spine_02->SetupAttachment(GetMesh(), FName("spine_02"));
	HitCollisionBoxes.Add(FName("spine_02"), spine_02);

	spine_03 = CreateDefaultSubobject<UBoxComponent>(TEXT("spine_03"));
	spine_03->SetupAttachment(GetMesh(), FName("spine_03"));
	HitCollisionBoxes.Add(FName("spine_03"), spine_03);

	UpperArm_L = CreateDefaultSubobject<UBoxComponent>(TEXT("UpperArm_L"));
	UpperArm_L->SetupAttachment(GetMesh(), FName("UpperArm_L"));
	HitCollisionBoxes.Add(FName("UpperArm_L"), UpperArm_L);

	UpperArm_R = CreateDefaultSubobject<UBoxComponent>(TEXT("UpperArm_R"));
	UpperArm_R->SetupAttachment(GetMesh(), FName("UpperArm_R"));
	HitCollisionBoxes.Add(FName("UpperArm_R"), UpperArm_R);

	lowerarm_l = CreateDefaultSubobject<UBoxComponent>(TEXT("lowerarm_l"));
	lowerarm_l->SetupAttachment(GetMesh(), FName("lowerarm_l"));
	HitCollisionBoxes.Add(FName("lowerarm_l"), lowerarm_l);
	
	lowerarm_r = CreateDefaultSubobject<UBoxComponent>(TEXT("lowerarm_r"));
	lowerarm_r->SetupAttachment(GetMesh(), FName("lowerarm_r"));
	HitCollisionBoxes.Add(FName("lowerarm_r"), lowerarm_r);

	Hand_L = CreateDefaultSubobject<UBoxComponent>(TEXT("Hand_L"));
	Hand_L->SetupAttachment(GetMesh(), FName("Hand_L"));
	HitCollisionBoxes.Add(FName("Hand_L"), Hand_L);
	
	Hand_R = CreateDefaultSubobject<UBoxComponent>(TEXT("Hand_R"));
	Hand_R->SetupAttachment(GetMesh(), FName("Hand_R"));
	HitCollisionBoxes.Add(FName("Hand_R"), Hand_R);

	BackSocket = CreateDefaultSubobject<UBoxComponent>(TEXT("BackSocket"));
	BackSocket->SetupAttachment(GetMesh(), FName("BackSocket"));
	HitCollisionBoxes.Add(FName("BackSocket"), BackSocket);

	BackSocket = CreateDefaultSubobject<UBoxComponent>(TEXT("BackpackSocket"));
	BackSocket->SetupAttachment(GetMesh(), FName("BackpackSocket"));

	Thigh_L = CreateDefaultSubobject<UBoxComponent>(TEXT("Thigh_L"));
	Thigh_L->SetupAttachment(GetMesh(), FName("Thigh_L"));
	HitCollisionBoxes.Add(FName("Thigh_L"), Thigh_L);

	Thigh_R = CreateDefaultSubobject<UBoxComponent>(TEXT("Thigh_R"));
	Thigh_R->SetupAttachment(GetMesh(), FName("Thigh_R"));
	HitCollisionBoxes.Add(FName("Thigh_R"), Thigh_R);

	calf_l = CreateDefaultSubobject<UBoxComponent>(TEXT("calf_l"));
	calf_l->SetupAttachment(GetMesh(), FName("calf_l"));
	HitCollisionBoxes.Add(FName("calf_l"), calf_l);

	calf_r = CreateDefaultSubobject<UBoxComponent>(TEXT("calf_r"));
	calf_r->SetupAttachment(GetMesh(), FName("calf_r"));
	HitCollisionBoxes.Add(FName("calf_r"), calf_r);

	Foot_L = CreateDefaultSubobject<UBoxComponent>(TEXT("Foot_L"));
	Foot_L->SetupAttachment(GetMesh(), FName("Foot_L"));
	HitCollisionBoxes.Add(FName("Foot_L"), Foot_L);

	Foot_R = CreateDefaultSubobject<UBoxComponent>(TEXT("Foot_R"));
	Foot_R->SetupAttachment(GetMesh(), FName("Foot_R"));
	HitCollisionBoxes.Add(FName("Foot_R"), Foot_R);

	for(auto Box : HitCollisionBoxes)
	{
		if (Box.Value)
		{
			Box.Value->SetCollisionObjectType(ECC_HitBox);
			Box.Value->SetCollisionResponseToAllChannels(ECR_Ignore);
			Box.Value->SetCollisionResponseToChannel(ECC_HitBox, ECR_Block);
			Box.Value->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
}

void AGP2Character::MulticastLeader_Implementation()
{
	if(LeadPlayerEffect == nullptr)
		return;
	if(LeadPlayerEffectComponent == nullptr)
	{
		LeadPlayerEffectComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(LeadPlayerEffect, GetCapsuleComponent(), FName(),
			GetActorLocation() + FVector(0.f, 0.f, 110.f), GetActorRotation(), EAttachLocation::KeepWorldPosition, false);
	}
	if(LeadPlayerEffectComponent)
	{
		LeadPlayerEffectComponent->Activate();
	}
}

void AGP2Character::MulticastNotLeader_Implementation()
{
	if(LeadPlayerEffectComponent)
	{
		LeadPlayerEffectComponent->DestroyComponent();
	}
}

void AGP2Character::BeginPlay()
{
	Super::BeginPlay();
	SpawnDefaultWeapon();
	UpdateHUDAmmo();
	UpdateHUDHealth();
	UpdateHUDShield();
	
	
	GP2PlayerController = Cast<AGP2PlayerController>(Controller);
	if(GP2PlayerController && GP2Context)
	{
		if(GP2PlayerController->GetLocalPlayer())
		{
			UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GP2PlayerController->GetLocalPlayer());
			if(Subsystem)
			{
				Subsystem->AddMappingContext(GP2Context, 0);
			}
		}
	}
	
	UpdateHUDHealth();
	UpdateHUDShield();
	
	//서버에서만 Take Damage
	if(HasAuthority())
	{
		OnTakeAnyDamage.AddDynamic(this, &AGP2Character::ReceiveDamage);
		
	}
	if(AttachedGrenade)
	{
		AttachedGrenade->SetVisibility(false);
	}

	UpdateHUDHealth();
	UpdateHUDShield();
}

void AGP2Character::RotateInPlace(float DeltaTime)
{
	if(bDisableGameplay)
	{
		bUseControllerRotationYaw = false;
		TurningInPlace = ETurningInPlace::ETIP_NotTurning;
		
		return;
	}
		
	if(GetLocalRole() > ROLE_SimulatedProxy && IsLocallyControlled())
	{
		AimOffset(DeltaTime); //Rotate Root Bone 버전
	}
	else
	{
		TimeSinceLastMovementRoplication += DeltaTime;
		if(TimeSinceLastMovementRoplication > 0.25f) //특정 시간 이상 Movement 변화가 없다면
		{
			OnRep_ReplicatedMovement();
		}
		CalculateAO_Pitch();
	}
}

void AGP2Character::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	GP2PlayerController = GP2PlayerController == nullptr ? Cast<AGP2PlayerController>(Controller) : GP2PlayerController;
	
	GP2PlayerController = Cast<AGP2PlayerController>(Controller);
	if(GP2PlayerController && GP2Context)
	{
		if(GP2PlayerController->GetLocalPlayer())
		{
			UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GP2PlayerController->GetLocalPlayer());
			if(Subsystem)
			{
				Subsystem->AddMappingContext(GP2Context, 0);
			}
		}
	}
	if(GP2PlayerController)
	{
		GP2PlayerController->SetHUDHealth(Health, MaxHealth);
		GP2PlayerController->SetHUDShield(Shield, MaxShield);
	}
	RotateInPlace(DeltaTime);
	HideCharacter(); //카메라와 캐릭터 너무 가까우면 캐릭터 숨기기
	PollInit();
}

void AGP2Character::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(AGP2Character, OverlappingWeapon, COND_OwnerOnly);
	DOREPLIFETIME(AGP2Character, Health);
	DOREPLIFETIME(AGP2Character, bDisableGameplay);
	DOREPLIFETIME(AGP2Character, Shield);
}

void AGP2Character::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if(CombatComponent)
	{
		CombatComponent->GP2Character = this;
	}
	if(EffectComponent)
	{
		EffectComponent->GP2Character = this;
		EffectComponent->SetInitSpeed(GetCharacterMovement()->MaxWalkSpeed, GetCharacterMovement()->MaxWalkSpeedCrouched);
		EffectComponent->SetInitJump(GetCharacterMovement()->JumpZVelocity);
	}
	if(LagCompensationComponent)
	{
		LagCompensationComponent->GP2Character = this;
		if(Controller)
		{
			LagCompensationComponent->GP2PlayerController = Cast<AGP2PlayerController>(Controller);
		}
	}
}

void AGP2Character::PlayFireMontage(bool bAiming)
{
	if(CombatComponent == nullptr || CombatComponent->EquippedWeapon == nullptr) return;

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if(AnimInstance && FireWeaponMontage)
	{
		AnimInstance->Montage_Play(FireWeaponMontage);
		FName SectionName;
		SectionName = bAiming ? FName("RifleAim") : FName("RifleHip");
		AnimInstance->Montage_JumpToSection(SectionName);
	}
}

void AGP2Character::PlayReloadMontage()
{
	if(CombatComponent == nullptr || CombatComponent->EquippedWeapon == nullptr) return;

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if(AnimInstance && ReloadMontage)
	{
		AnimInstance->Montage_Play(ReloadMontage);
		FName SectionName;
		switch (CombatComponent->EquippedWeapon->GetWeaponType())
		{
		case EWeaponType::EWT_AssaultRife:
			SectionName = FName("Rife");
			break;
		case EWeaponType::EWT_RocketLauncher:
			SectionName = FName("RocketLauncher");
			break;
		case EWeaponType::EWT_Pistol:
			SectionName = FName("Pistol");
			break;
		case EWeaponType::EWT_SMG:
			SectionName = FName("Pistol");
			break;
		case EWeaponType::EWT_ShotGun:
			SectionName = FName("Shotgun");
			break;
		case EWeaponType::EWT_Sniper:
			SectionName = FName("SniperRife");
			break;
		case EWeaponType::EWT_GrenadeLauncher:
			SectionName = FName("GrenadeLauncher");
			break;
		}
		AnimInstance->Montage_JumpToSection(SectionName);
	}
}

void AGP2Character::PlayElimMontage()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if(AnimInstance && ElimMontage)
	{
		AnimInstance->Montage_Play(ElimMontage);
	}
}

void AGP2Character::PlayThrowGrenadeMontage()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if(AnimInstance && ThrowGrenadeMonatge)
	{
		AnimInstance->Montage_Play(ThrowGrenadeMonatge);
	}
}

void AGP2Character::PlaySwapMontage()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if(AnimInstance && SwapMontage)
	{
		AnimInstance->Montage_Play(SwapMontage);
	}
}

void AGP2Character::Destroyed()
{
	Super::Destroyed();

	AGPGameMode* GPGameMode = Cast<AGPGameMode>(UGameplayStatics::GetGameMode(this));
	bool bMatchNotInProgress = GPGameMode && GPGameMode->GetMatchState() != MatchState::InProgress; //게임 진행 중이면 무기 제거하지 않음
	//쿨 다운 들어갔을 때 같은 때에 제거
	if(CombatComponent && CombatComponent->EquippedWeapon && bMatchNotInProgress)
	{
		CombatComponent->EquippedWeapon->Destroy();
	}
}

void AGP2Character::PlayHitReactMontage()
{
	if(CombatComponent == nullptr || CombatComponent->EquippedWeapon == nullptr) return;

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if(AnimInstance && HitReactMontage)
	{
		AnimInstance->Montage_Play(HitReactMontage);
		FName SectionName("FromFront");
		
		AnimInstance->Montage_JumpToSection(SectionName);
	}
}

void AGP2Character::ReceiveDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	AController* InstigatorController, AActor* DamageCauser)
{
	if(bElimmed) return;

	float DamageToHealth = Damage;
	if(Shield > 0.f)
	{
		if(Shield >= Damage)
		{
			Shield = FMath::Clamp(Shield - Damage, 0.f, MaxShield);
			DamageToHealth = 0.f;
		}
		else
		{
			DamageToHealth = FMath::Clamp(DamageToHealth - Shield, 0.f, Damage);
			Shield = 0.f;
		}
	}
	Health = FMath::Clamp(Health - DamageToHealth, 0.f, MaxHealth); //Health: Replicated
	UpdateHUDHealth();
	UpdateHUDShield();
	PlayHitReactMontage(); //서버에서만 작동, 클라이언트는 OnRep_Health() 에서

	if(Health == 0.f)
	{
		AGPGameMode* GPGameMode = GetWorld()->GetAuthGameMode<AGPGameMode>();
		if(GPGameMode)
		{
			GP2PlayerController = GP2PlayerController == nullptr ? Cast<AGP2PlayerController>(Controller) : GP2PlayerController;
			AGP2PlayerController* AttackerController = Cast<AGP2PlayerController>(InstigatorController);
			GPGameMode->PlayerEliminated(this, GP2PlayerController, AttackerController);
		}
	}
}

void AGP2Character::OnRep_ReplicatedMovement()
{
	Super::OnRep_ReplicatedMovement();

	SimProxiesTurn();
	
	TimeSinceLastMovementRoplication = 0.f;
}

//게임모드에서 실행, 서버에서만 실행
void AGP2Character::Elim(bool bPlayerQuitGame)
{
	if(CombatComponent)
	{
		if(CombatComponent->EquippedWeapon)
		{
			if(!CombatComponent->EquippedWeapon->bStartWeapon)
			{
				CombatComponent->EquippedWeapon->Dropped();
			}
			else
			{
				CombatComponent->EquippedWeapon->Destroy();
			}
		}
		if(CombatComponent->SecondWeapon)
		{
			if(!CombatComponent->SecondWeapon->bStartWeapon)
			{
				CombatComponent->SecondWeapon->Dropped();
			}
			else
			{
				CombatComponent->SecondWeapon->Destroy();
			}
		}
	}
	MulticastElim(bPlayerQuitGame);
}

void AGP2Character::ElimTimerFinished()
{
	AGPGameMode* GPGameMode = GetWorld()->GetAuthGameMode<AGPGameMode>();
	if(GPGameMode && !bQuitGame)
	{
		GPGameMode->RequestRespawn(this, Controller);
	}
	if(bQuitGame && IsLocallyControlled())
	{
		OnQuitGame.Broadcast();
	}
}

void AGP2Character::ServerQuitGame_Implementation()
{
	AGPGameMode* GPGameMode = GetWorld()->GetAuthGameMode<AGPGameMode>();
	GP2PlayerState = GP2PlayerState == nullptr ? GetPlayerState<AGP2PlayerState>() : GP2PlayerState;
	if(GPGameMode && GP2PlayerState)
	{
		GPGameMode->PlayerQuitGame(GP2PlayerState);
	}
}

void AGP2Character::MulticastElim_Implementation(bool bPlayerQuitGame)
{
	bQuitGame = bPlayerQuitGame;
	if(GP2PlayerController)
	{
		GP2PlayerController->SetHUDWeaponAmmo(0);
	}
	bElimmed = true;
	PlayElimMontage();

	// Dissolve 이펙트 시작
	if(DissolveMaterialInstance)
	{
		DynamicDissolveMaterialInstance = UMaterialInstanceDynamic::Create(DissolveMaterialInstance, this);

		GetMesh()->SetMaterial(0, DynamicDissolveMaterialInstance);
		DynamicDissolveMaterialInstance->SetScalarParameterValue(TEXT("Dissolve"), 0.55f);
		DynamicDissolveMaterialInstance->SetScalarParameterValue(TEXT("Glow"), 200.f);
	}
	StartDissolve();
	
	// Gameplay 입력 가능하지 않게, 카메라 돌려 보는 것은 가능
	bDisableGameplay = true;
	GetCharacterMovement()->DisableMovement(); //중력 제거
	if(CombatComponent)
	{
		CombatComponent->FireButtonPressed(false);
	}
	// 콜리전 비활성화
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Sniper 라면 Scope hide
	if(IsLocallyControlled() && CombatComponent && CombatComponent->bAiming && CombatComponent->EquippedWeapon && CombatComponent->EquippedWeapon->GetWeaponType() == EWeaponType::EWT_Sniper)
	{
		ShowScopeWidget(false);
	}
	if(LeadPlayerEffectComponent)
	{
		LeadPlayerEffectComponent->DestroyComponent();
	}

	GetWorldTimerManager().SetTimer(ElimTimer, this, &AGP2Character::ElimTimerFinished, ElimDelay);
}

void AGP2Character::PollInit()
{
	if(GP2PlayerState == nullptr)
	{
		//첫 프레임에는 null
		GP2PlayerState = GetPlayerState<AGP2PlayerState>();
		if(GP2PlayerState)
		{
			GP2PlayerState->AddScore(0.f);
			GP2PlayerState->AddDeath(0);

			AGPGameState* GPGameState = Cast<AGPGameState>(UGameplayStatics::GetGameState(this));
			if(GPGameState && GPGameState->TopScoringPlayers.Contains(GP2PlayerState))
			{
				MulticastLeader();
			}
		}
	}
}

void AGP2Character::SpawnDefaultWeapon()
{
	AGPGameMode* GPGameMode = Cast<AGPGameMode>(UGameplayStatics::GetGameMode(this));
	UWorld* World = GetWorld();
	if(GPGameMode && World && !bElimmed && DefaultWeaponClass)
	{
		AGPWeapon* StartWeapon = World->SpawnActor<AGPWeapon>(DefaultWeaponClass);
		StartWeapon->bStartWeapon = true;
		if(CombatComponent)
		{
			CombatComponent->EquipWeapon(StartWeapon);
		}
	}
}

void AGP2Character::Jump()
{
	if(bDisableGameplay)
		return;
	if(bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Super::Jump();
	}
}

void AGP2Character::CalculateAO_Pitch()
{
	AO_Pitch = GetBaseAimRotation().Pitch;
	/* 0~-90 이어야 하는데 360~270 이다 언리얼이 unsigned 로 압축해버림
	if(HasAuthority() && !IsLocallyControlled())
		UE_LOG(LogTemp, Warning, TEXT("AO_Ptich: %f"), AO_Pitch);
	*/
	if(AO_Pitch > 90.f && !IsLocallyControlled())
	{
		// map pitch from [270, 360) to [-90, 0)
		FVector2D InRange(270.f, 360.f);
		FVector2D OutRange(-90.f, 0.f);
		AO_Pitch = FMath::GetMappedRangeValueClamped(InRange, OutRange, AO_Pitch);
	}
}

void AGP2Character::Move(const FInputActionValue& InputActionValue)
{
	if(bDisableGameplay)
		return;
	const FVector2d InputAxisVector = InputActionValue.Get<FVector2d>();
	MoveCharacterByInputAxisVector(InputAxisVector);
	
}

void AGP2Character::Look_Mouse(const FInputActionValue& InputActionValue)
{
	
	const FVector2d InputAxisVector = InputActionValue.Get<FVector2d>();
	RotateControllerByInputAxisVector(InputAxisVector);
	
}

void AGP2Character::EquipButtonPressed(const FInputActionValue& InputActionValue)
{
	if(bDisableGameplay)
		return;

	if(CombatComponent)
	{
		if(CombatComponent->CombatState == ECombatState::ECS_Unoccupied)
		{
			ServerEquipButtonPressed();
		}
		if(CombatComponent->CanSwapWeapon() && !HasAuthority() && CombatComponent->CombatState == ECombatState::ECS_Unoccupied && OverlappingWeapon == nullptr)
		{
			PlaySwapMontage();
			CombatComponent->CombatState = ECombatState::ECS_SwapWeapon;
			bFinishSwap = false;
		}
	}
}

void AGP2Character::ServerEquipButtonPressed_Implementation()
{
	if(CombatComponent)
	{
		// 무기 아이템과 Overlap 되어 있다면 EquipWeapon
		if(OverlappingWeapon)
		{
			CombatComponent->EquipWeapon(OverlappingWeapon);
		}
		// Back 의 무기와 Swap 할 수 있다면 Swap
		else if (CombatComponent->CanSwapWeapon())
		{
			CombatComponent->SwapWeapon();
		}
	}
}

void AGP2Character::CrouchButtonPressed(const FInputActionValue& InputActionValue)
{
	if(bDisableGameplay)
		return;
	//정의 참조, replicate 되어 있음
	if(bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Crouch();	
	}
}

void AGP2Character::AimButtonPressed(const FInputActionValue& InputActionValue)
{
	if(bDisableGameplay)
		return;
	if(CombatComponent)
	{
		CombatComponent->SetAiming(true);
	}
}

void AGP2Character::AimButtonReleased(const FInputActionValue& InputActionValue)
{
	if(bDisableGameplay)
		return;
	if(CombatComponent)
	{
		CombatComponent->SetAiming(false);
	}
}

void AGP2Character::FireButtonPressed(const FInputActionValue& InputActionValue)
{
	if(bDisableGameplay)
		return;
	if(CombatComponent)
	{
		CombatComponent->FireButtonPressed(true);
	}
}

void AGP2Character::FireButtonReleased(const FInputActionValue& InputActionValue)
{
	if(bDisableGameplay)
		return;
	if(CombatComponent)
	{
		CombatComponent->FireButtonPressed(false);
	}
}

void AGP2Character::ReloadButtonPressed(const FInputActionValue& InputActionValue)
{
	if(bDisableGameplay)
		return;
	if(CombatComponent)
	{
		CombatComponent->Reload();
	}
}

void AGP2Character::ThrowGrenadeButtonPressed(const FInputActionValue& InputActionValue)
{
	if(CombatComponent)
	{
		CombatComponent->ThrowGrenade();
	}
}

void AGP2Character::MoveCharacterByInputAxisVector(FVector2d InputAxisVector)
{
	
	//Controller의 Rotation 정보, Move를 위해 Yaw Rotation 값만을 고려
	const FRotator Rotation = GetControlRotation();
	const FRotator YawRotation(0.f, Rotation.Yaw, 0.f);
	//Forward Vector, 회전 행렬의 X축 단위 벡터
	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	//Right 방향, 회전 행렬의 Y축 단위 벡터
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	//Move가 매 tick 마다 호출되면 Pawn이 Valid 하기 전에 호출될 수도 있으므로 유효성 체크
	if(APawn* ControlledPawn = this)
	{
		ControlledPawn->AddMovementInput(ForwardDirection, InputAxisVector.Y);
		ControlledPawn->AddMovementInput(RightDirection, InputAxisVector.X);
	}
	
}

void AGP2Character::BindingFunctionToInputAction()
{
	//플레이어컨트롤러의 변수 InputComponent 를 위한 Enhanced Input 을 위한 변수로 변경
	UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent);
	//Move 함수가 MoveAction 에 바인딩 됨
	EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AGP2Character::Move);
	//Look_Mouse 함수가 Look_Mouse_Action 에 바인딩 됨
	EnhancedInputComponent->BindAction(Look_Mouse_Action, ETriggerEvent::Triggered, this, &AGP2Character::Look_Mouse);
	//Jump 인풋액션에 대해 함수 바인딩
	EnhancedInputComponent->BindAction(Jump_Action, ETriggerEvent::Started, this, &AGP2Character::Jump);
	//Equip 인풋액션에 대해 함수 바인딩
	EnhancedInputComponent->BindAction(Equip_Action, ETriggerEvent::Started, this, &AGP2Character::EquipButtonPressed);
	//Crouch 인풋액션에 대해 함수 바인딩
	EnhancedInputComponent->BindAction(Crouch_Action, ETriggerEvent::Started, this, &AGP2Character::CrouchButtonPressed);
	//Aim 인풋액션에 대해 함수 바인딩
	EnhancedInputComponent->BindAction(Aim_Action, ETriggerEvent::Started, this, &AGP2Character::AimButtonPressed);
	EnhancedInputComponent->BindAction(Aim_Action, ETriggerEvent::Completed, this, &AGP2Character::AimButtonReleased);
	//Fire 인풋액션에 대해 함수 바인딩
	EnhancedInputComponent->BindAction(Fire_Action, ETriggerEvent::Started, this, &AGP2Character::FireButtonPressed);
	EnhancedInputComponent->BindAction(Fire_Action, ETriggerEvent::Completed, this, &AGP2Character::FireButtonReleased);
	//Reload 대해 함수 바인딩
	EnhancedInputComponent->BindAction(Reload_Action, ETriggerEvent::Started, this, &AGP2Character::ReloadButtonPressed);
	//ThrowGrenade 대해 함수 바인딩
	EnhancedInputComponent->BindAction(ThrowGrenade_Action, ETriggerEvent::Started, this, &AGP2Character::ThrowGrenadeButtonPressed);
}

void AGP2Character::RotateControllerByInputAxisVector(FVector2d InputAxisVector)
{
	AddControllerPitchInput(InputAxisVector.Y);
	AddControllerYawInput(InputAxisVector.X);
}

void AGP2Character::AimOffset(float DeltaSeconds)
{
	if(CombatComponent && CombatComponent->EquippedWeapon == nullptr) return;
	float Speed = CalculateSpeed();
	bool bIsInAir = GetCharacterMovement()->IsFalling();

	if(Speed == 0.f && !bIsInAir) // standing still, not jumping
	{
		bRotateRootBone = true;
		FRotator CurrentAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		FRotator DeltaAimRotation = UKismetMathLibrary::NormalizedDeltaRotator(CurrentAimRotation, StartingAimRotation);
		AO_Yaw = DeltaAimRotation.Yaw;
		
		if(TurningInPlace == ETurningInPlace::ETIP_NotTurning)
		{
			InterpAO_Yaw = AO_Yaw;
		}
		
		bUseControllerRotationYaw = true;
		TurnInPlace(DeltaSeconds);
		
	}
	if(Speed > 0.f || bIsInAir) // running, or jumping
	{
		bRotateRootBone = false;
		StartingAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		AO_Yaw = 0.f;
		bUseControllerRotationYaw = true;
		TurningInPlace = ETurningInPlace::ETIP_NotTurning;
	}

	CalculateAO_Pitch();
}

void AGP2Character::SimProxiesTurn()
{
	if(CombatComponent == nullptr || CombatComponent->EquippedWeapon == nullptr) return;
	bRotateRootBone = false;
	
	
	float Speed = CalculateSpeed();
	if(Speed > 0.f)
	{
		TurningInPlace = ETurningInPlace::ETIP_NotTurning;
		return;
	}
	
	ProxyRotationLastFrame = ProxyRotation;
	ProxyRotation = GetActorRotation();
	ProxyYaw = UKismetMathLibrary::NormalizedDeltaRotator(ProxyRotation, ProxyRotationLastFrame).Yaw;
	
	//프레임간의 Rotation 차이가 TurnThreshold 보다 클 경우 Turn
	if(FMath::Abs(ProxyYaw) > TurnThreshold)
	{
		if(ProxyYaw > TurnThreshold)
		{
			TurningInPlace = ETurningInPlace::ETIP_Right;
		}
		else if(ProxyYaw < -TurnThreshold)
		{
			TurningInPlace = ETurningInPlace::ETIP_Left;
		}
		else
		{
			TurningInPlace = ETurningInPlace::ETIP_NotTurning;
		}
		return;
	}
	TurningInPlace = ETurningInPlace::ETIP_NotTurning;
}

void AGP2Character::TurnInPlace(float DeltaSeconds)
{
	if(AO_Yaw > 90.f)
	{
		TurningInPlace = ETurningInPlace::ETIP_Right;
	}
	else if (AO_Yaw < -90.f)
	{
		TurningInPlace = ETurningInPlace::ETIP_Left;
	}
	if(TurningInPlace != ETurningInPlace::ETIP_NotTurning)
	{
		InterpAO_Yaw = FMath::FInterpTo(InterpAO_Yaw, 0.f, DeltaSeconds, 5.f);
		AO_Yaw = InterpAO_Yaw;
		if(FMath::Abs(AO_Yaw) < 15.f)
		{
			TurningInPlace = ETurningInPlace::ETIP_NotTurning;
			StartingAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		}
	}
}

float AGP2Character::CalculateSpeed()
{
	FVector Velocity = GetVelocity();
	Velocity.Z = 0.f;
	float Speed = Velocity.Size();
	return Speed;
}

void AGP2Character::HideCharacter()
{
	if(!IsLocallyControlled()) return;
	if((Camera->GetComponentLocation() - GetActorLocation()).Size() < CameraThreshold) // 카메라 가까워지면 캐릭터 숨기기
	{
		GetMesh()->SetVisibility(false);
		if(CombatComponent&& CombatComponent->EquippedWeapon && CombatComponent->EquippedWeapon->GetWeaponMesh())
		{
			CombatComponent->EquippedWeapon->GetWeaponMesh()->bOwnerNoSee = true;
		}
	}
	else //카메라 멀어지면 다시 원래대로
	{
		GetMesh()->SetVisibility(true);
		if(CombatComponent&& CombatComponent->EquippedWeapon && CombatComponent->EquippedWeapon->GetWeaponMesh())
		{
			CombatComponent->EquippedWeapon->GetWeaponMesh()->bOwnerNoSee = false;
		}
	}
}

//Health Replicated 일 때 실행
void AGP2Character::OnRep_Health(float LastHealth)
{
	UpdateHUDHealth();

	// 체력이 감소하는 경우라면 HitReact
	if(Health < LastHealth)
	{
		PlayHitReactMontage();
	}
}

void AGP2Character::OnRep_Shield(float LastShield)
{
	UpdateHUDShield();

	// 체력이 감소하는 경우라면 HitReact
	if(Health < LastShield)
	{
		PlayHitReactMontage();
	}
}

void AGP2Character::UpdateHUDHealth()
{
	GP2PlayerController = GP2PlayerController == nullptr ? Cast<AGP2PlayerController>(Controller) : GP2PlayerController;
	if(GP2PlayerController)
	{
		GP2PlayerController->SetHUDHealth(Health, MaxHealth);
	}
}

void AGP2Character::UpdateHUDShield()
{
	
	GP2PlayerController = GP2PlayerController == nullptr ? Cast<AGP2PlayerController>(Controller) : GP2PlayerController;
	if(GP2PlayerController)
	{
		GP2PlayerController->SetHUDShield(Shield, MaxShield);
	}
}

void AGP2Character::UpdateHUDAmmo()
{
	GP2PlayerController = GP2PlayerController == nullptr ? Cast<AGP2PlayerController>(Controller) : GP2PlayerController;
	if(GP2PlayerController && CombatComponent && CombatComponent->EquippedWeapon)
	{
		GP2PlayerController->SetHUDCarriedAmmo(CombatComponent->CarriedAmmo);
		GP2PlayerController->SetHUDWeaponAmmo(CombatComponent->EquippedWeapon->GetAmmo());
	}
}

void AGP2Character::UpdateDissolveMaterial(float DissolveValue)
{
	if(DynamicDissolveMaterialInstance)
	{
		DynamicDissolveMaterialInstance->SetScalarParameterValue(TEXT("Dissolve"), DissolveValue);
	}
}

void AGP2Character::StartDissolve()
{
	DissolveTrack.BindDynamic(this, &AGP2Character::UpdateDissolveMaterial);
	if(DissolveCurve && DissolveTimeline)
	{
		DissolveTimeline->AddInterpFloat(DissolveCurve, DissolveTrack);
		DissolveTimeline->Play();
	}
}

void AGP2Character::SetOverlappingWeapon(AGPWeapon* GPWeapon)
{
	if(OverlappingWeapon)
	{
		OverlappingWeapon->ShowPickupWidget(false);
	}
	OverlappingWeapon = GPWeapon;
	if (IsLocallyControlled())
	{
		if(OverlappingWeapon)
		{
			OverlappingWeapon->ShowPickupWidget(true);
		}
	}
}

bool AGP2Character::IsWeaponEquipped()
{
	return (CombatComponent && CombatComponent->EquippedWeapon);
}

bool AGP2Character::IsAiming()
{
	return (CombatComponent && CombatComponent->bAiming);
}

AGPWeapon* AGP2Character::GetEquippedWeapon()
{
	if(CombatComponent == nullptr) return nullptr;
	return CombatComponent->EquippedWeapon;
}

FVector AGP2Character::GetHitTarget() const
{
	if(CombatComponent == nullptr) return FVector();
	return CombatComponent->HitTarget;
}

ECombatState AGP2Character::GetCombatState() const
{
	if(CombatComponent == nullptr) return ECombatState::ECS_MAX;
	return CombatComponent->CombatState;
}

bool AGP2Character::IsLocallyReloading()
{
	if(CombatComponent == nullptr)
		return false;

	return CombatComponent->bLocallyReloading;
}

void AGP2Character::OnRep_OverlappingWeapon(AGPWeapon* LastWeapon)
{
	if(OverlappingWeapon)
	{
		OverlappingWeapon->ShowPickupWidget(true);
	}
	if(LastWeapon)
	{
		LastWeapon->ShowPickupWidget(false);
	}
}

void AGP2Character::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	BindingFunctionToInputAction();
}



