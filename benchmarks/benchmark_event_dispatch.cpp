/*
 Copyright (c) 2026 ETIB Corporation

 Permission is hereby granted, free of charge, to any person obtaining a copy of
 this software and associated documentation files (the "Software"), to deal in
 the Software without restriction, including without limitation the rights to
 use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
 of the Software, and to permit persons to whom the Software is furnished to do
 so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all
 copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 SOFTWARE.
 */

// Event dispatch cost, with the number of allocations per event.
//
// The bus takes events as std::shared_ptr<utility::event::Event>, so the
// input path both allocates (the event and its control block) and copies
// the pointer once per listener. These benchmarks separate the two:
//
// - PublishPreMade*: the event is built once, outside the timed loop, so
//   only the lookup, the pointer copies and the listener calls are timed.
// - CreateAndPublish*: the event is created with std::make_shared inside
//   the loop, which is what the engine does for a polled input.
// - CreateDestroy*: std::make_shared and destruction alone, to attribute
//   the allocation cost.
//
// All of them report the allocations performed during the timed loop, so
// "allocations/event" says whether an event pool could remove real work.
//
// The counts come from the replaced global operator new/delete below. They
// are only meaningful single-threaded: do not add ->Threads(N) to these
// benchmarks.

#include <benchmark/benchmark.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <new>

#if defined(_MSC_VER)
	#include <malloc.h>
#endif

#include <guillaume/event/event_bus.hpp>

#include <utility/event/event.hpp>
#include <utility/event/mouse_button_event.hpp>
#include <utility/event/mouse_motion_event.hpp>

namespace
{
	/// Allocations made through the replaced global operator new.
	std::atomic<std::size_t> allocationCount { 0 };
}	 // namespace

void *operator new(std::size_t size)
{
	allocationCount.fetch_add(1, std::memory_order_relaxed);
	if (void *pointer = std::malloc(size == 0 ? 1 : size)) {
		return pointer;
	}
	throw std::bad_alloc();
}

void *operator new[](std::size_t size)
{
	allocationCount.fetch_add(1, std::memory_order_relaxed);
	if (void *pointer = std::malloc(size == 0 ? 1 : size)) {
		return pointer;
	}
	throw std::bad_alloc();
}

void *operator new(std::size_t size, std::align_val_t alignment)
{
	allocationCount.fetch_add(1, std::memory_order_relaxed);
#if defined(_MSC_VER)
	void *pointer = _aligned_malloc(size == 0 ? 1 : size,
									static_cast<std::size_t>(alignment));
	if (!pointer) {
		throw std::bad_alloc();
	}
	return pointer;
#else
	void *pointer = nullptr;
	if (::posix_memalign(&pointer, static_cast<std::size_t>(alignment),
						 size == 0 ? 1 : size)
		!= 0) {
		throw std::bad_alloc();
	}
	return pointer;
#endif
}

void *operator new[](std::size_t size, std::align_val_t alignment)
{
	return ::operator new(size, alignment);
}

void operator delete(void *pointer) noexcept
{
	std::free(pointer);
}

void operator delete[](void *pointer) noexcept
{
	std::free(pointer);
}

void operator delete(void *pointer, std::size_t) noexcept
{
	std::free(pointer);
}

void operator delete[](void *pointer, std::size_t) noexcept
{
	std::free(pointer);
}

void operator delete(void *pointer, std::align_val_t) noexcept
{
#if defined(_MSC_VER)
	_aligned_free(pointer);
#else
	std::free(pointer);
#endif
}

void operator delete[](void *pointer, std::align_val_t alignment) noexcept
{
	::operator delete(pointer, alignment);
}

namespace
{

	std::size_t readAllocationCount(void) noexcept
	{
		return allocationCount.load(std::memory_order_relaxed);
	}

	/// A listener that touches its event, as an input system would.
	void touchEvent(std::shared_ptr<utility::event::Event> event)
	{
		benchmark::DoNotOptimize(event);
	}

	/**
	 * @brief Subscribe the requested number of listeners to one event type.
	 * @param bus The bus to subscribe to.
	 * @param listeners The number of listeners; zero leaves the bus empty.
	 */
	template<typename EventType>
	void subscribeListeners(guillaume::event::EventBus &bus,
							const std::int64_t listeners)
	{
		for (std::int64_t index = 0; index < listeners; ++index) {
			bus.subscribe<EventType>(&touchEvent);
		}
	}

