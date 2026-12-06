#pragma once
#include <winrt/base.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <VectorBase.hpp>
#include <concepts>
#include <type_traits>
#include <utility>
#include <vector>

//Base providing IObservableVector<ProjectedElementType> on top of VectorBase<ProjectedElementType, ElementType>.
//The WinRT mutators call VectorBase's, then raise VectorChanged. Event args are only created when VectorChanged has handlers.
//
//When ProjectedElementType is a WinRT class or interface other than IInspectable, it also provides the members of
//IObservableVector<IInspectable>, IVector<IInspectable>, IVectorView<IInspectable> and IIterable<IInspectable>, like
//winrt::single_threaded_observable_vector does. XAML controls taking an `Object` ItemsSource (ItemsRepeater, ItemsControl)
//only look for those. First() and GetView() then return a proxy that converts to the typed or the IInspectable interface.
//
//The derived type lists the interfaces in winrt::implements, for example:
//  struct FooList : winrt::implements<FooList,
//      IObservableVector<Foo>, IVector<Foo>, IVectorView<Foo>, IIterable<Foo>,
//      IObservableVector<IInspectable>, IVector<IInspectable>, IVectorView<IInspectable>, IIterable<IInspectable>>,
//      ObservableVectorBase<Foo, winrt::com_ptr<implementation::Foo>>
//  {};
//
//C++ code holding the implementation type can
//  - read m_data directly,
//  - Append/InsertAt/SetAt an ElementType (e.g. the com_ptr from make_self), skipping the conversion from ProjectedElementType,
//  - change m_data directly, then call raise_vector_changed() (e.g. once with CollectionChange::Reset after a batch).
//Convert the proxy from First() or GetView() to an interface right away, it holds a reference to the vector.
//
//Like VectorBase, it is not thread safe. Use it on one thread, normally the UI thread.
template <typename ProjectedElementType, typename ElementType = ProjectedElementType>
class ObservableVectorBase : public VectorBase<ProjectedElementType, ElementType>
{
	static constexpr bool has_inspectable_interfaces =
		!std::same_as<ProjectedElementType, winrt::Windows::Foundation::IInspectable> &&
		std::derived_from<ProjectedElementType, winrt::Windows::Foundation::IInspectable>;

	//Only when ElementType differs from ProjectedElementType, else the VectorBase overloads already take it
	template <typename T>
	static constexpr bool is_element_argument =
		!std::same_as<ProjectedElementType, ElementType> && std::same_as<std::remove_cvref_t<T>, ElementType>;

	struct VectorChangedEventArgs : winrt::implements<
		VectorChangedEventArgs,
		winrt::Windows::Foundation::Collections::IVectorChangedEventArgs,
		winrt::no_weak_ref
	>
	{
		VectorChangedEventArgs(winrt::Windows::Foundation::Collections::CollectionChange change, uint32_t index) noexcept :
			m_change{ change }, m_index{ index }
		{
		}

		winrt::Windows::Foundation::Collections::CollectionChange CollectionChange() const noexcept
		{
			return m_change;
		}

		uint32_t Index() const noexcept
		{
			return m_index;
		}

	private:
		winrt::Windows::Foundation::Collections::CollectionChange const m_change;
		uint32_t const m_index;
	};

	template <typename Derived>
	struct FirstResult
	{
		Derived& self;

		operator winrt::Windows::Foundation::Collections::IIterator<ProjectedElementType>() const
		{
			return self.VectorBase<ProjectedElementType, ElementType>::First();
		}

		operator winrt::Windows::Foundation::Collections::IIterator<winrt::Windows::Foundation::IInspectable>() const
		{
			return winrt::make<Iterator<Derived, winrt::Windows::Foundation::IInspectable>>(self.get_strong());
		}
	};

	template <typename Derived>
	struct GetViewResult
	{
		Derived& self;

		operator winrt::Windows::Foundation::Collections::IVectorView<ProjectedElementType>() const
		{
			return self.VectorBase<ProjectedElementType, ElementType>::GetView();
		}

		operator winrt::Windows::Foundation::Collections::IVectorView<winrt::Windows::Foundation::IInspectable>() const
		{
			if constexpr (std::convertible_to<Derived&, winrt::Windows::Foundation::Collections::IVectorView<winrt::Windows::Foundation::IInspectable>>)
				return self;
			else
				return winrt::make<VectorView<Derived, winrt::Windows::Foundation::IInspectable>>(self.get_strong());
		}
	};

public:
	using VectorBase<ProjectedElementType, ElementType>::IndexOf;
	using VectorBase<ProjectedElementType, ElementType>::GetMany;

