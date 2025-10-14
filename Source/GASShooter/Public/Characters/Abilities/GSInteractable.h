// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Abilities/Tasks/AbilityTask_NetworkSyncPoint.h"
#include "GSInteractable.generated.h"

// 这个类不需要修改，仅作为UE4接口系统的UObject包装器
UINTERFACE(MinimalAPI)
class UGSInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * 通过GameplayAbilitySystem系统实现可交互Actor的接口类
 * 为游戏对象提供统一的交互框架，支持交互前检查、交互持续时间、网络同步控制和交互流程管理
 */
class GASSHOOTER_API IGSInteractable
{
	GENERATED_BODY()

	// 添加接口函数到此类。这是将被继承以实现此接口的类。
public:
	/**
	 * 当前对象是否可用于玩家交互？
	 *
	 * @param InteractionComponent 当Actor有多个独立的可交互区域时使用的UPrimitiveComponent
	 * @return 返回true表示对象当前可交互
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interactable")
	bool IsAvailableForInteraction(UPrimitiveComponent* InteractionComponent) const;
	virtual bool IsAvailableForInteraction_Implementation(UPrimitiveComponent* InteractionComponent) const;

	/**
	 * 玩家需要按住交互按钮多长时间才能与此对象交互？
	 *
	 * @param InteractionComponent 当Actor有多个独立的可交互区域时使用的UPrimitiveComponent
	 * @return 交互所需的持续时间（秒）
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interactable")
	float GetInteractionDuration(UPrimitiveComponent* InteractionComponent) const;
	virtual float GetInteractionDuration_Implementation(UPrimitiveComponent* InteractionComponent) const;

	/**
	 * 在调用PreInteract()之前是否应该同步以及谁应该同步？默认为false和OnlyServerWait。
	 * OnlyServerWait - 客户端预测性地调用PreInteract()。
	 * OnlyClientWait - 客户端等待服务器调用PreInteract()。这在我们要在另一个ASC（玩家）上激活能力
	 *                  并希望与我们的交互持续时间计时器同步动作或动画时很有用。
	 * BothWait - 客户端和服务器在调用PreInteract()之前互相等待。
	 *
	 * 玩家复活使用OnlyClientWait，以便复活玩家与服务器保持同步，因为我们无法在本地
	 * 预测在另一个玩家上运行的能力。被击倒玩家的复活动画将与本地玩家的交互持续时间计时器同步。
	 *
	 * @param bShouldSync 输出参数，是否应该进行同步
	 * @param Type 输出参数，同步类型
	 * @param InteractionComponent 当Actor有多个独立的可交互区域时使用的UPrimitiveComponent
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interactable")
	void GetPreInteractSyncType(bool& bShouldSync, EAbilityTaskNetSyncType& Type, UPrimitiveComponent* InteractionComponent) const;
	virtual void GetPreInteractSyncType_Implementation(bool& bShouldSync, EAbilityTaskNetSyncType& Type, UPrimitiveComponent* InteractionComponent) const;

	/**
	 * 在调用PostInteract()之前是否应该同步以及谁应该同步？默认为false和OnlyServerWait。
	 * OnlyServerWait - 客户端预测性地调用PostInteract()。
	 * OnlyClientWait - 客户端等待服务器调用PostInteract()。
	 * BothWait - 客户端和服务器在调用PostInteract()之前互相等待。
	 *
	 * 玩家复活使用OnlyServerWait，以便客户端在交互持续时间结束后不会卡住等待服务器。
	 * 复活的PostInteract()将只在服务器上运行代码，因此客户端可以比服务器提前"完成"。
	 *
	 * @param bShouldSync 输出参数，是否应该进行同步
	 * @param Type 输出参数，同步类型
	 * @param InteractionComponent 当Actor有多个独立的可交互区域时使用的UPrimitiveComponent
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interactable")
	void GetPostInteractSyncType(bool& bShouldSync, EAbilityTaskNetSyncType& Type, UPrimitiveComponent* InteractionComponent) const;
	void GetPostInteractSyncType_Implementation(bool& bShouldSync, EAbilityTaskNetSyncType& Type, UPrimitiveComponent* InteractionComponent) const;

	/**
	 * 与此Actor交互。这将在启动交互持续时间计时器之前调用。可以执行各种操作，
	 * 应用（预测性或非预测性）GameplayEffects，触发（预测性或非预测性）GameplayAbilities等。
	 *
	 * 你可以使用此函数来授予将在PostInteract()上预测性激活的能力，以隐藏AbilitySpec的复制时间。
	 *
	 * 如果你想进行预测性操作，可以从InteractingActor获取ASC并使用其ScopedPredictionKey。
	 *
	 * 玩家复活使用PreInteract()触发一个能力，该能力播放与交互持续时间相同的动画。
	 * 如果此能力完成，它将在PostInteract()中复活玩家。
	 *
	 * @param InteractingActor 与此Actor交互的Actor。它将是GameplayAbility中的AvatarActor。
	 * @param InteractionComponent 当Actor有多个独立的可交互区域时使用的UPrimitiveComponent
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interactable")
	void PreInteract(AActor* InteractingActor, UPrimitiveComponent* InteractionComponent);
	virtual void PreInteract_Implementation(AActor* InteractingActor, UPrimitiveComponent* InteractionComponent) {};

	/**
	 * 与此Actor交互。这将在交互持续时间计时器完成后调用。可以执行各种操作，
	 * 应用（预测性或非预测性）GameplayEffects，触发（预测性或非预测性）GameplayAbilities等。
	 *
	 * 如果你想进行预测性操作，可以从InteractingActor获取ASC并使用其ScopedPredictionKey。
	 *
	 * 如果你需要预测性地触发GameplayAbility，玩家的ASC需要提前被授予该能力。
	 * 如果你不想在游戏开始时授予所有可能的预测能力，你可以通过在PreInteract()中授予它，
	 * 将复制AbilitySpec所需的时间隐藏在交互所需的时间内。
	 *
	 * @param InteractingActor 与此Actor交互的Actor。它将是GameplayAbility中的AvatarActor。
	 * @param InteractionComponent 当Actor有多个独立的可交互区域时使用的UPrimitiveComponent
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interactable")
	void PostInteract(AActor* InteractingActor, UPrimitiveComponent* InteractionComponent);
	virtual void PostInteract_Implementation(AActor* InteractingActor, UPrimitiveComponent* InteractionComponent) {};

	/**
	 * 取消正在进行的交互，通常是在等待交互持续时间计时器时PreInteract()中发生的任何事情。
	 * 如果玩家过早释放输入，将调用此函数。
	 *
	 * @param InteractionComponent 当Actor有多个独立的可交互区域时使用的UPrimitiveComponent
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interactable")
	void CancelInteraction(UPrimitiveComponent* InteractionComponent);
	virtual void CancelInteraction_Implementation(UPrimitiveComponent* InteractionComponent) {};

	/**
	 * 返回一个供GA_Interact绑定的委托，当此Actor取消交互时触发（例如死亡）。
	 *
	 * @param InteractionComponent 当Actor有多个独立的可交互区域时使用的UPrimitiveComponent
	 * @return 用于绑定交互取消事件的委托指针
	 */
	virtual FSimpleMulticastDelegate* GetTargetCancelInteractionDelegate(UPrimitiveComponent* InteractionComponent);

