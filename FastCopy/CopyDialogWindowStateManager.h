#pragma once
#include <winrt/Microsoft.UI.Xaml.Controls.h>

//Owns the states of SpeedGraphStates, DuplicateFilesStates and WindowSizeStates, as they depend on each other.
//The last state sent to each group is cached, so repeating it doesn't restart its storyboard
class CopyDialogWindowStateManager
{
	enum class State
	{
		None,
		HideDuplicateFiles,
		ShowDuplicateFiles,
		HideGraph,
		ShowGraph,
		NormalWindowSize,
		GraphWindowSize,
		OneDuplicateWindowSize,
		TwoDuplicatesWindowSize,
		ManyDuplicatesWindowSize
	};

	constexpr static wchar_t const* stateNames[]
	{
		L"", //None
		L"HideDuplicateFiles",
		L"ShowDuplicateFiles",
		L"HideGraph",
		L"ShowGraph",
		L"NormalWindowSize",
		L"GraphWindowSize",
		L"OneDuplicateWindowSize",
		L"TwoDuplicatesWindowSize",
		L"ManyDuplicatesWindowSize"
	};

	static_assert(std::size(stateNames) == static_cast<int>(State::ManyDuplicatesWindowSize) + 1);

	winrt::Microsoft::UI::Xaml::Controls::Control m_visualStateRoot{ nullptr };
	bool m_showGraphRequested{};
	State m_duplicateFilesState{};
	State m_speedGraphState{};
	State m_windowSizeState{};

	void goToStateIfChanged(State& current, State state);
public:
	void SetRoot(winrt::Microsoft::UI::Xaml::Controls::Control const& root);

	constexpr void ToggleShowGraph() noexcept
	{
		m_showGraphRequested = !m_showGraphRequested;
	}
	void Update(uint32_t duplicateCount, bool speedGraphLoaded);
};
