// Fill out your copyright notice in the Description page of Project Settings.


#include "Component/GPLagCompensationComponent.h"

#include "Character/GP2Character.h"
#include "Components/BoxComponent.h"
#include "GraduationProject2/GraduationProject2.h"
#include "Kismet/GameplayStatics.h"
#include "Weapon/GPWeapon.h"

UGPLagCompensationComponent::UGPLagCompensationComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	
}

void UGPLagCompensationComponent::BeginPlay()
{
	Super::BeginPlay();
	
}

FServerSideRewindResult UGPLagCompensationComponent::ConfirmHit(const FFramePackage& Package,
	AGP2Character* HitCharacter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize& HitLocation)
{
	if(HitCharacter == nullptr) return FServerSideRewindResult();
	// 박스들을 옮겨 체크를 끝낸 후 다시 원래 자리로 돌려놓기 위한 기존 프레임 정보
	FFramePackage CurrentFrame;
	// HitCharacter 의 박스 정보들을 저장
	CacheBoxPositions(HitCharacter, CurrentFrame);
	// HitCharacter 의 박스들을 Package 의 프레임 정보대로 Move
	MoveBoxes(HitCharacter, Package);
	// 캐릭터 메쉬 제외하고 Box 만을 트레이싱
	EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::NoCollision);

	// Head 를 먼저 Check
	UBoxComponent* HeadBox = HitCharacter->HitCollisionBoxes[FName("head")];
	HeadBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	HeadBox->SetCollisionResponseToChannel(ECC_HitBox, ECR_Block);

	FHitResult ConfirmHitResult;
	// 안전하게 End 조금 더 먼 거리로
	const FVector TraceEnd = TraceStart + (HitLocation - TraceStart) * 1.25f;
	// LineTrace
	UWorld* World = GetWorld();
	if(World)
	{
		World->LineTraceSingleByChannel(ConfirmHitResult, TraceStart, TraceEnd, ECC_HitBox);
		// Head Hit 했는지 확인
		if(ConfirmHitResult.bBlockingHit)
		{
			// Hit Debug
			if(ConfirmHitResult.Component.IsValid())
			{
				UBoxComponent* Box = Cast<UBoxComponent>(ConfirmHitResult.Component);
				if(Box)
				{
					DrawDebugBox(GetWorld(), Box->GetComponentLocation(), Box->GetScaledBoxExtent(), FQuat(Box->GetComponentRotation()), FColor::Red, true);
				}
			}
			// 원래 자리로 돌려놓고 NoCollision
			ResetHitBoxes(HitCharacter, CurrentFrame);
			EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::QueryAndPhysics);
			// Hit 성공 HeadShot 성공
			return FServerSideRewindResult{true, true};
		}
		else // Head Hit 안 했음, 다른 박스들 다시 확인
		{
			// 박스들 Collision 활성화
			for(auto& HitBoxPair : HitCharacter->HitCollisionBoxes)
			{
				if(HitBoxPair.Value != nullptr)
				{
					HitBoxPair.Value->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
					HitBoxPair.Value->SetCollisionResponseToChannel(ECC_HitBox, ECollisionResponse::ECR_Block);
				}
			}
			// LineTrace
			World->LineTraceSingleByChannel(ConfirmHitResult, TraceStart, TraceEnd, ECC_HitBox);
			if(ConfirmHitResult.bBlockingHit)
			{
				if(ConfirmHitResult.Component.IsValid())
				{
					UBoxComponent* Box = Cast<UBoxComponent>(ConfirmHitResult.Component);
					if(Box)
					{
						DrawDebugBox(GetWorld(), Box->GetComponentLocation(), Box->GetScaledBoxExtent(), FQuat(Box->GetComponentRotation()), FColor::Blue, false, 8.f);
					}
				}
				
				ResetHitBoxes(HitCharacter, CurrentFrame);
				EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::QueryAndPhysics);
				// Hit 성공, HeadShot 실패
				return FServerSideRewindResult{true, false};
			}
		}
	}

	// Miss
	ResetHitBoxes(HitCharacter, CurrentFrame);
	EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::QueryAndPhysics);
	return FServerSideRewindResult{false, false};
}

