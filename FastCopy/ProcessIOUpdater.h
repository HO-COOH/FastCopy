#pragma once
#include <winrt/Microsoft.UI.Dispatching.h>
#include "ProcessIoCounter.h"

class ProcessIOUpdater
{
	ProcessIoCounter m_counter;
	winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer m_timer{ nullptr };
public:
	ProcessIOUpdater() = default;
	ProcessIOUpdater(ProcessIOUpdater const&) = delete;
	ProcessIOUpdater& operator=(ProcessIOUpdater const&) = delete;

	template<typename OnUpdate>
	void Start(auto duration, winrt::Microsoft::UI::Dispatching::DispatcherQueue const& dispatcherQueue, OnUpdate&& onUpdate)
	{
		m_counter.Update();
		m_timer = dispatcherQueue.CreateTimer();
		m_timer.Interval(duration);
		m_timer.Tick([this, onUpdate = std::forward<OnUpdate>(onUpdate)](auto&&...)
		{
			onUpdate(m_counter.Update());
		});
		m_timer.Start();
	}

	void Stop();
	~ProcessIOUpdater();
};
