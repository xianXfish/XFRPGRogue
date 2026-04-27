#include "XFRPGPlayerState.h"

#include "AbilitySystemComponent.h"
#include "Net/UnrealNetwork.h"

#include "XFRPGAbilitySystemComponent.h"
#include "XFRPGCharacterArrtibuteSet.h"
#include "XFRPGCharacterBase.h"
#include "XFRPGGameplayAbility.h"
#include "XFRPGHealthComponent.h"

#include "System/XFRPGLevelComponent.h"

#include "XFRPGRogueSaveGame.h"

AXFRPGPlayerState::AXFRPGPlayerState(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AbilitySystemComponent = ObjectInitializer.CreateDefaultSubobject<UXFRPGAbilitySystemComponent>(this, TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	CharacterSet = CreateDefaultSubobject<UXFRPGCharacterArrtibuteSet>(TEXT("CharacterSet"));

	LevelComponent = CreateDefaultSubobject<UXFRPGLevelComponent>(TEXT("LevelComponent"));
}

void AXFRPGPlayerState::BeginPlay()
{
	Super::BeginPlay();
}

UAbilitySystemComponent* AXFRPGPlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

UXFRPGAbilitySystemComponent* AXFRPGPlayerState::GetXFRPGAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

const UXFRPGCharacterArrtibuteSet* AXFRPGPlayerState::GetXFRPGCharacterAttributeSet() const
{
	return CharacterSet;
}

int32 AXFRPGPlayerState::GetShootProjectileCount() const
{
	if (AbilitySystemComponent)
	{
		if (const UXFRPGCharacterArrtibuteSet* Set = AbilitySystemComponent->GetSet<UXFRPGCharacterArrtibuteSet>())
		{
			const int32 Value = FMath::RoundToInt(Set->GetShootProjectileCount());
			return FMath::Max(1, Value);
		}
	}
	return FMath::Max(1, ShootProjectileCount);
}

void AXFRPGPlayerState::InitializeAbilitySystem(AXFRPGCharacterBase* InPawn)
{
	if (!AbilitySystemComponent || !InPawn)
	{
		return;
	}

	if (bAbilityActorInfoInitialized && AbilitySystemComponent->GetAvatarActor() == InPawn)
	{
		return;
	}

	AbilitySystemComponent->InitAbilityActorInfo(this, InPawn);
	bAbilityActorInfoInitialized = true;

	if (LevelComponent)
	{
		LevelComponent->InitializeWithASC(AbilitySystemComponent);
	}

	if (UXFRPGHealthComponent* HealthComp = InPawn->GetXFRPGHealthComponent())
	{
		HealthComp->InitializeWithAbilitySystem(AbilitySystemComponent);
	}

	//绑定能力回调监听cd
	BindAbilityCallbacks(InPawn);
	GrantStartupAbilities(InPawn);
}

void AXFRPGPlayerState::ApplyMetaToASC(const FMyPlayerSaveData& Meta)
{
	if (!AbilitySystemComponent || !CharacterSet)
	{
		return;
	}
}

//授予初始能力函数
void AXFRPGPlayerState::GrantStartupAbilities(AXFRPGCharacterBase* InPawn)
{
	if (bStartupAbilitiesGranted || !AbilitySystemComponent || !InPawn || GetLocalRole() != ROLE_Authority)
	{
		return;
	}

	for (const auto& Pair : InPawn->GetStartupAbilities())
	{
		if (!Pair.Value)
		{
			continue;
		}

		UXFRPGGameplayAbility* AbilityCDO = Pair.Value->GetDefaultObject<UXFRPGGameplayAbility>();
		if (!AbilityCDO)
		{
			continue;
		}

		FGameplayAbilitySpec AbilitySpec(AbilityCDO, 1);
		AbilitySpec.SourceObject = InPawn;
		AbilitySpec.DynamicAbilityTags.AddTag(Pair.Key);
		const FGameplayAbilitySpecHandle Handle = AbilitySystemComponent->GiveAbility(AbilitySpec);
		if (AbilityCDO->bActivateOnGranted)
		{
			AbilitySystemComponent->TryActivateAbility(Handle);
		}
	}

	if (TSubclassOf<UXFRPGGameplayAbility> DeathAbilityClass = InPawn->GetDeathAbilityClass())
	{
		if (UXFRPGGameplayAbility* DeathAbilityCDO = DeathAbilityClass->GetDefaultObject<UXFRPGGameplayAbility>())
		{
			FGameplayAbilitySpec DeathSpec(DeathAbilityCDO, 1);
			DeathSpec.SourceObject = InPawn;
			AbilitySystemComponent->GiveAbility(DeathSpec);
		}
	}

	bStartupAbilitiesGranted = true;
}

void AXFRPGPlayerState::BindAbilityCallbacks(AXFRPGCharacterBase* InPawn)
{
	if (!AbilitySystemComponent || !InPawn)
	{
		return;
	}

	if (bAbilityCallbacksBound)
	{
		return;
	}

	if (GetLocalRole() == ROLE_Authority)
	{
		AbilitySystemComponent->AbilityCommittedCallbacks.AddUObject(this, &ThisClass::HandleAbilityCommitted);
		bAbilityCallbacksBound = true;
	}
}

void AXFRPGPlayerState::HandleAbilityCommitted(UGameplayAbility* InGameplayAbility)
{
	if (!InGameplayAbility)
	{
		return;
	}

	AXFRPGCharacterBase* Pawn = Cast<AXFRPGCharacterBase>(GetPawn());
	if (!Pawn)
	{
		return;
	}

	const float CoolDownTime = InGameplayAbility->GetCooldownTimeRemaining();
	const FGameplayTagContainer AbilityTags = InGameplayAbility->AbilityTags;
	//客户端调用，刷新服务器UI
	Pawn->ClientRPCFunction(AbilityTags, CoolDownTime);
}

void AXFRPGPlayerState::AddExperience(float DeltaXP)
{
	if (!HasAuthority())
	{
		return;
	}

	if (DeltaXP <= 0.0f)
	{
		return;
	}

	CurrentXP += DeltaXP;

	float NeedXP = FMath::Max(1.0f, XPToNextLevel * FMath::Pow(LevelXPGrowth, FMath::Max(0, CurrentLevel - 1)));
	while (CurrentXP >= NeedXP)
	{
		CurrentXP -= NeedXP;
		++CurrentLevel;
		OnLevelUp(CurrentLevel);
		GrantLevelUpAbilities(CurrentLevel);
		NeedXP = FMath::Max(1.0f, XPToNextLevel * FMath::Pow(LevelXPGrowth, FMath::Max(0, CurrentLevel - 1)));
	}

	OnRep_Experience();
}

// 为玩家添加等级升级的能力
void AXFRPGPlayerState::GrantLevelUpAbilities(int32 NewLevel)
{
	if (!HasAuthority() || !AbilitySystemComponent)
	{
		return;
	}

	for (const TSubclassOf<UXFRPGGameplayAbility>& AbilityClass : LevelUpAbilities)
	{
		if (!AbilityClass)
		{
			continue;
		}
		UXFRPGGameplayAbility* AbilityCDO = AbilityClass->GetDefaultObject<UXFRPGGameplayAbility>();
		if (!AbilityCDO)
		{
			continue;
		}
		FGameplayAbilitySpec AbilitySpec(AbilityCDO, FMath::Max(1, NewLevel));
		AbilitySpec.SourceObject = GetPawn();
		AbilitySystemComponent->GiveAbility(AbilitySpec);
	}
}

void AXFRPGPlayerState::OnRep_Experience()
{
	OnExperienceChanged.Broadcast(CurrentXP, CurrentLevel);
}

void AXFRPGPlayerState::AddRunKillCount(int32 Delta)
{
	if (!HasAuthority())
	{
		return;
	}

	if (Delta <= 0)
	{
		return;
	}

	RunKillCount += Delta;
}

void AXFRPGPlayerState::AddShootProjectileCount(int32 Delta)
{
	if (!HasAuthority())
	{
		return;
	}

	if (AbilitySystemComponent)
	{
		if (const UXFRPGCharacterArrtibuteSet* Set = AbilitySystemComponent->GetSet<UXFRPGCharacterArrtibuteSet>())
		{
			const float OldValue = Set->GetShootProjectileCount();
			const float NewValue = static_cast<float>(FMath::Max(1, FMath::RoundToInt(OldValue) + Delta));
			AbilitySystemComponent->SetNumericAttributeBase(UXFRPGCharacterArrtibuteSet::GetShootProjectileCountAttribute(), NewValue);
			ShootProjectileCount = FMath::RoundToInt(NewValue);
			return;
		}
	}

	ShootProjectileCount = FMath::Max(1, ShootProjectileCount + Delta);
}

void AXFRPGPlayerState::AddShootPierceBonus(int32 Delta)
{
	if (!HasAuthority())
	{
		return;
	}
	ShootPierceBonus = FMath::Max(0, ShootPierceBonus + Delta);
}

void AXFRPGPlayerState::AddShootDamageMultiplier(float Delta)
{
	if (!HasAuthority())
	{
		return;
	}
	ShootDamageMultiplier = FMath::Max(0.0f, ShootDamageMultiplier + Delta);
}

int32 AXFRPGPlayerState::GetUpgradeLevel(FName UpgradeId) const
{
	if (const int32* Found = UpgradeLevels.Find(UpgradeId))
	{
		return *Found;
	}
	return 0;
}

void AXFRPGPlayerState::AddUpgradeLevel(FName UpgradeId, int32 Delta)
{
	if (!HasAuthority() || UpgradeId.IsNone())
	{
		return;
	}

	int32& Level = UpgradeLevels.FindOrAdd(UpgradeId);
	Level = FMath::Max(0, Level + Delta);
}

void AXFRPGPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AXFRPGPlayerState, CurrentXP);
	DOREPLIFETIME(AXFRPGPlayerState, CurrentLevel);
	DOREPLIFETIME(AXFRPGPlayerState, RunKillCount);
}
