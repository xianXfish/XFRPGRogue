#include "XFRPGDamageExecution.h"
#include "XFRPGCharacterArrtibuteSet.h"

//捕获属性结构体
struct FDamageStatics
{
    // 定义一个属性捕获描述，用来告诉GAS要捕获哪个属性
	FGameplayEffectAttributeCaptureDefinition BaseDamageDef;

    // 捕获Damage 属性
    // EGameplayEffectAttributeCaptureSource::Source 表示从施加者（Source）身上捕获
    // true 表示在GE应用前就捕获并缓存（Snapshot）
	FDamageStatics()
	{
		BaseDamageDef = FGameplayEffectAttributeCaptureDefinition(UXFRPGCharacterArrtibuteSet::GetDamageAttribute(), EGameplayEffectAttributeCaptureSource::Source, true);
	}
};

//定义一个静态局部变量，用于缓存捕获定义
static FDamageStatics& DamageStatics()
{
    //用静态局部变量的方式，保证 FDamageStatics 只初始化一次（单例模式）。方便在多个地方调用 DamageStatics().BaseDamageDef 获取捕获定义。
	static FDamageStatics Statics;
	return Statics;
}

//构造函数中初始化捕获定义
UXFRPGDamageExecution::UXFRPGDamageExecution()
{
    // 告诉GAS，这个执行计算需要捕获BaseDamageDef属性
	RelevantAttributesToCapture.Add(DamageStatics().BaseDamageDef);
}
void UXFRPGDamageExecution::Execute_Implementation(
    const FGameplayEffectCustomExecutionParameters& ExecutionParams,
    FGameplayEffectCustomExecutionOutput& OutExecutionOutput
) const
{
    // 服务器代码
#if WITH_SERVER_CODE
    // 获取当前GE的Spec（包含施加者、目标、标签等信息）
    const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();

    // 获取施加者和目标的标签集合（可用于条件判断、公式计算）
    const FGameplayTagContainer* SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
    const FGameplayTagContainer* TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

    // 评估参数，传入标签信息
    FAggregatorEvaluateParameters EvaluateParameters;
    EvaluateParameters.SourceTags = SourceTags;
    EvaluateParameters.TargetTags = TargetTags;

    float BaseDamage = 0.0f;

    // 从捕获的属性中计算出基础伤害值
    ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(
        DamageStatics().BaseDamageDef, // 捕获定义
        EvaluateParameters,            // 评估参数
        BaseDamage                      // 输出结果
    );

    // 限制伤害最小值不负
    const float DamageDone = FMath::Max(0.0f, BaseDamage);

    if (DamageDone > 0.0f)
    {
        // 添加一个属性修改器：对目标的Damage属性进行加法操作
        // 这里的Damage属性通常会在PostGameplayEffectExecute里转化为扣血
        OutExecutionOutput.AddOutputModifier(
            FGameplayModifierEvaluatedData(
                UXFRPGCharacterArrtibuteSet::GetDamageAttribute(),
                EGameplayModOp::Additive,
                DamageDone
            )
        );
    }
#endif
}

