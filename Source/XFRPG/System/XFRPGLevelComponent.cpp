#include "XFRPGLevelComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Net/UnrealNetwork.h"

#include "XFRPGCharacterArrtibuteSet.h"
#include "XFRPGPlayerState.h"

UXFRPGLevelComponent::UXFRPGLevelComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
}

void UXFRPGLevelComponent::InitializeWithASC(UAbilitySystemComponent* InASC)
{
	if (ASC == InASC)
	{
		return;
	}

	ASC = InASC;
	if (!ASC)
	{
		return;
	}

	const UXFRPGCharacterArrtibuteSet* Set = ASC->GetSet<UXFRPGCharacterArrtibuteSet>();
	if (!Set)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[LevelUp] InitWithASC Owner=%s Authority=%d Exp=%.2f MaxExp=%.2f Level=%.2f"),
		*GetNameSafe(GetOwner()), (GetOwner() && GetOwner()->HasAuthority()) ? 1 : 0, Set->GetExp(), Set->GetMaxExp(), Set->GetLevel());

	if (GetOwner() && GetOwner()->HasAuthority())
	{
		if (Set->GetLevel() < 1.0f)
		{
			ASC->SetNumericAttributeBase(UXFRPGCharacterArrtibuteSet::GetLevelAttribute(), 1.0f);
		}
		if (Set->GetMaxExp() <= 0.0f)
		{
			ASC->SetNumericAttributeBase(UXFRPGCharacterArrtibuteSet::GetMaxExpAttribute(), FMath::Max(1.0f, XPToNextLevelBase));
		}
	}

	CurrentLevel = FMath::Max(1, FMath::RoundToInt(Set->GetLevel()));
	CurrentXPProgress = FMath::Max(0.0f, Set->GetExp());
	TotalXPSeen = CurrentXPProgress;
	RecalculatePendingLevelUps();
	// 监听经验变化
	ASC->GetGameplayAttributeValueChangeDelegate(UXFRPGCharacterArrtibuteSet::GetExpAttribute()).AddUObject(
		this, &ThisClass::HandleExperienceChanged);

	UE_LOG(LogTemp, Log, TEXT("[LevelUp] InitWithASC AfterRecalc Owner=%s Pending=%d XP=%.2f/%.2f CurLevel=%d bUIOpen=%d"),
		*GetNameSafe(GetOwner()), PendingLevelUps, GetXPProgress(), GetXPToNext(), CurrentLevel, bLevelUpUIOpen ? 1 : 0);

	if (GetOwner() && GetOwner()->HasAuthority())
	{
		TryOpenLevelUpUI();
	}
}

float UXFRPGLevelComponent::GetXPProgress() const
{
	if (ASC)
	{
		if (const UXFRPGCharacterArrtibuteSet* Set = ASC->GetSet<UXFRPGCharacterArrtibuteSet>())
		{
			return Set->GetExp();
		}
	}
	return CurrentXPProgress;
}

float UXFRPGLevelComponent::GetXPToNext() const
{
	if (ASC)
	{
		if (const UXFRPGCharacterArrtibuteSet* Set = ASC->GetSet<UXFRPGCharacterArrtibuteSet>())
		{
			return FMath::Max(1.0f, Set->GetMaxExp());
		}
	}
	return FMath::Max(1.0f, XPToNextLevelBase * FMath::Pow(LevelXPGrowth, FMath::Max(0, CurrentLevel - 1)));
}

void UXFRPGLevelComponent::HandleExperienceChanged(const FOnAttributeChangeData& Data)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	const float NewValue = Data.NewValue;
	// 计算经验值变化
	const float Delta = NewValue - TotalXPSeen;
	TotalXPSeen = NewValue;

	UE_LOG(LogTemp, Log, TEXT("[LevelUp] ExpChanged Owner=%s New=%.2f Delta=%.2f MaxExp=%.2f PendingBefore=%d bUIOpen=%d"),
		*GetNameSafe(GetOwner()), NewValue, Delta, GetXPToNext(), PendingLevelUps, bLevelUpUIOpen ? 1 : 0);

	//经验值没有变化
	if (Delta <= 0.0f)
	{
		return;
	}

	CurrentXPProgress = FMath::Max(0.0f, NewValue);
	RecalculatePendingLevelUps();
	UE_LOG(LogTemp, Log, TEXT("[LevelUp] AfterRecalc Owner=%s XP=%.2f/%.2f Pending=%d"),
		*GetNameSafe(GetOwner()), GetXPProgress(), GetXPToNext(), PendingLevelUps);

	TryOpenLevelUpUI();
}

