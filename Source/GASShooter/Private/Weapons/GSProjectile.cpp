// Copyright 2024 Dan Kestranek.

#include "Weapons/GSProjectile.h"
#include "GameFramework/ProjectileMovementComponent.h"

// Sets default values
// 构造函数：初始化AGSProjectile类的默认属性
AGSProjectile::AGSProjectile()
{
	// 禁用Actor的Tick更新以提高性能
	// 由于投射物通常使用物理引擎或内置移动组件，无需每帧更新
	PrimaryActorTick.bCanEverTick = false;

	// 创建投射物移动组件
	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(FName("ProjectileMovement"));
	// 设置投射物不受重力影响（适用于子弹等飞行物）
	ProjectileMovement->ProjectileGravityScale = 0;
	// 设置投射物的初始速度为7000单位/秒
	ProjectileMovement->InitialSpeed = 7000.0f;

	// 启用网络复制，确保投射物在多人游戏中正确同步
	bReplicates = true;

	// 临时设置网络更新频率为100Hz
	// TODO：根据实际游戏需求调整为更合适的值，过高的更新频率可能增加网络负载
	SetNetUpdateFrequency(100.0f);
}