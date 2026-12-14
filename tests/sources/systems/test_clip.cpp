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

#include "systems/test_clip.hpp"

namespace guillaume::systems::tests
{
	namespace
	{
		/**
		 * @brief Compare the scissor left on the engine with a rectangle.
		 */
		void expectScissor(const guillaume::tests::EngineMock &engine, float x,
						   float y, float width, float height)
		{
			EXPECT_FLOAT_EQ(engine.lastScissor.x, x);
			EXPECT_FLOAT_EQ(engine.lastScissor.y, y);
			EXPECT_FLOAT_EQ(engine.lastScissor.width, width);
			EXPECT_FLOAT_EQ(engine.lastScissor.height, height);
		}
	}	 // namespace

	TEST_F(TestClipSystem, OneEnabledClipSetsTheScissor)
	{
		const auto entity = createClipEntity(10.0f, 20.0f, 100.0f, 50.0f);

		_system.prepare();
		_system.update(entity);
		_system.cleanup();

		EXPECT_EQ(_engine.setScissorCallCount, 1u);
		expectScissor(_engine, 10.0f, 20.0f, 100.0f, 50.0f);
	}

	TEST_F(TestClipSystem, CleanupSetsTheScissorNotUpdate)
	{
		const auto entity = createClipEntity(10.0f, 20.0f, 100.0f, 50.0f);

		_system.prepare();
		_system.update(entity);

		// The pass collects the rectangles: update() leaves the engine alone.
		EXPECT_EQ(_engine.setScissorCallCount, 0u);

		_system.cleanup();

		EXPECT_EQ(_engine.setScissorCallCount, 1u);
		expectScissor(_engine, 10.0f, 20.0f, 100.0f, 50.0f);
	}

	TEST_F(TestClipSystem, NestedClipsSetTheIntersection)
	{
		const auto outer = createClipEntity(0.0f, 0.0f, 100.0f, 100.0f);
		const auto inner = createClipEntity(10.0f, 20.0f, 50.0f, 40.0f);

		_system.prepare();
		_system.update(outer);
		_system.update(inner);
		_system.cleanup();

		expectScissor(_engine, 10.0f, 20.0f, 50.0f, 40.0f);
	}

	TEST_F(TestClipSystem, IntersectionDoesNotDependOnVisitOrder)
	{
		const auto outer = createClipEntity(0.0f, 0.0f, 100.0f, 100.0f);
		const auto inner = createClipEntity(10.0f, 20.0f, 50.0f, 40.0f);

		// The inner clip is visited first: the last entity no longer wins.
		_system.prepare();
		_system.update(inner);
		_system.update(outer);
		_system.cleanup();

		expectScissor(_engine, 10.0f, 20.0f, 50.0f, 40.0f);
	}

	TEST_F(TestClipSystem, DisabledClipContributesNothingAndResetsItsRect)
	{
		const auto enabled	= createClipEntity(0.0f, 0.0f, 100.0f, 50.0f);
		const auto disabled = createClipEntity(10.0f, 10.0f, 20.0f, 20.0f);

		// Both clips are enabled for the first pass.
		_system.prepare();
		_system.update(enabled);
		_system.update(disabled);
		_system.cleanup();
		expectScissor(_engine, 10.0f, 10.0f, 20.0f, 20.0f);

		// The second clip is disabled: it contributes nothing and its own
		// rectangle is reset, instead of keeping the one of the first pass.
		_componentRegistry.getComponent<components::Clip>(disabled).setEnabled(
			false);
		_system.prepare();
		_system.update(enabled);
		_system.update(disabled);
		_system.cleanup();

		expectScissor(_engine, 0.0f, 0.0f, 100.0f, 50.0f);
		const auto &rect =
			_componentRegistry.getComponent<components::Clip>(disabled)
				.getRect();
		EXPECT_FLOAT_EQ(rect.x, 0.0f);
		EXPECT_FLOAT_EQ(rect.y, 0.0f);
		EXPECT_FLOAT_EQ(rect.width, 0.0f);
		EXPECT_FLOAT_EQ(rect.height, 0.0f);
	}

	TEST_F(TestClipSystem, NoEnabledClipLeavesTheScissorCleared)
	{
		const auto entity = createClipEntity(0.0f, 0.0f, 100.0f, 50.0f);
		_componentRegistry.getComponent<components::Clip>(entity).setEnabled(
			false);

		_system.prepare();
		_system.update(entity);
		_system.cleanup();

		// prepare() and cleanup() both clear: the frame's scissor is cleared.
		EXPECT_EQ(_engine.clearScissorCallCount, 2u);
		EXPECT_EQ(_engine.setScissorCallCount, 0u);
	}

	TEST_F(TestClipSystem, PoseChangedAfterPrepareIsReflected)
	{
		const auto entity = createClipEntity(0.0f, 0.0f, 100.0f, 50.0f);

		// The ordering systems::Layout -> systems::Clip relies on: the
		// Transform of the frame is written after prepare() and read here.
		_system.prepare();
		_componentRegistry.getComponent<components::Transform>(entity).setPose(
			utility::graphic::PoseF(
				utility::graphic::PositionF(30.0f, 40.0f, 0.0f),
				utility::graphic::OrientationF()));
		_system.update(entity);
		_system.cleanup();

		expectScissor(_engine, 30.0f, 40.0f, 100.0f, 50.0f);
	}

	TEST_F(TestClipSystem, ClipsThatDoNotOverlapGiveAnEmptyScissor)
	{
		const auto first  = createClipEntity(0.0f, 0.0f, 10.0f, 10.0f);
		const auto second = createClipEntity(100.0f, 100.0f, 10.0f, 10.0f);

		_system.prepare();
		_system.update(first);
		_system.update(second);
		_system.cleanup();

		// Sibling clips that do not nest are approximated by their
		// intersection: here it is empty and nothing is drawn.
		expectScissor(_engine, 100.0f, 100.0f, 0.0f, 0.0f);
	}

}	 // namespace guillaume::systems::tests
