// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "AbilitySystemComponent.h"
#include "AsyncTaskAttributeChanged.generated.h"

/**
 * 属性变化事件的动态多播委托
 * 当属性值发生变化时触发
 * 
 * @param Attribute 发生变化的游戏属性
 * @param NewValue 属性的新值
 * @param OldValue 属性的旧值
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAttributeChanged, FGameplayAttribute, Attribute, float, NewValue, float, OldValue);

/**
 * 蓝图异步任务节点，用于自动注册监听器来监控AbilitySystemComponent中所有属性的变化
 * 特别适用于UI系统，可以实时响应角色属性变化并更新UI显示
 */
UCLASS(BlueprintType, meta=(ExposedAsyncProxy = AsyncTask))
class GASSHOOTER_API UAsyncTaskAttributeChanged : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()
	
public:
	/**
	 * 属性变化时触发的动态多播委托
	 * 蓝图中可以绑定此委托来响应属性变化事件
	 */
	UPROPERTY(BlueprintAssignable)
	FOnAttributeChanged OnAttributeChanged;
	
	/**
	 * 监听单个属性的变化
	 * 
	 * @param AbilitySystemComponent 要监听的能力系统组件
	 * @param Attribute 要监听的具体属性
	 * @return 异步任务对象，可以在蓝图中用于取消监听
	 */
	UFUNCTION(BlueprintCallable, meta = (BlueprintInternalUseOnly = "true"))
	static UAsyncTaskAttributeChanged* ListenForAttributeChange(UAbilitySystemComponent* AbilitySystemComponent, FGameplayAttribute Attribute);

	/**
	 * 监听多个属性的变化
	 * 可以通过输出参数中的Attribute来判断是哪个属性发生了变化
	 * 
	 * @param AbilitySystemComponent 要监听的能力系统组件
	 * @param Attributes 要监听的属性数组
	 * @return 异步任务对象，可以在蓝图中用于取消监听
	 */
	UFUNCTION(BlueprintCallable, meta = (BlueprintInternalUseOnly = "true"))
	static UAsyncTaskAttributeChanged* ListenForAttributesChange(UAbilitySystemComponent* AbilitySystemComponent, TArray<FGameplayAttribute> Attributes);

	/**
	 * 手动结束异步任务
	 * 当不再需要监听属性变化时，必须调用此函数来清理资源
	 * 对于UMG控件，通常在控件的Destruct事件中调用此函数
	 */
	UFUNCTION(BlueprintCallable)
	void EndTask();

protected:
	/**
	 * 指向被监听的能力系统组件的指针
	 * 注意：使用UPROPERTY宏以确保正确的垃圾回收
	 */
	UPROPERTY()
	UAbilitySystemComponent* ASC;

	/**
	 * 单个监听模式下要监听的属性
	 */
	FGameplayAttribute AttributeToListenFor;

	/**
	 * 多个监听模式下要监听的属性数组
	 */
	TArray<FGameplayAttribute> AttributesToListenFor;

	/**
	 * 属性变化时的回调函数
	 * 内部用于处理属性变化事件并触发OnAttributeChanged委托
	 * 
	 * @param Data 包含属性变化信息的数据结构
	 */
	void AttributeChanged(const FOnAttributeChangeData& Data);
};