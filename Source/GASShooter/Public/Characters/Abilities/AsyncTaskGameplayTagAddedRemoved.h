// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "AbilitySystemComponent.h"
#include "GameplayTagContainer.h"
#include "AsyncTaskGameplayTagAddedRemoved.generated.h"

/**
 * 游戏标签添加或移除事件的动态多播委托
 * 当指定的GameplayTag被添加或移除时触发
 * 
 * @param Tag 被添加或移除的游戏标签
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameplayTagAddedRemoved, FGameplayTag, Tag);

/**
 * 蓝图异步任务节点，用于自动注册监听器来监控GameplayTag的添加和移除事件
 * 特别适用于Blueprint/UMG系统，可以实时响应角色状态变化（如中毒、眩晕、 buff、debuff等）
 */
UCLASS(BlueprintType, meta = (ExposedAsyncProxy = AsyncTask))
class GASSHOOTER_API UAsyncTaskGameplayTagAddedRemoved : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()
	
public:
	/**
	 * 当监控的标签被添加时触发的动态多播委托
	 * 蓝图中可以绑定此委托来响应标签添加事件
	 */
	UPROPERTY(BlueprintAssignable)
	FOnGameplayTagAddedRemoved OnTagAdded;

	/**
	 * 当监控的标签被移除时触发的动态多播委托
	 * 蓝图中可以绑定此委托来响应标签移除事件
	 */
	UPROPERTY(BlueprintAssignable)
	FOnGameplayTagAddedRemoved OnTagRemoved;

	/**
	 * 开始监听指定的游戏标签的添加和移除事件
	 * 
	 * @param AbilitySystemComponent 要监听的能力系统组件
	 * @param Tags 要监控的游戏标签容器，可以包含多个标签
	 * @return 异步任务对象，在蓝图中用于绑定委托和结束任务
	 */
	UFUNCTION(BlueprintCallable, meta = (BlueprintInternalUseOnly = "true"))
	static UAsyncTaskGameplayTagAddedRemoved* ListenForGameplayTagAddedOrRemoved(UAbilitySystemComponent* AbilitySystemComponent, FGameplayTagContainer Tags);

	/**
	 * 手动结束异步任务
	 * 当不再需要监听标签变化时，必须调用此函数来清理资源
	 * 对于UMG控件，通常在控件的Destruct事件中调用此函数以避免内存泄漏
	 */
	UFUNCTION(BlueprintCallable)
	void EndTask();

protected:
	/**
	 * 指向被监听的能力系统组件的指针
	 * 使用UPROPERTY宏以确保正确的垃圾回收和引用管理
	 */
	UPROPERTY()
	UAbilitySystemComponent* ASC;

	/**
	 * 存储需要监听的游戏标签集合
	 */
	FGameplayTagContainer Tags;

	/**
	 * 标签数量变化时的回调函数
	 * 内部用于处理标签添加或移除的逻辑，并触发对应的OnTagAdded或OnTagRemoved委托
	 * 通过比较新旧计数来确定是添加还是移除事件
	 * 
	 * @param Tag 发生变化的游戏标签
	 * @param NewCount 标签的新计数（0表示移除，>=1表示添加或叠加）
	 */
	virtual void TagChanged(const FGameplayTag Tag, int32 NewCount);
};