void UXFRPGLevelComponent::RecalculatePendingLevelUps()
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !ASC)
	{
		return;
	}

	const UXFRPGCharacterArrtibuteSet* Set = ASC->GetSet<UXFRPGCharacterArrtibuteSet>();
	if (!Set)
	{
		return;
	}

	float TempExp = FMath::Max(0.0f, Set->GetExp());
	float TempMaxExp = FMath::Max(1.0f, Set->GetMaxExp());
	int32 Count = 0;

	while (TempExp >= TempMaxExp && Count < 128)
	{
		TempExp -= TempMaxExp;
		TempMaxExp = FMath::Max(1.0f, TempMaxExp * LevelXPGrowth);
		++Count;
	}

	PendingLevelUps = Count;
	CurrentXPProgress = FMath::Max(0.0f, Set->GetExp());
	CurrentLevel = FMath::Max(1, FMath::RoundToInt(Set->GetLevel()));

	UE_LOG(LogTemp, Log, TEXT("[LevelUp] Recalc Owner=%s XP=%.2f MaxExp=%.2f Level=%.2f Pending=%d"),
		*GetNameSafe(GetOwner()), Set->GetExp(), Set->GetMaxExp(), Set->GetLevel(), PendingLevelUps);
}

void UXFRPGLevelComponent::TryOpenLevelUpUI()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	if (PendingLevelUps <= 0 || bLevelUpUIOpen)
	{
		UE_LOG(LogTemp, Log, TEXT("[LevelUp] TryOpen Skip Owner=%s Pending=%d bUIOpen=%d"),
			*GetNameSafe(GetOwner()), PendingLevelUps, bLevelUpUIOpen ? 1 : 0);
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[LevelUp] TryOpen Start Owner=%s Pending=%d UpgradePool=%d"),
		*GetNameSafe(GetOwner()), PendingLevelUps, UpgradePool.Num());

	TArray<TObjectPtr<UXFRPGUpgradeDataAsset>> Choices;
	GenerateUpgradeChoices(Choices);
	if (Choices.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[LevelUp] TryOpen NoChoices Owner=%s CandidatesFromPool=%d"),
			*GetNameSafe(GetOwner()), UpgradePool.Num());
		return;
	}

	PendingChoices = Choices;
	bLevelUpUIOpen = true;

	TArray<FXFRPGUpgradeChoiceViewData> ViewData;
	ViewData.Reserve(Choices.Num());

	AXFRPGPlayerState* PS = Cast<AXFRPGPlayerState>(GetOwner());
	// 生成升级选项视图数据
	for (UXFRPGUpgradeDataAsset* DA : Choices)
	{
		FXFRPGUpgradeChoiceViewData V;
		V.UpgradeId = DA ? DA->UpgradeId : NAME_None;
		V.Name = DA ? DA->Name : FText::GetEmpty();
		V.Desc = DA ? DA->Desc : FText::GetEmpty();
		V.MaxLevel = DA ? DA->MaxLevel : 1;
		V.CurrentLevel = PS ? PS->GetUpgradeLevel(V.UpgradeId) : 0;
		ViewData.Add(V);
	}

	ClientOpenLevelUpUI(ViewData);
	UE_LOG(LogTemp, Log, TEXT("[LevelUp] TryOpen SentToClient Owner=%s Choices=%d"),
		*GetNameSafe(GetOwner()), ViewData.Num());
}

void UXFRPGLevelComponent::GenerateUpgradeChoices(TArray<TObjectPtr<UXFRPGUpgradeDataAsset>>& OutChoices) const
{
	
	const AXFRPGPlayerState* PS = Cast<AXFRPGPlayerState>(GetOwner());
	if (!PS)
	{
		return;
	}

	TArray<UXFRPGUpgradeDataAsset*> Candidates;
	// 筛选出可升级的选项
	for (UXFRPGUpgradeDataAsset* DA : UpgradePool)
	{
		if (!DA || DA->UpgradeId.IsNone())
		{
			continue;
		}

		const int32 Current = PS->GetUpgradeLevel(DA->UpgradeId);
		if (Current >= DA->MaxLevel)
		{
			continue;
		}
		//添加到候选池
		Candidates.Add(DA);
	}

	// 随机选择3个选项
	while (OutChoices.Num() < 3 && Candidates.Num() > 0)
	{
		const int32 PickIndex = FMath::RandRange(0, Candidates.Num() - 1);
		OutChoices.Add(Candidates[PickIndex]);
		Candidates.RemoveAtSwap(PickIndex);
	}

	UE_LOG(LogTemp, Log, TEXT("[LevelUp] GenerateChoices Owner=%s Candidates=%d Picked=%d"),
		*GetNameSafe(GetOwner()), Candidates.Num(), OutChoices.Num());
}

void UXFRPGLevelComponent::ClientOpenLevelUpUI_Implementation(const TArray<FXFRPGUpgradeChoiceViewData>& Choices)
{
	UE_LOG(LogTemp, Log, TEXT("[LevelUp] ClientOpenUI Owner=%s Choices=%d"),
		*GetNameSafe(GetOwner()), Choices.Num());
	if (AXFRPGPlayerState* PS = Cast<AXFRPGPlayerState>(GetOwner()))
	{
		//插入三个卡片选项和Level组件
		PS->K2_OpenLevelUpUI(Choices, this);
	}
}

