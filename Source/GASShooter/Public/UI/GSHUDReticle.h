// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GSHUDReticle.generated.h"

/**
 * 玩家HUD上的准星组件基类
 * 可被武器、技能等系统动态修改
 */
UCLASS()
class GASSHOOTER_API UGSHUDReticle : public UUserWidget
{
	GENERATED_BODY()
    
public:
	/**
	 * 设置准星颜色
	 * 这本质上是一个接口，所有在蓝图中的子类都需要实现此函数
	 * 
	 * @param Color 要设置的线性颜色值，用于改变准星显示颜色
	 */
	// Essentially an interface that all child classes in Blueprint will have to fill out
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void SetColor(FLinearColor Color);
};