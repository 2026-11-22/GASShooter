// Copyright 2024 Dan Kestranek.

#pragma once

#include "GameplayEffectTypes.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "GSGameplayEffectTypes.generated.h"

/**
 * 自定义游戏效果上下文数据结构
 * 继承自引擎原生的FGameplayEffectContext，用于存储效果执行过程中的相关数据
 * 
 * 此类扩展了基础的游戏效果上下文，增加了对目标数据(TargetData)的管理能力
 * 适用于需要在效果执行过程中传递和处理目标信息的场景
 */
USTRUCT()
struct GASSHOOTER_API FGSGameplayEffectContext : public FGameplayEffectContext
{
	GENERATED_USTRUCT_BODY()

public:
	/**
	 * 获取存储在效果上下文中的目标数据
	 * 
	 * @return FGameplayAbilityTargetDataHandle 包含目标信息的句柄，用于访问和操作目标数据
	 */
	virtual FGameplayAbilityTargetDataHandle GetTargetData()
	{
		return TargetData;
	}

	/**
	 * 向效果上下文中添加目标数据
	 * 
	 * @param TargetDataHandle 要添加的目标数据句柄，其中包含了需要处理的目标信息
	 */
	virtual void AddTargetData(const FGameplayAbilityTargetDataHandle& TargetDataHandle)
	{
		TargetData.Append(TargetDataHandle);
	}

	/**
	 * FGameplayEffectContext子类必须重写的函数组
	 */

	/**
	 * 获取此结构体的脚本结构指针，用于反射系统
	 * 
	 * @return UScriptStruct* 指向此结构体的UScriptStruct实例
	 */
	virtual UScriptStruct* GetScriptStruct() const override
	{
		return FGSGameplayEffectContext::StaticStruct();
	}

	/**
	 * 创建此效果上下文的副本，用于效果复制和网络传输
	 * 
	 * @return FGSGameplayEffectContext* 新创建的效果上下文副本，包含了原上下文的所有数据
	 */
	virtual FGSGameplayEffectContext* Duplicate() const override
	{
		FGSGameplayEffectContext* NewContext = new FGSGameplayEffectContext();
		*NewContext = *this; // 复制基本数据
		NewContext->AddActors(Actors); // 复制关联的Actor
		if (GetHitResult())
		{
			// 对命中结果进行深拷贝
			NewContext->AddHitResult(*GetHitResult(), true);
		}
		// 对TargetData进行浅拷贝，这样处理是否合适？
		NewContext->TargetData.Append(TargetData);
		return NewContext;
	}

	/**
	 * 网络序列化函数，用于在网络上传输此结构体
	 * 
	 * @param Ar 序列化归档，用于读写数据
	 * @param Map 包映射，用于网络资源解析
	 * @param bOutSuccess 输出参数，表示序列化是否成功
	 * @return bool 序列化操作是否成功
	 */
	virtual bool NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess) override;

protected:
	/**
	 * 存储效果的目标数据句柄
	 * 用于在效果执行过程中传递和管理目标信息
	 */
	FGameplayAbilityTargetDataHandle TargetData;
};

/**
 * 自定义结构体操作类型特征模板特化
 * 为FGSGameplayEffectContext结构体定义特殊的操作行为
 */
template<>
struct TStructOpsTypeTraits<FGSGameplayEffectContext> : public TStructOpsTypeTraitsBase2<FGSGameplayEffectContext>
{
	enum
	{
		WithNetSerializer = true, // 启用网络序列化支持
		WithCopy = true		// 启用复制功能，确保TSharedPtr<FHitResult>数据能够正确复制
	};
};