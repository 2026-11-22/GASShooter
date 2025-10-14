// Copyright 2024 Dan Kestranek.

// 包含必要的头文件
#include "Characters/Abilities/GSGameplayEffectTypes.h"

/**
 * FGSGameplayEffectContext类的网络序列化方法
 * 重写父类的NetSerialize方法以支持自定义游戏效果上下文的网络同步
 * 
 * @param Ar 存档对象，用于序列化/反序列化数据
 * @param Map 包映射对象，用于处理网络对象引用
 * @param bOutSuccess 输出参数，表示序列化是否成功
 * @return 序列化操作的结果
 */
bool FGSGameplayEffectContext::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	// 调用父类的NetSerialize方法序列化基础数据，同时序列化TargetData成员变量
	// 只有当父类序列化成功且TargetData序列化成功时，整个序列化操作才视为成功
	return Super::NetSerialize(Ar, Map, bOutSuccess) && TargetData.NetSerialize(Ar, Map, bOutSuccess);
}