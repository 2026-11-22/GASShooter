// Copyright 2024 Dan Kestranek.


#include "Characters/Abilities/GSDamageExecutionCalc.h"
#include "Characters/Abilities/AttributeSets/GSAttributeSetBase.h"
#include "Characters/Abilities/GSAbilitySystemComponent.h"

/**
 * 定义伤害计算相关的属性捕获结构
 * 该结构体用于声明并配置需要从源和目标捕获的属性
 * 通过静态单例模式确保全局唯一访问
 */
struct GSDamageStatics
{
    // 声明护甲属性的捕获定义
    DECLARE_ATTRIBUTE_CAPTUREDEF(Armor);
    // 声明伤害属性的捕获定义
    DECLARE_ATTRIBUTE_CAPTUREDEF(Damage);

    /**
     * 构造函数，初始化属性捕获定义
     * 配置如何从源和目标获取属性值
     */
    GSDamageStatics()
    {
        // 快照发生在GameplayEffectSpec创建时

        // 在这个例子中我们不从源捕获任何属性，但在实际应用中可能需要捕获攻击强度等属性

        // 捕获在伤害GameplayEffect中设置的可选伤害值作为ExecutionCalculation下的CalculationModifier
		DEFINE_ATTRIBUTE_CAPTUREDEF(UGSAttributeSetBase, Damage, Source, true);

        // 捕获目标的护甲值，不使用快照
		DEFINE_ATTRIBUTE_CAPTUREDEF(UGSAttributeSetBase, Armor, Target, false);
    }
};

/**
 * 获取GSDamageStatics的静态单例实例
 * 确保全局唯一访问并懒加载
 * 
 * @return GSDamageStatics的静态引用
 */
static const GSDamageStatics& DamageStatics()
{
	static GSDamageStatics DStatics;
	return DStatics;
}

/**
 * UGSDamageExecutionCalc类的构造函数
 * 初始化伤害执行计算器及其默认值和相关属性
 */
UGSDamageExecutionCalc::UGSDamageExecutionCalc()
{
    // 设置爆头伤害乘数为1.5倍
    HeadShotMultiplier = 1.5f;

    // 添加需要捕获的相关属性
    RelevantAttributesToCapture.Add(DamageStatics().DamageDef);
    RelevantAttributesToCapture.Add(DamageStatics().ArmorDef);
}

/**
 * 执行伤害计算的实现方法
 * 这是Gameplay Ability System中自定义执行计算的核心方法
 * 处理从源到目标的伤害应用，包括护甲减免和爆头计算
 * 
 * @param ExecutionParams 包含执行计算所需的所有参数和上下文
 * @param OutExecutionOutput 用于输出计算结果和应用属性修改
 */
void UGSDamageExecutionCalc::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams, OUT FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
    // 获取目标和源的AbilitySystemComponent
    UAbilitySystemComponent* TargetAbilitySystemComponent = ExecutionParams.GetTargetAbilitySystemComponent();
    UAbilitySystemComponent* SourceAbilitySystemComponent = ExecutionParams.GetSourceAbilitySystemComponent();

    // 获取源和目标的Actor引用
    AActor* SourceActor = SourceAbilitySystemComponent ? SourceAbilitySystemComponent->GetAvatarActor() : nullptr;
    AActor* TargetActor = TargetAbilitySystemComponent ? TargetAbilitySystemComponent->GetAvatarActor() : nullptr;

    // 获取当前GameplayEffect规格和其资产标签
    const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
    FGameplayTagContainer AssetTags;
    Spec.GetAllAssetTags(AssetTags);

    // 收集源和目标的标签，这些标签可能会影响应使用的增益效果
	const FGameplayTagContainer* SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	const FGameplayTagContainer* TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

    // 设置评估参数，包含源和目标的标签
    FAggregatorEvaluateParameters EvaluationParameters;
    EvaluationParameters.SourceTags = SourceTags;
    EvaluationParameters.TargetTags = TargetTags;

    // 计算目标的护甲值，确保至少为0
    float Armor = 0.0f;
    ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().ArmorDef, EvaluationParameters, Armor);
    Armor = FMath::Max<float>(Armor, 0.0f);

    // 计算基础伤害值
    float Damage = 0.0f;
    // 捕获在伤害GameplayEffect中设置的可选伤害值
    ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().DamageDef, EvaluationParameters, Damage);
    // 添加通过SetByCaller设置的伤害值（如果存在）
    Damage += FMath::Max<float>(Spec.GetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag(FName("Data.Damage")), false, -1.0f), 0.0f);

    // 获取未受护甲减免的原始伤害值（可在此处添加伤害增益乘数）
    float UnmitigatedDamage = Damage;

    // 检查是否为爆头伤害
    // 注意：此示例中只有一个角色网格，但实际应用中可以在Character类上实现获取头部骨骼名称的函数
    const FHitResult* Hit = Spec.GetContext().GetHitResult();
    if (AssetTags.HasTagExact(FGameplayTag::RequestGameplayTag(FName("Effect.Damage.CanHeadShot"))) && Hit && Hit->BoneName == "b_head")
    {
        // 应用爆头伤害乘数
        UnmitigatedDamage *= HeadShotMultiplier;
        // 添加爆头标签到效果规格
        FGameplayEffectSpec* MutableSpec = ExecutionParams.GetOwningSpecForPreExecuteMod();
        MutableSpec->AddDynamicAssetTag(FGameplayTag::RequestGameplayTag(FName("Effect.Damage.HeadShot")));
    }

    // 根据护甲值计算最终受到的伤害
    // 公式：最终伤害 = 原始伤害 * (100 / (100 + 护甲))
    float MitigatedDamage = (UnmitigatedDamage) * (100 / (100 + Armor));

    // 如果最终伤害大于0，则应用到目标
    if (MitigatedDamage > 0.f)
    {
        // 设置目标的伤害元属性
        OutExecutionOutput.AddOutputModifier(FGameplayModifierEvaluatedData(DamageStatics().DamageProperty, EGameplayModOp::Additive, MitigatedDamage));
    }
}