// Copyright 2024 Dan Kestranek.

#pragma once


// ----------------------------------------------------------------------------------------------------------------
// 此头文件用于定义项目中共享的能力特定结构和枚举
// 每个使用GAS系统的游戏可能都需要类似的文件来处理系统扩展
// 此文件是存放FGameplayEffectContext和FGameplayAbilityTargetData子类的理想位置
// ----------------------------------------------------------------------------------------------------------------

#include "GameplayEffectTypes.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEffectStackChange.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEffectRemoved.h"
#include "GSAbilityTypes.generated.h"

class UGSAbilitySystemComponent;
class UGameplayEffect;
class UGSTargetType;

/**
 * 定义游戏效果列表、标签和目标信息的结构体
 * 这些容器在蓝图或资源中静态定义，然后在运行时转换为规范(Specs)
 * 用于统一管理和传递游戏能力效果及其目标信息
 */
USTRUCT(BlueprintType)
struct FGSGameplayEffectContainer
{
	GENERATED_BODY()

public:
    // 默认构造函数
    FGSGameplayEffectContainer() {}

    /** 指定目标选择方式的类 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = GameplayEffectContainer)
	TSubclassOf<UGSTargetType> TargetType;

	/** List of gameplay effects to apply to the targets */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = GameplayEffectContainer)
	TArray<TSubclassOf<UGameplayEffect>> TargetGameplayEffectClasses;
};

/** 
 * GSGameplayEffectContainer的"处理后"版本，可以在系统中传递并最终应用
 * 包含已计算的目标数据和准备好应用的游戏效果规范
 */
USTRUCT(BlueprintType)
struct FGSGameplayEffectContainerSpec
{
	GENERATED_BODY()

public:
    // 默认构造函数
    FGSGameplayEffectContainerSpec() {}

	/** Computed target data */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = GameplayEffectContainer)
	FGameplayAbilityTargetDataHandle TargetData;

    /** 要应用于目标的游戏效果规范列表 */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = GameplayEffectContainer)
	TArray<FGameplayEffectSpecHandle> TargetGameplayEffectSpecs;

    /** 
     * 检查此容器是否包含任何有效的效果规范
     * 
     * @return 如果有有效效果规范则返回true，否则返回false
     */
    bool HasValidEffects() const;

    /** 
     * 检查此容器是否包含任何有效的目标
     * 
     * @return 如果有有效目标则返回true，否则返回false
     */
    bool HasValidTargets() const;

    /** 
     * 向目标数据添加新的目标
     * 可以同时添加多种类型的目标信息
     * 
     * @param TargetData 目标数据句柄数组
     * @param HitResults 命中结果数组
     * @param TargetActors 目标Actor数组
     */
    void AddTargets(const TArray<FGameplayAbilityTargetDataHandle>& TargetData, const TArray<FHitResult>& HitResults, const TArray<AActor*>& TargetActors);

    /** 
     * 清除所有目标数据
     * 重置容器的目标信息
     */
    void ClearTargets();
};