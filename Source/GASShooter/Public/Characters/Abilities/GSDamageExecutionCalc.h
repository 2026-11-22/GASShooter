// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectExecutionCalculation.h"
#include "GSDamageExecutionCalc.generated.h"

/**
 * 自定义伤害执行计算器类，继承自UGameplayEffectExecutionCalculation
 * 用于在GAS系统中实现自定义伤害计算逻辑，包括伤害减免、暴击、部位伤害等处理
 */
UCLASS()
class GASSHOOTER_API UGSDamageExecutionCalc : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()
	
public:
	/**
	 * 构造函数，初始化伤害计算器的基本设置
	 * 可以在这里设置头部暴击倍数等默认值
	 */
	UGSDamageExecutionCalc();

	/**
	 * 执行伤害计算的核心方法，重写自父类
	 * 
	 * @param ExecutionParams 执行计算所需的参数，包含源属性和目标属性等信息
	 * @param OutExecutionOutput 输出参数，用于存储计算结果，如最终伤害值
	 */
	virtual void Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams, OUT FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;

protected:
	/**
	 * 头部射击伤害倍数，用于计算头部暴击时的额外伤害
	 * 该值将在伤害计算过程中应用于头部命中的情况
	 */
	float HeadShotMultiplier;
};