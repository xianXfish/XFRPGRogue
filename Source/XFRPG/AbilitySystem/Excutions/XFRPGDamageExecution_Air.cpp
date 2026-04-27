#include "XFRPGDamageExecution_Air.h"
#include "XFRPGCharacterArrtibuteSet.h"
#include "AbilitySystemBlueprintLibrary.h"


/**
 * @brief FDamageAirStatics结构体用于定义和初始化空中伤害相关的游戏属性捕获定义
 * 
 * 该结构体封装了伤害的基础属性定义，主要用于游戏中的伤害计算系统。
 * 通过静态函数DamageAirStatics()提供全局访问点。
 */
struct FDamageAirStatics
{
	/** 空中基础伤害属性的捕获定义 */
	FGameplayEffectAttributeCaptureDefinition BaseDamageAirDef;

	/**
	 * @brief 构造函数，初始化基础伤害属性定义
	 * 
	 * 使用UXFRPGCharacterArrtibuteSet的伤害属性、来源源数据和snapshot标志来初始化BaseDamageAirDef
	 */
	FDamageAirStatics()
	{
		BaseDamageAirDef = FGameplayEffectAttributeCaptureDefinition(UXFRPGCharacterArrtibuteSet::GetDamageAttribute(), EGameplayEffectAttributeCaptureSource::Source, true);
	}
};

/**
 * @brief 获取FDamageAirStatics静态实例的函数
 * 
 * @return FDamageAirStatics& 返回FDamageAirStatics的静态实例引用
 * 
 * 该函数使用局部静态变量确保FDamageAirStatics实例的唯一性，
 * 并提供全局访问点用于获取空中伤害相关的属性定义
 */
static FDamageAirStatics& DamageAirStatics()
{
	static FDamageAirStatics Statics;
	return Statics;
}

/**
 * @brief UXFRPGDamageExecution_Air类的构造函数
 * 
 * 初始化伤害执行类，将空中基础伤害属性定义添加到相关属性捕获列表中，
 * 以便在伤害计算时能够捕获和使用该属性
 */
UXFRPGDamageExecution_Air::UXFRPGDamageExecution_Air()
{
	RelevantAttributesToCapture.Add(DamageAirStatics().BaseDamageAirDef);
}

/**
 * @brief 执行空中属性伤害的自定义GameplayEffect逻辑
 *
 * 该函数在服务器上执行，用于计算并应用空中属性的伤害值。它会获取攻击方和防御方的能力系统组件，
 * 并从其属性集中提取攻击力和防御力，结合基础空中伤害值计算最终伤害。
 *
 * @param ExecutionParams 包含执行所需的各种参数，如源和目标AbilitySystemComponent等
 * @param OutExecutionOutput 输出结果，包含将要应用到目标身上的修改器数据
 */
void UXFRPGDamageExecution_Air::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
	FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{

#if WITH_SERVER_CODE
	// 获取当前GameplayEffect的Spec以及上下文信息
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();

	const FGameplayEffectContextHandle& EffectContextHandle = Spec.GetEffectContext();

	AActor* EffectCauser = EffectContextHandle.GetEffectCauser();

	// 获取目标和源的AbilitySystemComponent
	UAbilitySystemComponent* EffectASC = ExecutionParams.GetTargetAbilitySystemComponent();
	UAbilitySystemComponent* OriginalASC = ExecutionParams.GetSourceAbilitySystemComponent();

	// 从目标AbilitySystemComponent中获取防御值
	float Defense = 0.f;
	if (const UXFRPGCharacterArrtibuteSet* EffectArr =Cast<UXFRPGCharacterArrtibuteSet>(EffectASC->GetAttributeSet(UXFRPGCharacterArrtibuteSet::StaticClass())))
	{
		Defense = EffectArr->GetDefense();
	}

	// 从源AbilitySystemComponent中获取攻击值
	float Attack = 0.0f;
	if (const UXFRPGCharacterArrtibuteSet* Originalrr =Cast<UXFRPGCharacterArrtibuteSet>(OriginalASC->GetAttributeSet(UXFRPGCharacterArrtibuteSet::StaticClass())))
	{
		Attack = Originalrr->GetAttack();
	}

	// 获取源和目标的标签容器，用于后续的属性计算评估参数
	const FGameplayTagContainer* SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	const FGameplayTagContainer* TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	// 创建评估参数
	FAggregatorEvaluateParameters EvaluateParameters;
	EvaluateParameters.SourceTags = SourceTags;
	EvaluateParameters.TargetTags = TargetTags;

	// 计算基础空中伤害值
	float BaseAirDamage = 0.0f;
	//尝试获取基础伤害值
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageAirStatics().BaseDamageAirDef, EvaluateParameters, BaseAirDamage);

	// 计算最终造成的空中伤害：基础伤害 + 攻击力 - 防御力，且不小于0
	const float BaseAirDamageDone = FMath::Max(0.0f, BaseAirDamage + Attack - Defense);

	// 如果基础伤害大于0，则添加一个加法修饰符，表示对目标造成伤害
	if (BaseAirDamage > 0.0f)
	{
		OutExecutionOutput.AddOutputModifier(FGameplayModifierEvaluatedData(UXFRPGCharacterArrtibuteSet::GetDamageAttribute(),
			EGameplayModOp::Additive, BaseAirDamageDone));
	}

#endif // #if WITH_SERVER_CODE
}
