// Copyright 2024 Dan Kestranek.


#include "Characters/Abilities/AsyncTaskGameplayTagAddedRemoved.h"
#include "GSBlueprintFunctionLibrary.h"

// 监听游戏标签添加或移除事件的静态工厂方法
// 参数:
//   AbilitySystemComponent - 要监听的能力系统组件
//   InTags - 要监听的游戏标签容器
// 返回值:
//   创建的异步任务对象指针，用于蓝图中绑定回调事件
UAsyncTaskGameplayTagAddedRemoved* UAsyncTaskGameplayTagAddedRemoved::ListenForGameplayTagAddedOrRemoved(UAbilitySystemComponent * AbilitySystemComponent, FGameplayTagContainer InTags)
{
	// 创建新的异步任务实例
	UAsyncTaskGameplayTagAddedRemoved* ListenForGameplayTagAddedRemoved = NewObject<UAsyncTaskGameplayTagAddedRemoved>();
	// 设置能力系统组件引用
	ListenForGameplayTagAddedRemoved->ASC = AbilitySystemComponent;
	// 设置要监听的标签容器
	ListenForGameplayTagAddedRemoved->Tags = InTags;

	// 验证参数有效性
	if (!IsValid(AbilitySystemComponent) || InTags.Num() < 1)
	{
		// 参数无效时，结束任务并返回nullptr
		ListenForGameplayTagAddedRemoved->EndTask();
		return nullptr;
	}

	// 将标签容器转换为标签数组以便遍历
	TArray<FGameplayTag> TagArray;
	InTags.GetGameplayTagArray(TagArray);
	
	// 为每个标签注册标签事件监听
	for (FGameplayTag Tag : TagArray)
	{
		// 注册标签添加或移除事件，当标签数量变化时调用TagChanged方法
		AbilitySystemComponent->RegisterGameplayTagEvent(Tag, EGameplayTagEventType::NewOrRemoved).AddUObject(ListenForGameplayTagAddedRemoved, &UAsyncTaskGameplayTagAddedRemoved::TagChanged);
	}

	// 返回创建的异步任务对象
	return ListenForGameplayTagAddedRemoved;
}

// 结束异步任务并清理资源的方法
void UAsyncTaskGameplayTagAddedRemoved::EndTask()
{
	// 检查能力系统组件是否有效
	if (IsValid(ASC))
	{
		// 将标签容器转换为标签数组以便遍历
		TArray<FGameplayTag> TagArray;
		Tags.GetGameplayTagArray(TagArray);

		// 移除所有标签事件的委托
		for (FGameplayTag Tag : TagArray)
		{
			ASC->RegisterGameplayTagEvent(Tag, EGameplayTagEventType::NewOrRemoved).RemoveAll(this);
		}
	}

	// 准备销毁对象
	SetReadyToDestroy();
	// 标记为垃圾回收
	MarkAsGarbage();
}

// 标签数量变化时的回调方法
// 参数:
//   Tag - 发生变化的游戏标签
//   NewCount - 标签的新数量（大于0表示添加，等于0表示移除）
void UAsyncTaskGameplayTagAddedRemoved::TagChanged(const FGameplayTag Tag, int32 NewCount)
{
	// 根据标签数量判断是添加还是移除事件
	if (NewCount > 0)
	{
		// 标签数量从0变为大于0，表示标签被添加
		OnTagAdded.Broadcast(Tag);
	}
	else
	{
		// 标签数量变为0，表示标签被移除
		OnTagRemoved.Broadcast(Tag);
	}
}