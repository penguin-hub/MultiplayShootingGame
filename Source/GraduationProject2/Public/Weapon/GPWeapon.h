// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "WeaponType.h"
#include "GameFramework/Actor.h"
#include "GPWeapon.generated.h"

class USoundCue;
class AGP2PlayerController;
class AGP2Character;
class UWidgetComponent;
class UAnimationAsset;
class ACasing;
class UTexture2D;

UENUM(BlueprintType)
enum class EWeaponState : uint8
{
	EWS_Initial UMETA(DisplayName = "Initial State"),
	EWS_Equipped UMETA(DisplayName = "Equipped"),
	EWS_EquippedSecond UMETA(DisplayName = "EquippedSecond"),
	EWS_Dropped UMETA(DisplayName = "Dropped"),

	EWS_Max UMETA(DisplayName = "DefaultMax")
};

UENUM(BlueprintType)
enum class EFireType : uint8
{
	EFT_HitScan UMETA(DisplayName = "HitScan Weapon"),
	EFT_Projectile UMETA(DisplayName = "Projectile Weapon"),
	EFT_Shotgun UMETA(DisplayName = "Shotgun Weapon"),

	EFT_Max UMETA(DisplayName = "DefaultMax")
	
};

class USphereComponent;

UCLASS()
class GRADUATIONPROJECT2_API AGPWeapon : public AActor
{
	GENERATED_BODY()
	
public:
	AGPWeapon();
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnRep_Owner() override;
	void ShowPickupWidget(bool bShowWidget);
	void Dropped();
	void AddAmmo(int32 AmmoToAdd);

	virtual void Fire(const FVector& HitTarget);

	// HUD 의 조준점을 위한 변수들
	UPROPERTY(EditAnywhere, Category= Weapon)
	UTexture2D* CrosshairCenter;
	UPROPERTY(EditAnywhere, Category= Weapon)
	UTexture2D* CrosshairLeft;
	UPROPERTY(EditAnywhere, Category= Weapon)
	UTexture2D* CrosshairRight;
	UPROPERTY(EditAnywhere, Category= Weapon)
	UTexture2D* CrosshairTop;
	UPROPERTY(EditAnywhere, Category= Weapon)
	UTexture2D* CrosshairBottom;

	//자동 사격
	UPROPERTY(EditAnywhere, Category= Weapon)
	float FireDelay = .15f;
	UPROPERTY(EditAnywhere, Category= Weapon)
	bool bAutomatic = true;

	void SetHUDAmmo();

	UPROPERTY(EditAnywhere, Category= Weapon)
	USoundCue* EquipSound;

	// Enable or Disable custom depth
	void EnableCustomDepth(bool bEnable);

	// StartWeapon 이면 Drop 하지 않고 Destroy 한다.
	bool bStartWeapon = false;

	UPROPERTY(EditAnywhere)
	EFireType FireType;

	UPROPERTY(EditAnywhere, Category="Scatter")
	bool bUseScatter = false;
	FVector ScatterTrace(const FVector& HitTarget);
protected:
	virtual void BeginPlay() override;
	virtual void OnWeaponStateSet();
	virtual void OnEquipped();
	virtual void OnEquippedSecond();
	virtual void OnDropped();

	//OnComponentBeginOverlapd와 OnComponentEndOverlap에 연결하기 위한 함수
	UFUNCTION()
	virtual void OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	UFUNCTION()
	void OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
	//Scatter
	UPROPERTY(EditAnywhere, Category="Scatter")
	float DistanceToSphere = 800.f;
	UPROPERTY(EditAnywhere, Category="Scatter")
	float SphereRadius = 75.f;

	UPROPERTY(EditAnywhere)
	float Damage = 20.f;
	UPROPERTY(EditAnywhere)
	float HeadShotDamage = 50.f;
	UPROPERTY(Replicated, EditAnywhere)
	bool bUseServerSideRewind = false;

	UPROPERTY()
	AGP2Character* GP2OwnerCharacter;
	UPROPERTY()
	AGP2PlayerController* GP2OwnerPlayerController;
	UFUNCTION()
	void OnPingHigh(bool bPingisHigh);
private:
	UPROPERTY(VisibleAnywhere, Category= Weapon)
	USkeletalMeshComponent* WeaponMesh;

	UPROPERTY(VisibleAnywhere, Category= Weapon)
	USphereComponent* WeaponSphere;

	UPROPERTY(ReplicatedUsing= OnRep_WeaponState, VisibleAnywhere, Category= Weapon)
	EWeaponState WeaponState;

	UFUNCTION()
	void OnRep_WeaponState();

	//WeaponSphere 접근 시에 Pickup Text 표시를 위한 위젯
	UPROPERTY(VisibleAnywhere, Category= Weapon)
	UWidgetComponent* PickupWidget;

	UPROPERTY(EditAnywhere, Category= Weapon)
	UAnimationAsset* FireAnimation;

	UPROPERTY(EditAnywhere, Category= Weapon)
	TSubclassOf<ACasing> CasingClass;

	//Aim 시에 줌인
	UPROPERTY(EditAnywhere, Category= Weapon)
	float ZoomedFOV = 30.f;
	UPROPERTY(EditAnywhere, Category= Weapon)
	float ZoomInterpSpeed = 20.f;

	//Ammo
	UPROPERTY(EditAnywhere, Category= Weapon)
	int32 Ammo;
	UPROPERTY(EditAnywhere, Category= Weapon)
	int32 MagCapactiy;

	UFUNCTION(Client, Reliable)
	void ClientUpdateAmmo(int32 ServerAmmo);
	UFUNCTION(Client, Reliable)
	void ClientAddAmmo(int32 AmmoToAdd);

	void SpendRound(); //Ammo 하나 빼고 Owner 확인

	// The number of unprocessed server requests for Ammo
	// SpendRound 에서 감소, ClientUpdateAmmo 에서 증가
	int32 Sequence = 0;

	

	UPROPERTY(EditAnywhere, Category= Weapon)
	EWeaponType WeaponType;

	
public:
	void SetWeaponState(EWeaponState State);
	FORCEINLINE USphereComponent* GetWeaponSphere() const {return WeaponSphere;}
	FORCEINLINE USkeletalMeshComponent* GetWeaponMesh() const{return WeaponMesh;}

	FORCEINLINE float GetZoomedFOV() const { return ZoomedFOV;}
	FORCEINLINE float GetZoomInterpSpeed() const { return ZoomInterpSpeed;}
	bool IsAmmoEmpty();
	bool IsAmmoFull();
	FORCEINLINE EWeaponType GetWeaponType() const {return WeaponType;}

	//CombatComponent에서 접근
	FORCEINLINE int32 GetAmmo() const {return Ammo;}
	FORCEINLINE int32 GetMagCapacity() const {return MagCapactiy;}

	FORCEINLINE float GetDamage() const {return Damage;}
	FORCEINLINE float GetHeadShotDamage() const {return HeadShotDamage;}
};