// 라인 트레이스 대신에 Projectile Path 예상
FServerSideRewindResult UGPLagCompensationComponent::ProjectileConfirmHit(const FFramePackage& Package,
	AGP2Character* HitCharacter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize100& InitialVelocity,
	float HitTime)
{
	// 박스들을 옮겨 체크를 끝낸 후 다시 원래 자리로 돌려놓기 위한 기존 프레임 정보
	FFramePackage CurrentFrame;
	// HitCharacter 의 박스 정보들을 저장
	CacheBoxPositions(HitCharacter, CurrentFrame);
	// HitCharacter 의 박스들을 Package 의 프레임 정보대로 Move
	MoveBoxes(HitCharacter, Package);
	// 캐릭터 메쉬 제외하고 Box 만을 트레이싱
	EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::NoCollision);

	// Head 를 먼저 Check
	UBoxComponent* HeadBox = HitCharacter->HitCollisionBoxes[FName("head")];
	HeadBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	HeadBox->SetCollisionResponseToChannel(ECC_HitBox, ECR_Block);

	// Projectile Path 경로 계산
	FPredictProjectilePathParams PathParams;
	PathParams.bTraceWithChannel = true;
	PathParams.bTraceWithCollision = true;
	PathParams.MaxSimTime = MaxRecordTime;
	PathParams.LaunchVelocity = InitialVelocity;
	PathParams.StartLocation = TraceStart;
	PathParams.SimFrequency = 15.f;
	PathParams.ProjectileRadius = 5.f;
	PathParams.TraceChannel = ECC_HitBox;
	PathParams.ActorsToIgnore.Add(GetOwner());
	PathParams.DrawDebugTime = 5.f;
	PathParams.DrawDebugType = EDrawDebugTrace::ForDuration;
	FPredictProjectilePathResult PathResult;
	UGameplayStatics::PredictProjectilePath(this, PathParams, PathResult);
	// Head 에 대해 Hit 여부 확인
	if(PathResult.HitResult.bBlockingHit) 
	{
		if(PathResult.HitResult.Component.IsValid())
		{
			UBoxComponent* Box = Cast<UBoxComponent>(PathResult.HitResult.Component);
			if(Box)
			{
				DrawDebugBox(GetWorld(), Box->GetComponentLocation(), Box->GetScaledBoxExtent(), FQuat(Box->GetComponentRotation()), FColor::Red, false, 8.f);
			}
		}
			
		ResetHitBoxes(HitCharacter, CurrentFrame);
		EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::QueryAndPhysics);
		//  Hit 성공 HeadShot 성공
		return FServerSideRewindResult{true, true};
	}
	else // Head 아닌 다른 Box 들에 대하여 Hit 여부 확인
	{
		for(auto& HitBoxPair : HitCharacter->HitCollisionBoxes)
		{
			if(HitBoxPair.Value != nullptr)
			{
				HitBoxPair.Value->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
				HitBoxPair.Value->SetCollisionResponseToChannel(ECC_HitBox, ECollisionResponse::ECR_Block);
			}
		}
		UGameplayStatics::PredictProjectilePath(this, PathParams, PathResult);
		if(PathResult.HitResult.bBlockingHit)
		{
			if(PathResult.HitResult.Component.IsValid())
			{
				UBoxComponent* Box = Cast<UBoxComponent>(PathResult.HitResult.Component);
				if(Box)
				{
					DrawDebugBox(GetWorld(), Box->GetComponentLocation(), Box->GetScaledBoxExtent(), FQuat(Box->GetComponentRotation()), FColor::Blue, false, 8.f);
				}
			}
				
			ResetHitBoxes(HitCharacter, CurrentFrame);
			EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::QueryAndPhysics);
			// Hit 성공, HeadShot 실패
			return FServerSideRewindResult{true, false};
		}
	}

	ResetHitBoxes(HitCharacter, CurrentFrame);
	EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::QueryAndPhysics);
	// No Hit, No HeadShot
	return FServerSideRewindResult{false, false};
}

