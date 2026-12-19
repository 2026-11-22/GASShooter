// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"

// 获取当前Actor的网络角色（NetRole）并转换为FString格式
// 用法示例：在调试日志中输出当前Actor的网络角色
#define ACTOR_ROLE_FSTRING *(FindObject<UEnum>(nullptr, TEXT("/Script/Engine.ENetRole"), EFindObjectFlags::ExactClass)->GetNameStringByValue(GetLocalRole()))

// 获取指定Actor的网络角色（NetRole）并转换为FString格式
// 参数：Actor - 要查询网络角色的Actor实例
// 用法示例：在调试日志中输出其他Actor的网络角色
#define GET_ACTOR_ROLE_FSTRING(Actor) *(FindObject<UEnum>(nullptr, TEXT("/Script/Engine.ENetRole"), EFindObjectFlags::ExactClass)->GetNameStringByValue(Actor->GetLocalRole()))

// 定义自定义碰撞通道，用于游戏中不同类型对象的碰撞检测
// 能力系统碰撞通道 - 用于能力相关的碰撞检测
#define COLLISION_ABILITY						ECollisionChannel::ECC_GameTraceChannel1
// 投射物碰撞通道 - 用于子弹、火箭等投射物的碰撞检测
#define COLLISION_PROJECTILE					ECollisionChannel::ECC_GameTraceChannel2
// 能力重叠投射物碰撞通道 - 用于同时具有能力效果和重叠效果的投射物
#define COLLISION_ABILITYOVERLAPPROJECTILE		ECollisionChannel::ECC_GameTraceChannel3
// 拾取物碰撞通道 - 用于可拾取物品的碰撞检测
#define COLLISION_PICKUP						ECollisionChannel::ECC_GameTraceChannel4
// 可交互物体碰撞通道 - 用于可与玩家交互的物体的碰撞检测
#define COLLISION_INTERACTABLE					ECollisionChannel::ECC_GameTraceChannel5

// 游戏能力输入ID枚举，用于映射玩家输入到游戏功能
// 标记为BlueprintType以便在蓝图中使用
UENUM(BlueprintType)
enum class EGSAbilityInputID : uint8
{
	// 0 - 无输入
	None			UMETA(DisplayName = "None"),
	// 1 - 确认操作
	Confirm			UMETA(DisplayName = "Confirm"),
	// 2 - 取消操作
	Cancel			UMETA(DisplayName = "Cancel"),
	// 3 -  sprint操作
	Sprint			UMETA(DisplayName = "Sprint"),
	// 4 - 跳跃操作
	Jump			UMETA(DisplayName = "Jump"),
	// 5 - 主武器开火
	PrimaryFire		UMETA(DisplayName = "Primary Fire"),
	// 6 - 副武器开火
	SecondaryFire	UMETA(DisplayName = "Secondary Fire"),
	// 7 - 替代开火模式
	AlternateFire	UMETA(DisplayName = "Alternate Fire"),
	// 8 - 重新装弹
	Reload			UMETA(DisplayName = "Reload"),
	// 9 - 切换到下一个武器
	NextWeapon		UMETA(DisplayName = "Next Weapon"), 
	// 10 - 切换到上一个武器
	PrevWeapon		UMETA(DisplayName = "Previous Weapon"),
	// 11 - 与环境交互
	Interact		UMETA(DisplayName = "Interact")
};