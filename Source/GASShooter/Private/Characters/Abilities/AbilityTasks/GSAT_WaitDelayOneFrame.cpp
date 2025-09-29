// Copyright 2024 Dan Kestranek.


#include "Characters/Abilities/AbilityTasks/GSAT_WaitDelayOneFrame.h"
#include "TimerManager.h"

/**
 * UGSAT_WaitDelayOneFrame类的构造函数
 */
UGSAT_WaitDelayOneFrame::UGSAT_WaitDelayOneFrame(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

/**
 * 激活任务，设置下一帧回调
 */
void UGSAT_WaitDelayOneFrame::Activate()
{
	// 设置在下一帧调用OnDelayFinish方法
	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UGSAT_WaitDelayOneFrame::OnDelayFinish);
}

/**
 * 创建并初始化一个等待一帧的能力任务
 * 
 * @param OwningAbility 拥有此任务的能力
 * @return 新创建的能力任务实例
 */
UGSAT_WaitDelayOneFrame* UGSAT_WaitDelayOneFrame::WaitDelayOneFrame(UGameplayAbility* OwningAbility)
{
	UGSAT_WaitDelayOneFrame* MyObj = NewAbilityTask<UGSAT_WaitDelayOneFrame>(OwningAbility);
	return MyObj;
}

/**
 * 一帧延迟完成时的回调函数
 * 广播完成事件并结束任务
 */
void UGSAT_WaitDelayOneFrame::OnDelayFinish()
{
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		// 广播完成事件
		OnFinish.Broadcast();
	}
	EndTask();
}
