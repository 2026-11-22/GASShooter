// Copyright 2024 Dan Kestranek.

#pragma once

#include "CoreMinimal.h"
#include "GameplayCueManager.h"
#include "GSGameplayCueManager.generated.h"

/**
 * GASShooter项目中自定义的GameplayCue管理器
 * 继承自引擎原生的UGameplayCueManager，主要用于控制游戏效果提示（GameplayCues）的资源加载行为
 */
UCLASS()
class GASSHOOTER_API UGSGameplayCueManager : public UGameplayCueManager
{
	GENERATED_BODY()
	
public:
	/**
	 * 控制GameplayCues是否应该异步加载运行时对象库
	 * 
	 * 重写此方法的目的是修改GameplayCues的加载策略：
	 * - 返回true（默认行为）：在地图启动时加载项目中所有的GameplayCue及其引用的所有资源
	 * - 返回false（当前设置）：采用按需加载策略，仅在第一次请求GameplayCue时才加载其资源
	 * 
	 * 按需加载的优势：
	 * 在大型游戏中，若地图未使用某些GameplayCues，默认加载方式可能会占用数百MB的RAM来存储未使用的资源
	 * 按需加载可以显著减少内存占用，提高性能
	 * 
	 * @return bool 是否应该异步加载运行时对象库，此处返回false表示采用按需加载策略
	 */
	virtual bool ShouldAsyncLoadRuntimeObjectLibraries() const override
	{
		//return true; // 默认行为：加载所有GameplayCue资源
		return false; // 当前设置：按需加载GameplayCue资源
	}
};