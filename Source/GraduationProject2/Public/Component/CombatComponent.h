// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GP2Types/CombatState.h"
#include "HUD/GPHUD.h"
#include "Weapon/WeaponType.h"
#include "CombatComponent.generated.h"



class AGP2PlayerController;
class AGPHUD;
class AGPPlayerController;
class AGP2Character;
class AGPWeapon;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class GRADUATIONPROJECT2_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UCombatComponent();
	friend AGP2Character;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	void EquipWeapon(AGPWeapon* WeaponToEquip);
	void SwapWeapon();
	void Reload();
	void UpdateAmmoValue();
	void JumpToShotgunEnd();

	// 애님 노티파이에서 실행
	UFUNCTION(BlueprintCallable)
	void ThrowGrenadeFinished();

	UFUNCTION(BlueprintCallable)
	void LaunchGrenade();
	
	UFUNCTION(BlueprintCallable)
	void FinishReload(); //애니메이션 몽타주에 연결
	UFUNCTION(BlueprintCallable)
	void FinishSwap(); //애니메이션 몽타주에 연결
	UFUNCTION(BlueprintCallable)
	void SwapAttachWeapon(); //애니메이션 몽타주에 연결
	void FireButtonPressed(bool bPressed);

	UFUNCTION(BlueprintCallable)
	void ShotgunShellReload();

	void UpdateShotgunAmmoValues();
	UFUNCTION(Server, Reliable)
	void ServerLaunchGrenade(const FVector_NetQuantize& Target);

	void PickupAmmoItem(EWeaponType WeaponType, int32 AmmoAmount);

	bool bLocallyReloading = false;
protected:
	virtual void BeginPlay() override;
	
	void SetAiming(bool bIsAiming);

	UFUNCTION(Server, Reliable)
	void ServerSetAiming(bool bIsAiming);

	UFUNCTION()
	void OnRep_EquippedWeapon();
	UFUNCTION()
	void OnRep_SecondWeapon();
	void Fire();
	void FireProjectileWeapon();
	void FireHitscanWeapon();
	void FireShotgunWeapon();
	void LocalFire(const FVector_NetQuantize& TraceHitTarget);
	void LocalShotGunFire(const TArray<FVector_NetQuantize>& TraceHitTargets);
	//Fire를 server 에 알리기 위한 ServerRPC
	UFUNCTION(Server, Reliable, WithValidation)
	void ServerFire(const FVector_NetQuantize& TraceHitTarget, float FireDelay);
	
	UFUNCTION(NetMulticast, Reliable)
	void MulticastFire(const FVector_NetQuantize& TraceHitTarget);
	
	UFUNCTION(Server, Reliable, WithValidation)
	void ServerShoutGunFire(const TArray<FVector_NetQuantize>& TraceHitTargets, float FireDelay);
	UFUNCTION(NetMulticast, Reliable)
	void MulticastShoutGunFire(const TArray<FVector_NetQuantize>& TraceHitTargets);

	
	void TraceForScreenCenter(FHitResult& TraceHitResult);

	//화면의 조준점 설정, Tick Component 에서 실행
	void SetHUDCrosshair(float DeltaTime);

	UFUNCTION(Server, Reliable)
	void ServerReload();
	//server와 client 모두에서 일어나는 Reload 관련 일 실행
	void HandleReload();
	int32 AmountToReload();

	// Throw Grenade
	void ThrowGrenade();
	UFUNCTION(Server, Reliable)
	void ServerThrowGrenade();
	UPROPERTY(EditAnywhere)
	TSubclassOf<class AGPProjectile> ThrowGrenadeClass;
	void ShowAttachedGrenade(bool bShowGrenade);
	UPROPERTY(ReplicatedUsing= OnRep_Grenade)
	int32 Grenade = 5;
	UFUNCTION()
	void OnRep_Grenade();
	UPROPERTY(EditAnywhere)
	int32 MaxGrenade = 5;
	void UpdateHUDGrenade();

	// 리팩토링
	void DropEquippedWeapon();
	void AttachActorToRightHand(AActor* ActorToAttach);
	void AttachActorToLeftHand(AActor* ActorToAttach);
	void AttachActorToBack(AActor* ActorToAttach);
	void UpdateCarriedAmmo();
	void PlayEquipWeaponSound(AGPWeapon* WeaponToEquip);
	void ReloadEmptyWeapon();
	void EquipFirstWeapon(AGPWeapon* WeaponToEquip);
	void EquipSecondWeapon(AGPWeapon* WeaponToEquip);
	