void UXFRPGLevelComponent::ClientCloseLevelUpUI_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("[LevelUp] ClientCloseUI Owner=%s"), *GetNameSafe(GetOwner()));
	if (AXFRPGPlayerState* PS = Cast<AXFRPGPlayerState>(GetOwner()))
	{
		PS->K2_CloseLevelUpUI();
	}
}

void UXFRPGLevelComponent::RequestOpenLevelUpUI()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	TryOpenLevelUpUI();
}

void UXFRPGLevelComponent::ServerSelectUpgrade_Implementation(FName UpgradeId)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[LevelUp] ServerSelect Owner=%s UpgradeId=%s PendingChoices=%d PendingLevelUps=%d"),
		*GetNameSafe(GetOwner()), *UpgradeId.ToString(), PendingChoices.Num(), PendingLevelUps);

	UXFRPGUpgradeDataAsset* Selected = nullptr;
	for (UXFRPGUpgradeDataAsset* DA : PendingChoices)
	{
		if (DA && DA->UpgradeId == UpgradeId)
		{
			Selected = DA;
			break;
		}
	}

	if (!Selected)
	{
		return;
	}

	AXFRPGPlayerState* PS = Cast<AXFRPGPlayerState>(GetOwner());
	if (!PS)
	{
		return;
	}

	if (PS->GetUpgradeLevel(Selected->UpgradeId) >= Selected->MaxLevel)
	{
		return;
	}

	ApplyUpgrade(Selected);
	PS->AddUpgradeLevel(Selected->UpgradeId, 1);
	ConsumeOneLevelUp();

	PendingChoices.Reset();
	bLevelUpUIOpen = false;

	ClientCloseLevelUpUI();
	TryOpenLevelUpUI();
}

void UXFRPGLevelComponent::ConsumeOneLevelUp()
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !ASC)
	{
		return;
	}

	const UXFRPGCharacterArrtibuteSet* Set = ASC->GetSet<UXFRPGCharacterArrtibuteSet>();
	if (!Set)
	{
		return;
	}

	const float OldExp = FMath::Max(0.0f, Set->GetExp());
	const float OldMaxExp = FMath::Max(1.0f, Set->GetMaxExp());
	const float NewExp = FMath::Max(0.0f, OldExp - OldMaxExp);
	const float NewMaxExp = FMath::Max(1.0f, OldMaxExp * LevelXPGrowth);

	const int32 OldLevel = FMath::Max(1, FMath::RoundToInt(Set->GetLevel()));
	const int32 NewLevel = OldLevel + 1;

	UE_LOG(LogTemp, Log, TEXT("[LevelUp] Consume Start Owner=%s Level %d->%d Exp %.2f->%.2f MaxExp %.2f->%.2f"),
		*GetNameSafe(GetOwner()), OldLevel, NewLevel, OldExp, NewExp, OldMaxExp, NewMaxExp);

	ASC->SetNumericAttributeBase(UXFRPGCharacterArrtibuteSet::GetExpAttribute(), NewExp);
	ASC->SetNumericAttributeBase(UXFRPGCharacterArrtibuteSet::GetMaxExpAttribute(), NewMaxExp);
	ASC->SetNumericAttributeBase(UXFRPGCharacterArrtibuteSet::GetLevelAttribute(), static_cast<float>(NewLevel));

	CurrentXPProgress = NewExp;
	CurrentLevel = NewLevel;
	TotalXPSeen = NewExp;

	RecalculatePendingLevelUps();
	UE_LOG(LogTemp, Log, TEXT("[LevelUp] Consume End Owner=%s XP=%.2f/%.2f Pending=%d CurLevel=%d"),
		*GetNameSafe(GetOwner()), GetXPProgress(), GetXPToNext(), PendingLevelUps, CurrentLevel);
}

void UXFRPGLevelComponent::ApplyUpgrade(const UXFRPGUpgradeDataAsset* Upgrade)
{
	if (!Upgrade || !ASC)
	{
		return;
	}

	if (Upgrade->ApplyGE)
	{
		FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
		FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(Upgrade->ApplyGE, 1.0f, Context);
		if (SpecHandle.IsValid())
		{
			ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
		}
	}

	if (AXFRPGPlayerState* PS = Cast<AXFRPGPlayerState>(GetOwner()))
	{
		if (Upgrade->ProjectileCountDelta != 0)
		{
			PS->AddShootProjectileCount(Upgrade->ProjectileCountDelta);
		}
		if (Upgrade->PierceDelta != 0)
		{
			PS->AddShootPierceBonus(Upgrade->PierceDelta);
		}
		if (!FMath::IsNearlyZero(Upgrade->DamageMultiplierDelta))
		{
			PS->AddShootDamageMultiplier(Upgrade->DamageMultiplierDelta);
		}
	}
}

void UXFRPGLevelComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UXFRPGLevelComponent, CurrentLevel);
	DOREPLIFETIME(UXFRPGLevelComponent, CurrentXPProgress);
}