FShotgunServerSideRewindResult UGPLagCompensationComponent::ShotgunConfirmHit(
	const TArray<FFramePackage>& FramePackages, const FVector_NetQuantize& TraceStart,
	const TArray<FVector_NetQuantize>& HitLocations)
{
	for(auto& Frame : FramePackages)
	{
		if(Frame.Character == nullptr) return FShotgunServerSideRewindResult();
	}
	FShotgunServerSideRewindResult ShotgunResult;
	// 현재 프레임들 저장
	TArray<FFramePackage> CurrentFrames;
	for(auto& Frame : FramePackages)
	{
		FFramePackage CurrentFrame;
		CurrentFrame.Character = Frame.Character;
		CacheBoxPositions(Frame.Character, CurrentFrame);
		MoveBoxes(Frame.Character, Frame);
		EnableCharacterMeshCollision(Frame.Character, ECollisionEnabled::NoCollision);
		CurrentFrames.Add(CurrentFrame);
	}
	for(auto& Frame : FramePackages)
	{
		// Head Box 먼저 확인
		UBoxComponent* HeadBox = Frame.Character->HitCollisionBoxes[FName("head")];
		HeadBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		HeadBox->SetCollisionResponseToChannel(ECC_HitBox, ECR_Block);
	}
	//헤드샷 여부 확인
	UWorld* World = GetWorld();
	for(auto& HitLocation : HitLocations)
	{
		FHitResult ConfirmHitResult;
		const FVector TraceEnd = TraceStart + (HitLocation - TraceStart) * 1.25f;
		
		if(World)
		{
			World->LineTraceSingleByChannel(ConfirmHitResult, TraceStart, TraceEnd, ECC_HitBox);
			AGP2Character* HitCharacter = Cast<AGP2Character>(ConfirmHitResult.GetActor());
			if(HitCharacter)
			{
				if(ConfirmHitResult.Component.IsValid())
				{
					UBoxComponent* Box = Cast<UBoxComponent>(ConfirmHitResult.Component);
					if(Box)
					{
						DrawDebugBox(GetWorld(), Box->GetComponentLocation(), Box->GetScaledBoxExtent(), FQuat(Box->GetComponentRotation()), FColor::Red, false, 8.f);
					}
				}
				// 헤드샷 성공
				if(ShotgunResult.HeadShots.Contains(HitCharacter))
				{
					ShotgunResult.HeadShots[HitCharacter]++;
				}
				else
				{
					ShotgunResult.HeadShots.Emplace(HitCharacter, 1);
				}
			}
		}
	}
	// Head 를 제외한 다른 박스들 활성화 후 Check
	for(auto& Frame : FramePackages)
	{
		for(auto& HitBoxPair : Frame.Character->HitCollisionBoxes)
		{
			if(HitBoxPair.Value != nullptr)
			{
				HitBoxPair.Value->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
				HitBoxPair.Value->SetCollisionResponseToChannel(ECC_HitBox, ECollisionResponse::ECR_Block);
			}
		}
		UBoxComponent* HeadBox = Frame.Character->HitCollisionBoxes[FName("head")];
		HeadBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	// 라인 트레이싱
	for(auto& HitLocation : HitLocations)
	{
		FHitResult ConfirmHitResult;
		const FVector TraceEnd = TraceStart + (HitLocation - TraceStart) * 1.25f;
		
		if(World)
		{
			World->LineTraceSingleByChannel(ConfirmHitResult, TraceStart, TraceEnd, ECC_HitBox);
			AGP2Character* HitCharacter = Cast<AGP2Character>(ConfirmHitResult.GetActor());
			if(HitCharacter)
			{
				if(ConfirmHitResult.Component.IsValid())
				{
					UBoxComponent* Box = Cast<UBoxComponent>(ConfirmHitResult.Component);
					if(Box)
					{
						DrawDebugBox(GetWorld(), Box->GetComponentLocation(), Box->GetScaledBoxExtent(), FQuat(Box->GetComponentRotation()), FColor::Blue, false, 8.f);
					}
				}
				if(ShotgunResult.BodyShots.Contains(HitCharacter))
				{
					ShotgunResult.BodyShots[HitCharacter]++;
				}
				else
				{
					ShotgunResult.BodyShots.Emplace(HitCharacter, 1);
				}
			}
		}
	}
	// Hit 실패, Box들 Reset
	for(auto& Frame : CurrentFrames)
	{
		ResetHitBoxes(Frame.Character, Frame);
		EnableCharacterMeshCollision(Frame.Character, ECollisionEnabled::QueryAndPhysics);
	}
	
	return ShotgunResult;
}

void UGPLagCompensationComponent::ServerScoreRequest_Implementation(AGP2Character* HitCharacter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize& HitLocation, float HitTime)
{
	// Server Side Rewind 하여 Hit 여부 확인
	FServerSideRewindResult ConfirmHit = ServerSideRewind(HitCharacter, TraceStart, HitLocation, HitTime);
	// Hit 성공 했을 경우 Damage 적용
	if (GP2Character && HitCharacter && GP2Character->GetEquippedWeapon() && ConfirmHit.bHitConfirmed)
	{
		const float Damage = ConfirmHit.bHeadShot ? GP2Character->GetEquippedWeapon()->GetHeadShotDamage() : GP2Character->GetEquippedWeapon()->GetDamage();
		//ApplyDamage
		UGameplayStatics::ApplyDamage(HitCharacter, Damage, GP2Character->Controller, GP2Character->GetEquippedWeapon(), UDamageType::StaticClass());
	}
}

void UGPLagCompensationComponent::ProjectileServerScoreRequest_Implementation(AGP2Character* HitCharacter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize100& InitialVelocity, float HitTime)
{
	// Server Side Rewind 하여 Hit 여부 확인
	FServerSideRewindResult ConfirmHit = ProjectileServerSideRewind(HitCharacter, TraceStart, InitialVelocity, HitTime);

	if (GP2Character && HitCharacter && ConfirmHit.bHitConfirmed && GP2Character->GetEquippedWeapon())
	{
		const float Damage = ConfirmHit.bHeadShot ? GP2Character->GetEquippedWeapon()->GetHeadShotDamage() : GP2Character->GetEquippedWeapon()->GetDamage();
		
		UGameplayStatics::ApplyDamage(HitCharacter, Damage, GP2Character->Controller, GP2Character->GetEquippedWeapon(), UDamageType::StaticClass());
	}
}

void UGPLagCompensationComponent::ShotgunServerScoreRequest_Implementation(const TArray<AGP2Character*>& HitCharacters, const FVector_NetQuantize& TraceStart, const TArray<FVector_NetQuantize>& HitLocations, float HitTime)
{
	// Server Side Rewind 하여 Hit 여부 확인
	FShotgunServerSideRewindResult ConfirmHit = ShotgunServerSideRewind(HitCharacters, TraceStart, HitLocations, HitTime);
	// ShotGun Damage 계산 후 ApplayDamage
	for (auto& HitCharacter : HitCharacters)
	{
		if(HitCharacter == nullptr || HitCharacter->GetEquippedWeapon() == nullptr || GP2Character == nullptr) continue;
		float TotalDamage = 0.f;
		if(ConfirmHit.HeadShots.Contains(HitCharacter))
		{
			float HeadShotDamage = ConfirmHit.HeadShots[HitCharacter] * HitCharacter->GetEquippedWeapon()->GetHeadShotDamage();
			TotalDamage += HeadShotDamage;
		}
		if(ConfirmHit.BodyShots.Contains(HitCharacter))
		{
			float BodyShotDamage = ConfirmHit.BodyShots[HitCharacter] * HitCharacter->GetEquippedWeapon()->GetDamage();
			TotalDamage += BodyShotDamage;
		}
		UGameplayStatics::ApplyDamage(HitCharacter, TotalDamage, GP2Character->Controller, HitCharacter->GetEquippedWeapon(), UDamageType::StaticClass());
	}
}

// Server
void UGPLagCompensationComponent::SaveFramePackage(FFramePackage& FramePackage)
{
	GP2Character = GP2Character == nullptr ? Cast<AGP2Character>(GetOwner()) : GP2Character;
	if(GP2Character)
	{
		// Time 저장
		FramePackage.Time = GetWorld()->GetTimeSeconds(); // Server 이기에 그대로 시간 저장
		FramePackage.Character = GP2Character;
		// 캐릭터의 HitCollisionBoxes 들을 모두 루프
		for(auto& BoxPair : GP2Character->HitCollisionBoxes)
		{
			// 각 HitBox 의 정보들 FBoxInformation 구조체에 저장
			FBoxInformation BoxInformation;
			BoxInformation.Location = BoxPair.Value->GetComponentLocation();
			BoxInformation.Rotation = BoxPair.Value->GetComponentRotation();
			BoxInformation.BoxExtent = BoxPair.Value->GetScaledBoxExtent();
			// FFramePackage 의 TMap 에 Box들 정보 추가
			FramePackage.HitBoxInfo.Add(BoxPair.Key, BoxInformation);
		}
	}
}

FFramePackage UGPLagCompensationComponent::InterpBetweenFrames(const FFramePackage& OlderFrame,
	const FFramePackage& YoungerFrame, float HitTime)
{
	const float Distance = YoungerFrame.Time - OlderFrame.Time;
	const float InterpFraction = FMath::Clamp((HitTime - OlderFrame.Time) / Distance, 0.f, 1.f);

	FFramePackage InterpFramePackage;
	InterpFramePackage.Time = HitTime;
	for(auto& YoungerPair : YoungerFrame.HitBoxInfo)
	{
		const FName& BoxInfoName = YoungerPair.Key;

		const FBoxInformation& OlderBox = OlderFrame.HitBoxInfo[BoxInfoName];
		const FBoxInformation& YoungerBox = YoungerFrame.HitBoxInfo[BoxInfoName];

		FBoxInformation InterpBoxInfo;

		InterpBoxInfo.Location = FMath::VInterpTo(OlderBox.Location, YoungerBox.Location, 1.f, InterpFraction);
		InterpBoxInfo.Rotation = FMath::RInterpTo(OlderBox.Rotation, YoungerBox.Rotation, 1.f, InterpFraction);
		InterpBoxInfo.BoxExtent = YoungerBox.BoxExtent;

		InterpFramePackage.HitBoxInfo.Add(BoxInfoName, InterpBoxInfo);
	}
	
	return InterpFramePackage;
}

void UGPLagCompensationComponent::CacheBoxPositions(AGP2Character* HitCharacter, FFramePackage& OutFramePackage)
{
	if(HitCharacter == nullptr) return;
	for(auto& HitBoxPair : HitCharacter->HitCollisionBoxes)
	{
		if(HitBoxPair.Value != nullptr)
		{
			FBoxInformation BoxInfo;
			BoxInfo.Location = HitBoxPair.Value->GetComponentLocation();
			BoxInfo.Rotation = HitBoxPair.Value->GetComponentRotation();
			BoxInfo.BoxExtent = HitBoxPair.Value->GetScaledBoxExtent();
			OutFramePackage.HitBoxInfo.Add(HitBoxPair.Key, BoxInfo);
		}
	}
}

void UGPLagCompensationComponent::MoveBoxes(AGP2Character* HitCharacter, const FFramePackage& Package)
{
	if(HitCharacter == nullptr) return;
	for(auto& HitBoxPair : HitCharacter->HitCollisionBoxes)
	{
		if(HitBoxPair.Value != nullptr)
		{
			HitBoxPair.Value->SetWorldLocation(Package.HitBoxInfo[HitBoxPair.Key].Location);
			HitBoxPair.Value->SetWorldRotation(Package.HitBoxInfo[HitBoxPair.Key].Rotation);
			HitBoxPair.Value->SetBoxExtent(Package.HitBoxInfo[HitBoxPair.Key].BoxExtent);
		}
	}
}

void UGPLagCompensationComponent::ResetHitBoxes(AGP2Character* HitCharacter, const FFramePackage& Package)
{
	if(HitCharacter == nullptr) return;
	for(auto& HitBoxPair : HitCharacter->HitCollisionBoxes)
	{
		if(HitBoxPair.Value != nullptr)
		{
			HitBoxPair.Value->SetWorldLocation(Package.HitBoxInfo[HitBoxPair.Key].Location);
			HitBoxPair.Value->SetWorldRotation(Package.HitBoxInfo[HitBoxPair.Key].Rotation);
			HitBoxPair.Value->SetBoxExtent(Package.HitBoxInfo[HitBoxPair.Key].BoxExtent);
			HitBoxPair.Value->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
}

void UGPLagCompensationComponent::EnableCharacterMeshCollision(AGP2Character* HitCharacter,
	ECollisionEnabled::Type CollisionEnabled)
{
	if(HitCharacter && HitCharacter->GetMesh())
	{
		HitCharacter->GetMesh()->SetCollisionEnabled(CollisionEnabled);
	}
}

FFramePackage UGPLagCompensationComponent::GetFrameToCheck(AGP2Character* HitCharacter, float HitTime)
{
	
	//조건 체크 후 return
	if(HitCharacter == nullptr || HitCharacter->GetLagCompensationComponent() == nullptr || HitCharacter->GetLagCompensationComponent()->FrameHistory.GetHead() == nullptr
		|| HitCharacter->GetLagCompensationComponent()->FrameHistory.GetTail() == nullptr)
	{
		return FFramePackage();
	}
	
	// Frame package, Hit 여부를 판결하기 위해 저장
	FFramePackage FrameToCheck;
	bool bShouldInterplate = true;
	
	// 내 머신의 캐릭터의 History 가 아닌 Hit 된 캐릭터의 FrameHistory
	const TDoubleLinkedList<FFramePackage>& History = HitCharacter->GetLagCompensationComponent()->FrameHistory;
	// 가장 오래전 저장된 프레임의 시간
	const float OldestHistoryTime = History.GetTail()->GetValue().Time;
	// 가장 최근 저장된 프레임의 시간
	const float NewestHistoryTime = History.GetHead()->GetValue().Time;
	// HitTime 이 가장 오래전 저장된 프레임의 시간보다 이전이라 범위 바깥
	if(OldestHistoryTime > HitTime)
	{
		return FFramePackage();
	}
	if(OldestHistoryTime == HitTime)
	{
		FrameToCheck = History.GetTail()->GetValue();
		bShouldInterplate = false;
	}
	if(NewestHistoryTime <= HitTime)
	{
		FrameToCheck = History.GetHead()->GetValue();
		bShouldInterplate = false;
	}
	// 위에서 범위 바깥의 경우의 수들을 처리
	// HitTime이 History 중간의 어느 시간 대에 존재

	// Older와 Younger 포인터 모두 Head 를 가리키게 설정
	TDoubleLinkedList<FFramePackage>::TDoubleLinkedListNode* Younger = History.GetHead();
	TDoubleLinkedList<FFramePackage>::TDoubleLinkedListNode* Older = Younger;
	// Older 시간이 HitTime 보다 큰 동안에 Older와 Younger 를 계속해서 줄여가며 반복한다.
	while (Older->GetValue().Time > HitTime)
	{
		if(Older->GetNextNode() == nullptr) break;
		
		// OlderTime < HitTime < YoungerTime 일 때까지 반복
		Older = Older->GetNextNode();
		if(Older->GetValue().Time > HitTime)
		{
			Younger = Older;
		}
	}
	// HitTime 이 저장된 프레임의 시간과 정확히 일치한다면 해당 프레임의 정보를 반환
	if(Older->GetValue().Time == HitTime)
	{
		FrameToCheck = Older->GetValue();
		bShouldInterplate = false;
	}
	// Older와 Younger 사이의 시간을 보간하여 HitTime 결정 하여 해당 프레임 정보 반환
	if(bShouldInterplate)
	{
		// Interplate between Younger and Older
		FrameToCheck = InterpBetweenFrames(Older->GetValue(), Younger->GetValue(), HitTime);
	}
	FrameToCheck.Character = HitCharacter;
	return FrameToCheck;
}

FServerSideRewindResult UGPLagCompensationComponent::ServerSideRewind(AGP2Character* HitCharacter,
	const FVector_NetQuantize& TraceStart, const FVector_NetQuantize& HitLocation, float HitTime)
{
	FFramePackage FrameToCheck = GetFrameToCheck(HitCharacter, HitTime);
	return ConfirmHit(FrameToCheck, HitCharacter, TraceStart, HitLocation);
}

FServerSideRewindResult UGPLagCompensationComponent::ProjectileServerSideRewind(AGP2Character* HitCharacter,
	const FVector_NetQuantize& TraceStart, const FVector_NetQuantize100& InitialVelocity, float HitTime)
{
	FFramePackage FrameToCheck = GetFrameToCheck(HitCharacter, HitTime);
	return ProjectileConfirmHit(FrameToCheck, HitCharacter, TraceStart, InitialVelocity, HitTime);
}

FShotgunServerSideRewindResult UGPLagCompensationComponent::ShotgunServerSideRewind(
	const TArray<AGP2Character*>& HitCharacters, const FVector_NetQuantize& TraceStart,
	const TArray<FVector_NetQuantize>& HitLocations, float HitTime)
{
	TArray<FFramePackage> FramesToCheck;
	for(AGP2Character* HitCharacter : HitCharacters)
	{
		FramesToCheck.Add(GetFrameToCheck(HitCharacter, HitTime));
	}

	return ShotgunConfirmHit(FramesToCheck, TraceStart, HitLocations);
}

void UGPLagCompensationComponent::ShowFramePackage(const FFramePackage& FramePackage, const FColor& Color)
{
	for(auto& BoxInfo : FramePackage.HitBoxInfo)
	{
		DrawDebugBox(GetWorld(), BoxInfo.Value.Location, BoxInfo.Value.BoxExtent, FQuat(BoxInfo.Value.Rotation), Color, false, 4.f);
	}
}

void UGPLagCompensationComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	SaveFramePackage();
}

void UGPLagCompensationComponent::SaveFramePackage()
{
	if(GP2Character == nullptr || !GP2Character->HasAuthority())
		return;
	// 서버에서만 실행
	if(FrameHistory.Num() <= 1)
	{
		// 현재 프레임을 저장
		FFramePackage ThisFrame;
		SaveFramePackage(ThisFrame);
		FrameHistory.AddHead(ThisFrame);
	}
	else // 시간을 체크
	{
		// newest ~ oldest Time
		float HistoryLength = FrameHistory.GetHead()->GetValue().Time - FrameHistory.GetTail()->GetValue().Time;
		// MaxRecordTime 보다 HistoryLength 가 크면 Tail 제거
		while (HistoryLength > MaxRecordTime)
		{
			FrameHistory.RemoveNode(FrameHistory.GetTail());
			HistoryLength = FrameHistory.GetHead()->GetValue().Time - FrameHistory.GetTail()->GetValue().Time;
		}
		// 현재 프레임을 저장
		FFramePackage ThisFrame;
		SaveFramePackage(ThisFrame);
		FrameHistory.AddHead(ThisFrame);

		//ShowFramePackage(ThisFrame, FColor::Red);
	}
}



