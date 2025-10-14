// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GSFloatingStatusBarWidget.generated.h"

/**
 * 浮动状态条组件基类
 * 用于在游戏中显示角色头顶或附近的状态信息（如生命值、魔力值、护盾值等）
 */
UCLASS()
class GASSHOOTER_API UGSFloatingStatusBarWidget : public UUserWidget
{
	GENERATED_BODY()
    
public:
	/**
	 * 拥有此状态条的角色引用
	 * 蓝图中只读
	 */
	UPROPERTY(BlueprintReadOnly)
	class AGSCharacterBase* OwningCharacter;

	/**
	 * 设置生命值百分比
	 * 蓝图可实现的事件，用于更新生命值条的显示
	 * 
	 * @param HealthPercentage 生命值百分比 (0.0-1.0)
	 */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void SetHealthPercentage(float HealthPercentage);

	/**
	 * 设置魔力值百分比
	 * 蓝图可实现的事件，用于更新魔力值条的显示
	 * 
	 * @param ManaPercentage 魔力值百分比 (0.0-1.0)
	 */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void SetManaPercentage(float ManaPercentage);

	/**
	 * 设置护盾值百分比
	 * 蓝图可实现的事件，用于更新护盾值条的显示
	 * 
	 * @param ShieldPercentage 护盾值百分比 (0.0-1.0)
	 */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void SetShieldPercentage(float ShieldPercentage);

	/**
	 * 设置角色名称
	 * 蓝图可实现的事件，用于更新状态条上显示的角色名称
	 * 
	 * @param NewName 要显示的角色名称
	 */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void SetCharacterName(const FText& NewName);
};