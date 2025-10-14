// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Characters/Abilities/GSAbilitySystemComponent.h"
#include "Characters/Abilities/GSAbilityTypes.h"
#include "Characters/Abilities/GSGameplayAbility.h"
#include "Characters/Abilities/GSGameplayEffectTypes.h"
#include "GSBlueprintFunctionLibrary.generated.h"

/**
 * 游戏能力系统蓝图函数库
 * 提供各种可在蓝图中使用的工具函数，用于处理游戏能力系统相关功能
 */
UCLASS()
class GASSHOOTER_API UGSBlueprintFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	/** 
	 * 获取玩家在编辑器中的窗口角色
	 * @param World 世界上下文对象
	 * @return 返回字符串表示的角色类型（如Server或Client #）
	 */
	UFUNCTION(BlueprintCallable)
	static FString GetPlayerEditorWindowRole(UWorld* World);

	
	/**
	 * GameplayAbility 相关函数组
	 */
	/** 
	 * 通过能力句柄获取主能力实例
	 * @param AbilitySystemComponent 能力系统组件
	 * @param Handle 能力规格句柄
	 * @return 返回对应的UGSGameplayAbility实例，如果不存在则返回nullptr
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability")
	static UGSGameplayAbility* GetPrimaryAbilityInstanceFromHandle(UAbilitySystemComponent* AbilitySystemComponent, FGameplayAbilitySpecHandle Handle);

	/** 
	 * 通过能力类获取主能力实例
	 * @param AbilitySystemComponent 能力系统组件
	 * @param InAbilityClass 能力类
	 * @return 返回对应的UGSGameplayAbility实例，如果不存在则返回nullptr
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability")
	static UGSGameplayAbility* GetPrimaryAbilityInstanceFromClass(UAbilitySystemComponent* AbilitySystemComponent, TSubclassOf<UGameplayAbility> InAbilityClass);

	/** 
	 * 检查主能力实例是否处于激活状态
	 * @param AbilitySystemComponent 能力系统组件
	 * @param Handle 能力规格句柄
	 * @return 如果能力实例处于激活状态则返回true，否则返回false
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability")
	static bool IsPrimaryAbilityInstanceActive(UAbilitySystemComponent* AbilitySystemComponent, FGameplayAbilitySpecHandle Handle);


	/**
	 * FGameplayAbilitySpecHandle 相关函数组
	 */
	/** 
	 * 检查能力规格句柄是否有效
	 * @param Handle 能力规格句柄
	 * @return 如果句柄有效则返回true，否则返回false
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Ability")
	static bool IsAbilitySpecHandleValid(FGameplayAbilitySpecHandle Handle);


	/**
	 * FGSGameplayEffectContainerSpec 相关函数组
	 */

	// 注意：USTRUCT无法包含UFUNCTION，因此我们在此处创建静态函数
	/** 
	 * 检查效果容器规格是否包含任何效果
	 * @param ContainerSpec 效果容器规格
	 * @return 如果包含效果则返回true，否则返回false
	 */
	UFUNCTION(BlueprintPure, Category = "Ability|Container")
	static bool DoesEffectContainerSpecHaveEffects(const FGSGameplayEffectContainerSpec& ContainerSpec);

	/** 
	 * 检查效果容器规格是否包含任何目标
	 * @param ContainerSpec 效果容器规格
	 * @return 如果包含目标则返回true，否则返回false
	 */
	UFUNCTION(BlueprintPure, Category = "Ability|Container")
	static bool DoesEffectContainerSpecHaveTargets(const FGSGameplayEffectContainerSpec& ContainerSpec);

	/** 
	 * 清除效果容器规格中的所有目标
	 * @param ContainerSpec 效果容器规格（引用传递）
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|Container")
	static void ClearEffectContainerSpecTargets(UPARAM(ref) FGSGameplayEffectContainerSpec& ContainerSpec);

	/** 
	 * 向效果容器规格添加目标数据
	 * @param ContainerSpec 效果容器规格（引用传递）
	 * @param TargetData 目标数据句柄数组
	 * @param HitResults 命中结果数组
	 * @param TargetActors 目标Actor数组
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|Container", Meta = (AutoCreateRefTerm = "TargetData, HitResults, TargetActors"))
	static void AddTargetsToEffectContainerSpec(UPARAM(ref) FGSGameplayEffectContainerSpec& ContainerSpec, const TArray<FGameplayAbilityTargetDataHandle>& TargetData, const TArray<FHitResult>& HitResults, const TArray<AActor*>& TargetActors);

	/** 
	 * 应用来自能力的效果容器规格
	 * @param ContainerSpec 效果容器规格
	 * @return 返回应用的游戏效果句柄数组
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|Container")
	static TArray<FActiveGameplayEffectHandle> ApplyExternalEffectContainerSpec(const FGSGameplayEffectContainerSpec& ContainerSpec);


	/**
	 * FGSGameplayEffectContext 相关函数组
	 */

	/** 
	 * 从效果上下文中获取目标数据
	 * @param EffectContext 效果上下文句柄
	 * @return 返回目标数据句柄
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|EffectContext", Meta = (DisplayName = "GetTargetData"))
	static FGameplayAbilityTargetDataHandle EffectContextGetTargetData(FGameplayEffectContextHandle EffectContext);

	/** 
	 * 向效果上下文中添加目标数据
	 * @param EffectContextHandle 效果上下文句柄
	 * @param TargetData 要添加的目标数据句柄
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|EffectContext", Meta = (DisplayName = "AddTargetData"))
	static void EffectContextAddTargetData(FGameplayEffectContextHandle EffectContextHandle, const FGameplayAbilityTargetDataHandle& TargetData);


	/**
	 * FGameplayAbilityTargetDataHandle 相关函数组
	 */
	/** 
	 * 清除目标数据句柄中的所有数据
	 * @param TargetData 目标数据句柄（引用传递）
	 */
	UFUNCTION(BlueprintCallable, Category = "Ability|TargetData")
	static void ClearTargetData(UPARAM(ref) FGameplayAbilityTargetDataHandle& TargetData);
};