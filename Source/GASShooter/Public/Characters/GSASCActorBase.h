// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AbilitySystemInterface.h"
#include "GSASCActorBase.generated.h"

/**
 * 具有能力系统组件(AbilitySystemComponent)但不继承自ACharacter的基础AActor类
 * 用于为非角色类Actor提供GAS(Gameplay Ability System)功能支持
 */
UCLASS()
class GASSHOOTER_API AGSASCActorBase : public AActor, public IAbilitySystemInterface
{
	GENERATED_BODY()
	
public:	
	/**
	 * 设置此Actor属性的默认值
	 * 初始化能力系统组件等基础属性
	 */
	AGSASCActorBase();

	/**
	 * 实现IAbilitySystemInterface接口的核心方法
	 * 提供对此Actor能力系统组件的访问
	 * 
	 * @return 返回此Actor的能力系统组件指针
	 */
	virtual class UAbilitySystemComponent* GetAbilitySystemComponent() const override;

protected:
	/**
	 * 角色的能力系统组件，负责处理能力、属性和效果
	 * 子类可以通过此组件授予能力、应用游戏效果等
	 */
	UPROPERTY()
	class UGSAbilitySystemComponent* AbilitySystemComponent;

	/**
	 * 当游戏开始或Actor被生成时调用
	 * 可在此处初始化额外的能力系统相关设置
	 */
	virtual void BeginPlay() override;
};