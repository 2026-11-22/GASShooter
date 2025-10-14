// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "GameplayTagContainer.h"
#include "GSDamageTextWidgetComponent.generated.h"

/**
 * 用于显示角色受到伤害时的浮动伤害数字组件
 * 扩展自WidgetComponent，提供了设置伤害文本和标签的接口
 */
UCLASS()
class GASSHOOTER_API UGSDamageTextWidgetComponent : public UWidgetComponent
{
	GENERATED_BODY()
    
public:
	/**
	 * 设置伤害文本信息
	 * 蓝图可实现的事件，用于更新显示的伤害数值和样式
	 * 
	 * @param Damage 要显示的伤害数值
	 * @param Tags 与伤害相关的游戏标签容器，可用于控制伤害文本的样式（如暴击、元素伤害类型等）
	 */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void SetDamageText(float Damage, const FGameplayTagContainer& Tags);
};