private:
	UPROPERTY()
	AGP2Character* GP2Character;
	UPROPERTY()
	AGP2PlayerController* GP2PlayerController;
	UPROPERTY()
	AGPHUD* GPHUD;

	UPROPERTY(ReplicatedUsing= OnRep_EquippedWeapon)
	AGPWeapon* EquippedWeapon;

	UPROPERTY(ReplicatedUsing= OnRep_SecondWeapon)
	AGPWeapon* SecondWeapon;

	// Official 버전
	UPROPERTY(ReplicatedUsing = OnRep_Aiming)
	bool bAiming = false;

	// 컨트롤러가 누르고 있는지 확인 용 변수
	bool bAimButtonPressed = false;

	UFUNCTION()
	void OnRep_Aiming();
	

	

	UPROPERTY(EditAnywhere)
	float BaseWalkSpeed;
	UPROPERTY(EditAnywhere)
	float AimWalkSpeed;

	bool bFireButtonPressed;

	FHUDPackage HUDPackage;
	float CrosshairVelocityFactor;
	float CrosshairInAirFactor;
	float CrosshairAimFactor;
	float CrosshairShootingFactor;

	FVector HitTarget;

	//Aiming
	//Field Of View 기본
	float DefaultFOV;
	UPROPERTY(EditAnywhere)
	float ZoomedFOV = 30.f;
	float CurrentFOV;
	UPROPERTY(EditAnywhere)
	float ZoomInterpSpeed = 20.f;
	//handle FOV when aiming
	void InterpFOV(float DeltaTime);

	//자동사격

	FTimerHandle FireTimer;
	
	void StartFireTimer();
	void FireTimerFinished();
	
	bool bCanFire = true;

	bool CanFire();

	//현재 equipped 중인 무기 타입의 CarriedAmmo
	UPROPERTY(ReplicatedUsing= OnRep_CarriedAmmo)
	int32 CarriedAmmo;

	UFUNCTION()
	void OnRep_CarriedAmmo();

	//Key: 무기 타입 Value: CarriedAmmo 수, map 은 해시 사용하므로 replicated 불가
	TMap<EWeaponType, int32> CarriedAmmoMap;

	UPROPERTY(EditAnywhere)
	int32 MaxCarriedAmmo = 300;

	//초기 CarriedAmmo
	UPROPERTY(EditAnywhere)
	int32 StartARAmmo = 30;

	UPROPERTY(EditAnywhere)
	int32 StartRocketAmmo = 0;

	UPROPERTY(EditAnywhere)
	int32 StartPistolAmmo = 0;

	UPROPERTY(EditAnywhere)
	int32 StartSMGAmmo = 0;

	UPROPERTY(EditAnywhere)
	int32 StartShotGunAmmo = 0;

	UPROPERTY(EditAnywhere)
	int32 StartSniperAmmo = 0;

	UPROPERTY(EditAnywhere)
	int32 StartGrenadeLauncherAmmo = 0;
	
	void InitCarriedAmmo();

	UPROPERTY(ReplicatedUsing= OnRep_CombatState)
	ECombatState CombatState = ECombatState::ECS_Unoccupied;
	UFUNCTION()
	void OnRep_CombatState();
public:	
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	FORCEINLINE int32 GetGrenade() const {return Grenade;}
	bool CanSwapWeapon();
};