	//Raises VectorChanged on the typed and, if any, the IInspectable handlers, sharing one event args object
	template <typename Derived>
	void raise_vector_changed(this Derived& self, winrt::Windows::Foundation::Collections::CollectionChange change, uint32_t index)
	{
		//A derived type may implement only the typed interfaces, then nothing can register an IInspectable handler
		constexpr bool implementsInspectable = has_inspectable_interfaces &&
			std::is_convertible_v<Derived&, winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable>>;

		ObservableVectorBase& base = self;
		bool const hasTypedHandlers = static_cast<bool>(base.m_changed);
		bool hasInspectableHandlers = false;
		if constexpr (implementsInspectable)
			hasInspectableHandlers = static_cast<bool>(base.m_inspectableChanged);
		if (!hasTypedHandlers && !hasInspectableHandlers)
			return;

		winrt::Windows::Foundation::Collections::IVectorChangedEventArgs const args = winrt::make<VectorChangedEventArgs>(change, index);
		//Binding the sender to a const& uses the implementation's non-owning producer_ref, so no AddRef
		if (hasTypedHandlers)
			base.m_changed(static_cast<winrt::Windows::Foundation::Collections::IObservableVector<ProjectedElementType> const&>(self), args);
		if constexpr (implementsInspectable)
		{
			if (hasInspectableHandlers)
				base.m_inspectableChanged(static_cast<winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> const&>(self), args);
		}
	}

#pragma region IObservableVector
	winrt::event_token VectorChanged(winrt::Windows::Foundation::Collections::VectorChangedEventHandler<ProjectedElementType> const& handler)
	{
		return m_changed.add(handler);
	}

	//Template so a lambda passed from C++ only matches the typed overload above
	template <std::same_as<winrt::Windows::Foundation::Collections::VectorChangedEventHandler<winrt::Windows::Foundation::IInspectable>> Handler>
		requires has_inspectable_interfaces
	winrt::event_token VectorChanged(Handler const& handler)
	{
		return m_inspectableChanged.add(handler);
	}

	//Both interfaces remove through this one member, so try both events. Tokens are unique across them, as they are the delegates' addresses
	void VectorChanged(winrt::event_token const& token)
	{
		m_changed.remove(token);
		if constexpr (has_inspectable_interfaces)
			m_inspectableChanged.remove(token);
	}
#pragma endregion

#pragma region IIterable
	template <typename Derived>
	auto First(this Derived& self)
	{
		if constexpr (has_inspectable_interfaces)
			return FirstResult<Derived>{ self };
		else
			return self.VectorBase<ProjectedElementType, ElementType>::First();
	}
#pragma endregion

#pragma region IVector
	template <typename Derived>
	auto GetView(this Derived& self)
	{
		if constexpr (has_inspectable_interfaces)
			return GetViewResult<Derived>{ self };
		else
			return self.VectorBase<ProjectedElementType, ElementType>::GetView();
	}

	void SetAt(this auto& self, uint32_t index, ProjectedElementType const& value)
	{
		self.VectorBase<ProjectedElementType, ElementType>::SetAt(index, value);
		self.raise_vector_changed(winrt::Windows::Foundation::Collections::CollectionChange::ItemChanged, index);
	}

	void InsertAt(this auto& self, uint32_t index, ProjectedElementType const& value)
	{
		self.VectorBase<ProjectedElementType, ElementType>::InsertAt(index, value);
		self.raise_vector_changed(winrt::Windows::Foundation::Collections::CollectionChange::ItemInserted, index);
	}

	void RemoveAt(this auto& self, uint32_t index)
	{
		self.VectorBase<ProjectedElementType, ElementType>::RemoveAt(index);
		self.raise_vector_changed(winrt::Windows::Foundation::Collections::CollectionChange::ItemRemoved, index);
	}

	void Append(this auto& self, ProjectedElementType const& value)
	{
		self.VectorBase<ProjectedElementType, ElementType>::Append(value);
		self.raise_vector_changed(winrt::Windows::Foundation::Collections::CollectionChange::ItemInserted, self.Size() - 1);
	}

	void RemoveAtEnd(this auto& self)
	{
		self.VectorBase<ProjectedElementType, ElementType>::RemoveAtEnd();
		self.raise_vector_changed(winrt::Windows::Foundation::Collections::CollectionChange::ItemRemoved, self.Size());
	}

	void Clear(this auto& self)
	{
		self.VectorBase<ProjectedElementType, ElementType>::Clear();
		self.raise_vector_changed(winrt::Windows::Foundation::Collections::CollectionChange::Reset, 0);
	}