	/**
	 * 注册与此可交互对象交互的Actor。用于当此可交互对象希望提前取消交互时向他们发送GameplayEvent
	 * （例如，一个正在被复活的玩家在复活过程中死亡）。不应该被重写。
	 *
	 * @param InteractionComponent 当Actor有多个独立的可交互区域时使用的UPrimitiveComponent
	 * @param InteractingActor 与该组件交互的Actor
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interactable|Do Not Override")
	void RegisterInteracter(UPrimitiveComponent* InteractionComponent, AActor* InteractingActor);
	void RegisterInteracter_Implementation(UPrimitiveComponent* InteractionComponent, AActor* InteractingActor);

	/**
	 * 从可交互对象中注销交互Actor。不应该被重写。
	 *
	 * @param InteractionComponent 当Actor有多个独立的可交互区域时使用的UPrimitiveComponent
	 * @param InteractingActor 要注销的交互Actor
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interactable|Do Not Override")
	void UnregisterInteracter(UPrimitiveComponent* InteractionComponent, AActor* InteractingActor);
	void UnregisterInteracter_Implementation(UPrimitiveComponent* InteractionComponent, AActor* InteractingActor);

	/**
	 * 可交互对象（或外部Actor，不是交互者）希望取消交互（例如，正在被复活的玩家在复活过程中死亡）。
	 * 不应该被重写。
	 *
	 * @param InteractionComponent 当Actor有多个独立的可交互区域时使用的UPrimitiveComponent
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interactable|Do Not Override")
	void InteractableCancelInteraction(UPrimitiveComponent* InteractionComponent);
	void InteractableCancelInteraction_Implementation(UPrimitiveComponent* InteractionComponent);

protected:
	/**
	 * 存储当前与每个可交互组件进行交互的Actor列表
	 * 键是可交互组件，值是与此组件交互的Actor数组
	 */
	TMap<UPrimitiveComponent*, TArray<AActor*>> Interacters;
};