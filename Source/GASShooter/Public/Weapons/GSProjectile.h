// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GSProjectile.generated.h"

/**
 * 项目类基类 - 用于实现游戏中发射的投射物（如子弹、火箭等）
 * 继承自AActor，提供基础的投射物物理运动和碰撞检测功能
 */
UCLASS()
class GASSHOOTER_API AGSProjectile : public AActor
{
	GENERATED_BODY()
	
public: 	
	// 设置该Actor属性的默认值
	AGSProjectile();

protected:
	/** 
	 * 投射物移动组件 - 控制投射物的物理运动特性
	 * 如速度、加速度、重力影响、反弹行为等
	 * - BlueprintReadOnly: 蓝图中可读取但不可修改
	 * - VisibleAnywhere: 在编辑器中可见，任何地方都可查看
	 * - Category: "PBProjectile": 属性编辑器中的分类
	 */
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "PBProjectile")
	class UProjectileMovementComponent* ProjectileMovement;
};