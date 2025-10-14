// Copyright 2024 Dan Kestranek.

// 包含必要的头文件
#include "Characters/Abilities/GSTargetType.h"
#include "Characters/GSCharacterBase.h"

/**
 * 目标类型基类的GetTargets方法实现
 * 此方法为虚函数，派生类需要重写它来提供特定的目标选择逻辑
 * 
 * @param TargetingCharacter 发起目标选择的角色
 * @param TargetingActor 执行目标选择的Actor
 * @param EventData 包含事件相关数据的结构体
 * @param OutTargetData 输出参数，用于存储游戏能力目标数据句柄
 * @param OutHitResults 输出参数，用于存储命中结果
 * @param OutActors 输出参数，用于存储选中的Actor
 */
void UGSTargetType::GetTargets_Implementation(AGSCharacterBase* TargetingCharacter, AActor* TargetingActor, FGameplayEventData EventData, TArray<FGameplayAbilityTargetDataHandle>& OutTargetData, TArray<FHitResult>& OutHitResults, TArray<AActor*>& OutActors) const
{
    // 基类实现为空，直接返回
    return;
}

/**
 * 使用所有者作为目标的目标类型实现
 * 此派生类将发起目标选择的角色自身作为目标
 * 
 * @param TargetingCharacter 发起目标选择的角色（将被添加为目标）
 * @param TargetingActor 执行目标选择的Actor
 * @param EventData 包含事件相关数据的结构体
 * @param OutTargetData 输出参数，用于存储游戏能力目标数据句柄
 * @param OutHitResults 输出参数，用于存储命中结果
 * @param OutActors 输出参数，用于存储选中的Actor
 */
void UGSTargetType_UseOwner::GetTargets_Implementation(AGSCharacterBase* TargetingCharacter, AActor* TargetingActor, FGameplayEventData EventData, TArray<FGameplayAbilityTargetDataHandle>& OutTargetData, TArray<FHitResult>& OutHitResults, TArray<AActor*>& OutActors) const
{
    // 将发起目标选择的角色添加到目标Actor数组中
    OutActors.Add(TargetingCharacter);
}

/**
 * 使用事件数据中的目标信息的目标类型实现
 * 此派生类从事件数据中提取目标信息（优先使用命中结果，其次使用Target字段）
 * 
 * @param TargetingCharacter 发起目标选择的角色
 * @param TargetingActor 执行目标选择的Actor
 * @param EventData 包含事件相关数据的结构体（从中提取目标信息）
 * @param OutTargetData 输出参数，用于存储游戏能力目标数据句柄
 * @param OutHitResults 输出参数，用于存储命中结果
 * @param OutActors 输出参数，用于存储选中的Actor
 */
void UGSTargetType_UseEventData::GetTargets_Implementation(AGSCharacterBase* TargetingCharacter, AActor* TargetingActor, FGameplayEventData EventData, TArray<FGameplayAbilityTargetDataHandle>& OutTargetData, TArray<FHitResult>& OutHitResults, TArray<AActor*>& OutActors) const
{
    // 尝试从事件数据的上下文句柄中获取命中结果
    const FHitResult* FoundHitResult = EventData.ContextHandle.GetHitResult();
    if (FoundHitResult)
    {
        // 如果存在命中结果，则将其添加到输出命中结果数组中
        OutHitResults.Add(*FoundHitResult);
    }
    else if (EventData.Target)
    {
        // 如果没有命中结果但有目标Actor，则将其添加到输出Actor数组中
        // 注意：这里使用const_cast是因为OutActors数组存储的是非const指针，但EventData.Target是const的
        OutActors.Add(const_cast<AActor*>(EventData.Target.Get()));
    }
}