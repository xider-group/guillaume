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
#include "systems/test_layout.hpp"

#include <guillaume/components/layout.hpp>
#include <guillaume/components/scrollable.hpp>
#include <guillaume/components/transform.hpp>

namespace guillaume::systems::tests
{
	namespace
	{
		/**
		 * @brief Give a container a scrollable content offset.
		 */
		void setScrollOffset(ecs::ComponentRegistry &registry,
							 const ecs::Entity::Identifier &container, float x,
							 float y)
		{
			registry.addComponent<components::Scrollable>(container)
				.setContentOffset(utility::math::Vector2F({ x, y }));
		}
	}	 // namespace

	// #178: the content offset moves the children of a column upwards.
	TEST_F(TestLayoutSystem, VerticalContainerMovesTheChildrenUpByTheOffset)
	{
		const auto container =
			createContainer(components::Layout::Axis::Vertical);
		const auto first  = addChild(container, 10.0f, 10.0f);
		const auto second = addChild(container, 10.0f, 10.0f);

		_system.update(container);
		const auto firstBase  = positionOf(first);
		const auto secondBase = positionOf(second);

		setScrollOffset(_registry, container, 0.0f, 20.0f);
		_system.update(container);

		// Content scrolled down by 20 shows the children 20 higher; y is
		// up in the plane of the container.
		EXPECT_FLOAT_EQ(positionOf(first).getY(), firstBase.getY() + 20.0f);
		EXPECT_FLOAT_EQ(positionOf(second).getY(), secondBase.getY() + 20.0f);
		EXPECT_FLOAT_EQ(positionOf(first).getX(), firstBase.getX());
	}

	// #178: the content offset moves the children of a row leftwards.
	TEST_F(TestLayoutSystem, HorizontalContainerMovesTheChildrenLeftByTheOffset)
	{
		const auto container =
			createContainer(components::Layout::Axis::Horizontal);
		const auto first  = addChild(container, 10.0f, 10.0f);
		const auto second = addChild(container, 10.0f, 10.0f);

		_system.update(container);
		const auto firstBase  = positionOf(first);
		const auto secondBase = positionOf(second);

		setScrollOffset(_registry, container, 20.0f, 0.0f);
		_system.update(container);

		// Content scrolled right by 20 shows the children 20 further left.
		EXPECT_FLOAT_EQ(positionOf(first).getX(), firstBase.getX() - 20.0f);
		EXPECT_FLOAT_EQ(positionOf(second).getX(), secondBase.getX() - 20.0f);
		EXPECT_FLOAT_EQ(positionOf(first).getY(), firstBase.getY());
	}

	TEST_F(TestLayoutSystem, AZeroOffsetLeavesThePosesUnchanged)
	{
		const auto container =
			createContainer(components::Layout::Axis::Vertical);
		const auto first  = addChild(container, 10.0f, 10.0f);
		const auto second = addChild(container, 10.0f, 10.0f);

		_system.update(container);
		const auto firstBase  = positionOf(first);
		const auto secondBase = positionOf(second);

		setScrollOffset(_registry, container, 0.0f, 0.0f);
		_system.update(container);

		EXPECT_FLOAT_EQ(positionOf(first).getX(), firstBase.getX());
		EXPECT_FLOAT_EQ(positionOf(first).getY(), firstBase.getY());
		EXPECT_FLOAT_EQ(positionOf(second).getX(), secondBase.getX());
		EXPECT_FLOAT_EQ(positionOf(second).getY(), secondBase.getY());
	}

	// #178: only the main axis of the layout is offset, never the cross axis.
	TEST_F(TestLayoutSystem, AnOffsetOnTheCrossAxisDoesNothing)
	{
		const auto container =
			createContainer(components::Layout::Axis::Vertical);
		const auto first  = addChild(container, 10.0f, 10.0f);
		const auto second = addChild(container, 10.0f, 10.0f);

		_system.update(container);
		const auto firstBase  = positionOf(first);
		const auto secondBase = positionOf(second);

		// On a column the main axis is Y: the X offset is the cross axis.
		setScrollOffset(_registry, container, 20.0f, 0.0f);
		_system.update(container);

		EXPECT_FLOAT_EQ(positionOf(first).getX(), firstBase.getX());
		EXPECT_FLOAT_EQ(positionOf(first).getY(), firstBase.getY());
		EXPECT_FLOAT_EQ(positionOf(second).getX(), secondBase.getX());
		EXPECT_FLOAT_EQ(positionOf(second).getY(), secondBase.getY());
	}

	// #178: the offset is applied after the alignment, so scrolling moves
	// the children rigidly instead of re-aligning them.
	TEST_F(TestLayoutSystem, ScrollingDoesNotReAlignTheChildren)
	{
		const auto container =
			createContainer(components::Layout::Axis::Vertical);
		_registry.getComponent<components::Layout>(container)
			.setFixedHeight(100.0f)
			.setMainAxisAlignment(
				components::Layout::MainAxisAlignment::Center);
		const auto first  = addChild(container, 10.0f, 10.0f);
		const auto second = addChild(container, 10.0f, 10.0f);

		_system.update(container);
		const auto firstBase  = positionOf(first);
		const auto secondBase = positionOf(second);

		setScrollOffset(_registry, container, 0.0f, 20.0f);
		_system.update(container);

		// Both children move by the same 20 upwards, and the 10 dp gap
		// between them stays centred inside the 100 dp column.
		EXPECT_FLOAT_EQ(positionOf(first).getY(), firstBase.getY() + 20.0f);
		EXPECT_FLOAT_EQ(positionOf(second).getY(), secondBase.getY() + 20.0f);
		EXPECT_FLOAT_EQ(positionOf(second).getY() - positionOf(first).getY(),
						secondBase.getY() - firstBase.getY());
		EXPECT_FLOAT_EQ(firstBase.getY(), -40.0f);
	}

}	 // namespace guillaume::systems::tests
