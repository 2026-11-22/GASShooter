// Copyright 2024 Dan Kestranek.


#include "Characters/Abilities/AsyncTaskAttributeChanged.h"

// 监听单个游戏属性变化的静态工厂方法
// 参数:
//   AbilitySystemComponent - 要监听的能力系统组件
//   Attribute - 要监听的游戏属性
// 返回值:
//   创建的异步任务对象指针，用于蓝图中绑定回调事件
UAsyncTaskAttributeChanged* UAsyncTaskAttributeChanged::ListenForAttributeChange(UAbilitySystemComponent* AbilitySystemComponent, FGameplayAttribute Attribute)
{
	// 创建新的异步任务实例
	UAsyncTaskAttributeChanged* WaitForAttributeChangedTask = NewObject<UAsyncTaskAttributeChanged>();
	// 设置能力系统组件引用
	WaitForAttributeChangedTask->ASC = AbilitySystemComponent;
	// 设置要监听的单个属性
	WaitForAttributeChangedTask->AttributeToListenFor = Attribute;

	// 验证参数有效性
	if (!IsValid(AbilitySystemComponent) || !Attribute.IsValid())
	{
		// 参数无效时，移除根引用以便垃圾回收，并返回nullptr
		WaitForAttributeChangedTask->RemoveFromRoot();
		return nullptr;
	}

	// 注册属性变化委托，当属性值变化时调用AttributeChanged方法
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(Attribute).AddUObject(WaitForAttributeChangedTask, &UAsyncTaskAttributeChanged::AttributeChanged);

	// 返回创建的异步任务对象
	return WaitForAttributeChangedTask;
}

// 监听多个游戏属性变化的静态工厂方法
// 参数:
//   AbilitySystemComponent - 要监听的能力系统组件
//   Attributes - 要监听的游戏属性数组
// 返回值:
//   创建的异步任务对象指针，用于蓝图中绑定回调事件
UAsyncTaskAttributeChanged * UAsyncTaskAttributeChanged::ListenForAttributesChange(UAbilitySystemComponent * AbilitySystemComponent, TArray<FGameplayAttribute> Attributes)
{
	// 创建新的异步任务实例
	UAsyncTaskAttributeChanged* WaitForAttributeChangedTask = NewObject<UAsyncTaskAttributeChanged>();
	// 设置能力系统组件引用
	WaitForAttributeChangedTask->ASC = AbilitySystemComponent;
	// 设置要监听的属性数组
	WaitForAttributeChangedTask->AttributesToListenFor = Attributes;

	// 验证参数有效性
	if (!IsValid(AbilitySystemComponent) || Attributes.Num() < 1)
	{
		// 参数无效时，移除根引用以便垃圾回收，并返回nullptr
		WaitForAttributeChangedTask->RemoveFromRoot();
		return nullptr;
	}

	// 为每个属性注册变化委托
	for (FGameplayAttribute Attribute : Attributes)
	{
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(Attribute).AddUObject(WaitForAttributeChangedTask, &UAsyncTaskAttributeChanged::AttributeChanged);
	}

	// 返回创建的异步任务对象
	return WaitForAttributeChangedTask;
}

// 结束异步任务并清理资源的方法
void UAsyncTaskAttributeChanged::EndTask()
{
	// 检查能力系统组件是否有效
	if (IsValid(ASC))
	{
		// 移除单个属性的变化委托
		ASC->GetGameplayAttributeValueChangeDelegate(AttributeToListenFor).RemoveAll(this);

		// 移除所有多个属性的变化委托
		for (FGameplayAttribute Attribute : AttributesToListenFor)
		{
			ASC->GetGameplayAttributeValueChangeDelegate(Attribute).RemoveAll(this);
		}
	}

	// 准备销毁对象
	SetReadyToDestroy();
	// 标记为垃圾回收
	MarkAsGarbage();
}

// 属性值变化时的回调方法
// 参数:
//   Data - 包含属性变化信息的数据结构，包含属性、新值和旧值
void UAsyncTaskAttributeChanged::AttributeChanged(const FOnAttributeChangeData & Data)
{
	// 广播属性变化事件，将属性、新值和旧值传递给蓝图绑定的事件处理函数
	OnAttributeChanged.Broadcast(Data.Attribute, Data.NewValue, Data.OldValue);
}