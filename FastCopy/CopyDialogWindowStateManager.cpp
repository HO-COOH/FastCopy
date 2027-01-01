#include "pch.h"
#include "CopyDialogWindowStateManager.h"

void CopyDialogWindowStateManager::SetRoot(winrt::Microsoft::UI::Xaml::Controls::Control const& root)
{
	m_visualStateRoot = root;
}

void CopyDialogWindowStateManager::Update(uint32_t duplicateCount, bool speedGraphLoaded)
{
	goToStateIfChanged(
		m_duplicateFilesState,
		duplicateCount == 0 ? State::HideDuplicateFiles : State::ShowDuplicateFiles
	);

	//HideGraph targets SpeedGraph, which would realize its x:Load only to hide it
	auto const showGraph = m_showGraphRequested && duplicateCount == 0;
	if (showGraph || speedGraphLoaded)
		goToStateIfChanged(m_speedGraphState, showGraph ? State::ShowGraph : State::HideGraph);

	constexpr State duplicateWindowSizeStates[]
	{
		State::OneDuplicateWindowSize,
		State::TwoDuplicatesWindowSize,
		State::ManyDuplicatesWindowSize
	};
	auto const windowSizeState =
		duplicateCount != 0 ?
			duplicateWindowSizeStates[(std::min<size_t>)(duplicateCount, std::size(duplicateWindowSizeStates)) - 1] :
		showGraph ?
			State::GraphWindowSize :
			State::NormalWindowSize;
	goToStateIfChanged(m_windowSizeState, windowSizeState);
}

void CopyDialogWindowStateManager::goToStateIfChanged(State& current, State state)
{
	if (std::exchange(current, state) == state)
		return;

	winrt::Microsoft::UI::Xaml::VisualStateManager::GoToState(
		m_visualStateRoot,
		stateNames[static_cast<size_t>(state)],
		false
	);
}
