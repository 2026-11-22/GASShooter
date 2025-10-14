// Copyright 2024 Dan Kestranek.

#pragma once

#include "Abilities/GameplayAbilityTypes.h"
#include "Characters/Abilities/GSAbilityTypes.h"
#include "GSTargetType.generated.h"

class AGSCharacterBase;
class AActor;
struct FGameplayEventData;


/**
 * 用于确定能力目标的基类
 * 旨在被蓝图化以运行目标选择逻辑
 * 此类不继承自 GameplayAbilityTargetActor，因为它永远不会被实例化到世界中
 * 可作为游戏特定目标选择蓝图的基础
 * 如果目标选择逻辑更复杂，可能需要将其作为池化 actor 实例化到世界中
 */
UCLASS(Blueprintable, meta = (ShowWorldContextPin))
class GASSHOOTER_API UGSTargetType : public UObject
{
	GENERATED_BODY()

public:
	// 构造函数和重写
	UGSTargetType() {}

	/** 用于确定应用游戏效果的目标 */
	UFUNCTION(BlueprintNativeEvent)
	void GetTargets(AGSCharacterBase* TargetingCharacter, AActor* TargetingActor, FGameplayEventData EventData, TArray<FGameplayAbilityTargetDataHandle>& OutTargetData, TArray<FHitResult>& OutHitResults, TArray<AActor*>& OutActors) const;
	virtual void GetTargets_Implementation(AGSCharacterBase* TargetingCharacter, AActor* TargetingActor, FGameplayEventData EventData, TArray<FGameplayAbilityTargetDataHandle>& OutTargetData, TArray<FHitResult>& OutHitResults, TArray<AActor*>& OutActors) const;
};

/** 简单的目标类型，使用能力拥有者作为目标 */
UCLASS(NotBlueprintable)
class GASSHOOTER_API UGSTargetType_UseOwner : public UGSTargetType
{
	GENERATED_BODY()

public:
	// 构造函数和重写
	UGSTargetType_UseOwner() {}

	/** 使用传入的事件数据 */
	virtual void GetTargets_Implementation(AGSCharacterBase* TargetingCharacter, AActor* TargetingActor, FGameplayEventData EventData, TArray<FGameplayAbilityTargetDataHandle>& OutTargetData, TArray<FHitResult>& OutHitResults, TArray<AActor*>& OutActors) const override;
};

/** 简单的目标类型，从事件数据中提取目标 */
UCLASS(NotBlueprintable)
class GASSHOOTER_API UGSTargetType_UseEventData : public UGSTargetType
{
	GENERATED_BODY()

public:
	// 构造函数和重写
	UGSTargetType_UseEventData() {}

	/** 使用传入的事件数据 */
	virtual void GetTargets_Implementation(AGSCharacterBase* TargetingCharacter, AActor* TargetingActor, FGameplayEventData EventData, TArray<FGameplayAbilityTargetDataHandle>& OutTargetData, TArray<FHitResult>& OutHitResults, TArray<AActor*>& OutActors) const override;
};