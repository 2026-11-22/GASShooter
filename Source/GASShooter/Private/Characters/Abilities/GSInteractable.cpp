// Copyright 2024 Dan Kestranek.

// 包含必要的头文件
#include "Characters/Abilities/GSInteractable.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"

/**
 * 检查该对象是否可用于交互
 * 
 * @param InteractionComponent 要检查的交互组件
 * @return 默认返回false，表示对象默认不可交互，需要在子类中重写此方法
 */
bool IGSInteractable::IsAvailableForInteraction_Implementation(UPrimitiveComponent* InteractionComponent) const
{
    // 默认实现为不可交互
    return false;
}

/**
 * 获取交互所需的持续时间
 * 
 * @param InteractionComponent 交互组件
 * @return 默认返回0.0f，表示瞬间完成交互
 */
float IGSInteractable::GetInteractionDuration_Implementation(UPrimitiveComponent* InteractionComponent) const
{
    // 默认实现为0秒交互时间
    return 0.0f;
}

/**
 * 获取交互前的网络同步类型
 * 
 * @param bShouldSync [输出] 是否应该同步
 * @param Type [输出] 同步类型
 * @param InteractionComponent 交互组件
 */
void IGSInteractable::GetPreInteractSyncType_Implementation(bool& bShouldSync, EAbilityTaskNetSyncType& Type, UPrimitiveComponent* InteractionComponent) const
{
    // 默认不进行同步，同步类型为仅服务器等待
    bShouldSync = false;
    Type = EAbilityTaskNetSyncType::OnlyServerWait;
}

/**
 * 获取交互后的网络同步类型
 * 
 * @param bShouldSync [输出] 是否应该同步
 * @param Type [输出] 同步类型
 * @param InteractionComponent 交互组件
 */
void IGSInteractable::GetPostInteractSyncType_Implementation(bool& bShouldSync, EAbilityTaskNetSyncType& Type, UPrimitiveComponent* InteractionComponent) const
{
    // 默认不进行同步，同步类型为仅服务器等待
    bShouldSync = false;
    Type = EAbilityTaskNetSyncType::OnlyServerWait;
}

/**
 * 获取目标取消交互的委托
 * 
 * @param InteractionComponent 交互组件
 * @return 默认返回nullptr，需要在子类中重写以提供实际的委托
 */
FSimpleMulticastDelegate* IGSInteractable::GetTargetCancelInteractionDelegate(UPrimitiveComponent* InteractionComponent)
{
    // 默认返回nullptr
    return nullptr;
}

/**
 * 注册一个正在与该对象交互的Actor
 * 
 * @param InteractionComponent 交互组件
 * @param InteractingActor 正在交互的Actor
 */
void IGSInteractable::RegisterInteracter_Implementation(UPrimitiveComponent* InteractionComponent, AActor* InteractingActor)
{
    // 检查交互组件是否已存在于交互者映射表中
    if (Interacters.Contains(InteractionComponent))
    {
        // 组件已存在，获取对应的交互者数组
        TArray<AActor*>& InteractingActors = Interacters[InteractionComponent];
        // 如果交互者不在数组中，则添加它
        if (!InteractingActors.Contains(InteractingActor))
        {
            InteractingActors.Add(InteractingActor);
        }
    }
    else
    {
        // 组件不存在，创建新的交互者数组并添加到映射表
        TArray<AActor*> InteractingActors;
        InteractingActors.Add(InteractingActor);
        Interacters.Add(InteractionComponent, InteractingActors);
    }
}

/**
 * 取消注册一个不再与该对象交互的Actor
 * 
 * @param InteractionComponent 交互组件
 * @param InteractingActor 停止交互的Actor
 */
void IGSInteractable::UnregisterInteracter_Implementation(UPrimitiveComponent* InteractionComponent, AActor* InteractingActor)
{
    // 检查交互组件是否存在于交互者映射表中
    if (Interacters.Contains(InteractionComponent))
    {
        // 获取对应的交互者数组并移除指定的Actor
        TArray<AActor*>& InteractingActors = Interacters[InteractionComponent];
        InteractingActors.Remove(InteractingActor);
    }
}

/**
 * 由可交互对象触发，取消所有正在进行的交互
 * 
 * @param InteractionComponent 要取消交互的组件
 */
void IGSInteractable::InteractableCancelInteraction_Implementation(UPrimitiveComponent* InteractionComponent)
{
    // 检查交互组件是否存在于交互者映射表中
    if (Interacters.Contains(InteractionComponent))
    {
        // 创建包含交互能力标签的标签容器
        FGameplayTagContainer InteractAbilityTagContainer;
        InteractAbilityTagContainer.AddTag(FGameplayTag::RequestGameplayTag("Ability.Interaction"));

        // 获取正在与该组件交互的所有Actor
        TArray<AActor*>& InteractingActors = Interacters[InteractionComponent];
        for (AActor* InteractingActor : InteractingActors)
        {
            // 获取交互Actor的能力系统组件
            UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(InteractingActor);

            if (ASC)
            {
                // 取消所有带有交互标签的能力
                ASC->CancelAbilities(&InteractAbilityTagContainer);
            }
        }

        // 清空交互者数组
        InteractingActors.Empty();
    }
}