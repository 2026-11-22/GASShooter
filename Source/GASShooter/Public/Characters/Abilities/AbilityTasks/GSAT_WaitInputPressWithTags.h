// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "GSAT_WaitInputPressWithTags.generated.h"

/** 带有标签条件的输入按下委托 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FInputPressWithTagsDelegate, float, TimeWaited);

/**
 * 等待输入按下并检查标签条件的能力任务
 * 等待用户按下激活能力的输入按钮，并且能力系统组件(ASC)拥有所需的标签且没有被忽略的标签
 * 这个任务在能力开始时应该立即执行，因为按键是用来激活能力的
 */
UCLASS()
class GASSHOOTER_API UGSAT_WaitInputPressWithTags : public UAbilityTask
{
	GENERATED_UCLASS_BODY()
	
	/** 当输入被按下并且标签条件满足时触发的委托，参数为等待的时间 */
	UPROPERTY(BlueprintAssignable)
	FInputPressWithTagsDelegate OnPress;

	/**
	* 等待用户按下此能力的激活输入按钮
	* 返回此节点等待按下所花费的时间。如果输入已经按下，将返回0
	* 
	* @param OwningAbility 拥有此任务的能力
	* @param RequiredTags 能力所有者必须拥有所有这些标签，否则输入将被忽略
	* @param IgnoredTags 能力所有者不能拥有任何这些标签，否则输入将被忽略
	* @param bTestAlreadyPressed 是否测试输入是否已经被按下
	* @return 能力任务对象指针
	*/
	UFUNCTION(BlueprintCallable, Category = "Ability|Tasks", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE"))
	static UGSAT_WaitInputPressWithTags* WaitInputPressWithTags(UGameplayAbility* OwningAbility, FGameplayTagContainer RequiredTags, FGameplayTagContainer IgnoredTags, bool bTestAlreadyPressed = false);

	/** 激活任务，开始监听输入按下事件 */
	virtual void Activate() override;

	/** 输入按下时的回调函数 */
	UFUNCTION()
	void OnPressCallback();

protected:
	/** 任务开始的时间 */
	float StartTime;

	/** 是否测试初始状态（输入是否已经按下） */
	bool bTestInitialState;

	/** 委托句柄，用于绑定和取消绑定回调 */
	FDelegateHandle DelegateHandle;

	/** 所需的标签容器 */
	FGameplayTagContainer RequiredTags;
	/** 被忽略的标签容器 */
	FGameplayTagContainer IgnoredTags;

	/** 任务销毁时调用的清理函数
	* @param AbilityEnded 能力是否已结束
	*/
	virtual void OnDestroy(bool AbilityEnded) override;

	/**
	* 重置任务状态以继续监听输入事件
	* 由于UAbilitySystemComponent::InvokeReplicatedEvent会设置ReplicatedData->GenericEvents[(uint8)EventType].bTriggered = true，
	* 所以我们只能监听一个输入按下事件。如果我们想继续监听更多输入事件，需要清除委托句柄并重新绑定
	*/
	virtual void Reset();
};