	/**
	 * @brief Report the allocations measured during the timed loop.
	 * @param state The benchmark state.
	 * @param allocations The allocations performed since the snapshot.
	 */
	void reportAllocations(benchmark::State &state,
						   const std::size_t allocations)
	{
		const auto iterations		  = static_cast<double>(state.iterations());
		state.counters["allocations"] = static_cast<double>(allocations);
		state.counters["allocations/event"] = iterations == 0.0
			? 0.0
			: static_cast<double>(allocations) / iterations;
	}

	/**
	 * @brief Time publishing an event built before the loop.
	 *
	 * The event is cached in the caller's hand; each publish copies the
	 * shared pointer once for the parameter and once per listener.
	 */
	template<typename EventType> void publishPreMade(benchmark::State &state)
	{
		guillaume::event::EventBus bus;
		subscribeListeners<EventType>(bus, state.range(0));
		const std::shared_ptr<utility::event::Event> event =
			std::make_shared<EventType>();

		const std::size_t allocationsBefore = readAllocationCount();
		for (auto _: state) {
			bus.publish(event);
		}
		const std::size_t allocations =
			readAllocationCount() - allocationsBefore;
		state.SetItemsProcessed(state.iterations());
		reportAllocations(state, allocations);
	}

	/**
	 * @brief Time creating an event with std::make_shared, then publishing.
	 */
	template<typename EventType> void createAndPublish(benchmark::State &state)
	{
		guillaume::event::EventBus bus;
		subscribeListeners<EventType>(bus, state.range(0));

		const std::size_t allocationsBefore = readAllocationCount();
		for (auto _: state) {
			bus.publish(std::make_shared<EventType>());
		}
		const std::size_t allocations =
			readAllocationCount() - allocationsBefore;
		state.SetItemsProcessed(state.iterations());
		reportAllocations(state, allocations);
	}

	/**
	 * @brief Time creating and destroying an event, without publishing it.
	 *
	 * This isolates the cost an event pool would remove.
	 */
	template<typename EventType> void createAndDestroy(benchmark::State &state)
	{
		const std::size_t allocationsBefore = readAllocationCount();
		for (auto _: state) {
			auto event = std::make_shared<EventType>();
			benchmark::DoNotOptimize(event);
		}
		const std::size_t allocations =
			readAllocationCount() - allocationsBefore;
		state.SetItemsProcessed(state.iterations());
		reportAllocations(state, allocations);
	}

	void BM_PublishPreMadeMouseMotion(benchmark::State &state)
	{
		publishPreMade<utility::event::MouseMotionEvent>(state);
	}
	BENCHMARK(BM_PublishPreMadeMouseMotion)
		->ArgName("listeners")
		->Arg(0)
		->Arg(1)
		->Arg(2)
		->Arg(4)
		->Unit(benchmark::kNanosecond);

	void BM_PublishPreMadeMouseButton(benchmark::State &state)
	{
		publishPreMade<utility::event::MouseButtonEvent>(state);
	}
	BENCHMARK(BM_PublishPreMadeMouseButton)
		->ArgName("listeners")
		->Arg(0)
		->Arg(1)
		->Arg(2)
		->Arg(4)
		->Unit(benchmark::kNanosecond);

	void BM_CreateAndPublishMouseMotion(benchmark::State &state)
	{
		createAndPublish<utility::event::MouseMotionEvent>(state);
	}
	BENCHMARK(BM_CreateAndPublishMouseMotion)
		->ArgName("listeners")
		->Arg(0)
		->Arg(1)
		->Arg(2)
		->Arg(4)
		->Unit(benchmark::kNanosecond);

	void BM_CreateAndPublishMouseButton(benchmark::State &state)
	{
		createAndPublish<utility::event::MouseButtonEvent>(state);
	}
	BENCHMARK(BM_CreateAndPublishMouseButton)
		->ArgName("listeners")
		->Arg(0)
		->Arg(1)
		->Arg(2)
		->Arg(4)
		->Unit(benchmark::kNanosecond);

	void BM_CreateDestroyMouseMotion(benchmark::State &state)
	{
		createAndDestroy<utility::event::MouseMotionEvent>(state);
	}
	BENCHMARK(BM_CreateDestroyMouseMotion)->Unit(benchmark::kNanosecond);

	void BM_CreateDestroyMouseButton(benchmark::State &state)
	{
		createAndDestroy<utility::event::MouseButtonEvent>(state);
	}
	BENCHMARK(BM_CreateDestroyMouseButton)->Unit(benchmark::kNanosecond);

}	 // namespace