	void ReplaceAll(this auto& self, winrt::array_view<ProjectedElementType const> items)
	{
		self.VectorBase<ProjectedElementType, ElementType>::ReplaceAll(items);
		self.raise_vector_changed(winrt::Windows::Foundation::Collections::CollectionChange::Reset, 0);
	}
#pragma endregion

#pragma region ElementType overloads for C++ callers
	template <typename Element>
		requires is_element_argument<Element>
	void SetAt(this auto& self, uint32_t index, Element&& value)
	{
		if (index >= self.m_data.size())
			throw winrt::hresult_out_of_bounds();
		self.m_data[index] = std::forward<Element>(value);
		self.raise_vector_changed(winrt::Windows::Foundation::Collections::CollectionChange::ItemChanged, index);
	}

	template <typename Element>
		requires is_element_argument<Element>
	void InsertAt(this auto& self, uint32_t index, Element&& value)
	{
		if (index > self.m_data.size())
			throw winrt::hresult_out_of_bounds();
		self.m_data.insert(self.m_data.begin() + index, std::forward<Element>(value));
		self.raise_vector_changed(winrt::Windows::Foundation::Collections::CollectionChange::ItemInserted, index);
	}

	template <typename Element>
		requires is_element_argument<Element>
	void Append(this auto& self, Element&& value)
	{
		self.m_data.push_back(std::forward<Element>(value));
		self.raise_vector_changed(winrt::Windows::Foundation::Collections::CollectionChange::ItemInserted, self.Size() - 1);
	}
#pragma endregion

#pragma region IVector<IInspectable>, IVectorView<IInspectable>
	//Members whose signature is the same as the typed ones (Size, GetAt, RemoveAt, RemoveAtEnd, Clear) serve both.
	//GetAt works because ProjectedElementType derives from IInspectable.
	//These are templates constrained to exactly IInspectable, so a typed argument or nullptr never picks them.

	template <std::same_as<winrt::Windows::Foundation::IInspectable> Inspectable>
		requires has_inspectable_interfaces
	bool IndexOf(this auto const& self, Inspectable const& value, uint32_t& index)
	{
		if (!value)
			return self.IndexOf(ProjectedElementType{ nullptr }, index);
		if (auto const typed = value.template try_as<ProjectedElementType>())
			return self.IndexOf(typed, index);
		index = 0;
		return false;
	}

	template <typename Derived, std::same_as<winrt::Windows::Foundation::IInspectable> Inspectable>
		requires has_inspectable_interfaces
	uint32_t GetMany(this Derived const& self, uint32_t startIndex, winrt::array_view<Inspectable> items)
	{
		if (startIndex >= self.m_data.size())
			return 0;
		auto const available = static_cast<uint32_t>(self.m_data.size()) - startIndex;
		auto const count = (std::min)(available, static_cast<uint32_t>(items.size()));
		for (uint32_t i = 0; i < count; ++i)
			items[i] = Derived::to_projected(self.m_data[startIndex + i]);
		return count;
	}

	template <std::same_as<winrt::Windows::Foundation::IInspectable> Inspectable>
		requires has_inspectable_interfaces
	void SetAt(this auto& self, uint32_t index, Inspectable const& value)
	{
		self.SetAt(index, value.template as<ProjectedElementType>());
	}

	template <std::same_as<winrt::Windows::Foundation::IInspectable> Inspectable>
		requires has_inspectable_interfaces
	void InsertAt(this auto& self, uint32_t index, Inspectable const& value)
	{
		self.InsertAt(index, value.template as<ProjectedElementType>());
	}

	template <std::same_as<winrt::Windows::Foundation::IInspectable> Inspectable>
		requires has_inspectable_interfaces
	void Append(this auto& self, Inspectable const& value)
	{
		self.Append(value.template as<ProjectedElementType>());
	}

	//Converts every item before touching m_data, so a failed cast leaves the vector unchanged
	template <typename Derived, std::same_as<winrt::Windows::Foundation::IInspectable> Inspectable>
		requires has_inspectable_interfaces
	void ReplaceAll(this Derived& self, winrt::array_view<Inspectable const> items)
	{
		std::vector<ElementType> data;
		data.reserve(items.size());
		for (auto const& item : items)
			data.push_back(Derived::to_stored(item.template as<ProjectedElementType>()));
		self.m_data = std::move(data);
		self.raise_vector_changed(winrt::Windows::Foundation::Collections::CollectionChange::Reset, 0);
	}
#pragma endregion

private:
	winrt::event<winrt::Windows::Foundation::Collections::VectorChangedEventHandler<ProjectedElementType>> m_changed;
	//Handlers added through IObservableVector<IInspectable>. ItemsRepeater (InspectingDataSource) subscribes here, never to m_changed.
	//Kept apart from m_changed so raising needs no QueryInterface for the sender. Unused without has_inspectable_interfaces
	winrt::event<winrt::Windows::Foundation::Collections::VectorChangedEventHandler<winrt::Windows::Foundation::IInspectable>> m_inspectableChanged;
};
