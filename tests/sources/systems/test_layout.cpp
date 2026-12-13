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

#include <cmath>
#include <numbers>

#include <utility/math/vector.hpp>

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

	// #287: a container turned away from the world axes keeps its children
	// in its own plane instead of offsetting them along world X and Y.
	TEST_F(TestLayoutSystem, ARotatedContainerLaysItsChildrenOutInItsPlane)
	{
		const auto container =
			createContainer(components::Layout::Axis::Horizontal);
		_registry.getComponent<components::Layout>(container)
			.setCrossAxisAlignment(components::Layout::CrossAxisAlignment::End)
			.setSpacing(10.0f);

		// Half a turn around Y, away from the world origin.
		const utility::graphic::OrientationF orientation(0.0f, 1.0f, 0.0f,
														 0.0f);
		const utility::graphic::PositionF origin(100.0f, 50.0f, -20.0f);
		_registry.getComponent<components::Transform>(container).setPose(
			utility::graphic::PoseF(origin, orientation));

		const auto first  = addChild(container, 40.0f, 10.0f);
		const auto second = addChild(container, 20.0f, 30.0f);

		_system.update(container);

		// A row: the 40 dp first child starts the main axis, then the 10 dp
		// gap, so the 20 dp second child starts at 50. The cross axis is
		// 30 dp high (the tallest child) and end alignment puts the 10 dp
		// high first child 20 dp above its bottom edge; the second child
		// sits on it. The offsets are measured in the plane of the
		// container, which is then lifted one content layer toward the
		// viewer.
		const float lift = static_cast<float>(Layout::ContentLayerOffset)
			* Layout::LayerDepthStep;
		const auto right   = orientation.getRight();
		const auto up	   = orientation.getUp();
		const auto forward = orientation.getForward();

		const auto expectedPosition = [&](float localX, float localY) {
			utility::graphic::PositionF position(origin);
			position.translate(utility::graphic::PositionF(
				right * localX + up * localY - forward * lift));
			return position;
		};

		const auto expectedFirst  = expectedPosition(0.0f, -20.0f);
		const auto expectedSecond = expectedPosition(50.0f, 0.0f);

		EXPECT_FLOAT_EQ(positionOf(first).getX(), expectedFirst.getX());
		EXPECT_FLOAT_EQ(positionOf(first).getY(), expectedFirst.getY());
		EXPECT_FLOAT_EQ(positionOf(first).getZ(), expectedFirst.getZ());
		EXPECT_FLOAT_EQ(positionOf(second).getX(), expectedSecond.getX());
		EXPECT_FLOAT_EQ(positionOf(second).getY(), expectedSecond.getY());
		EXPECT_FLOAT_EQ(positionOf(second).getZ(), expectedSecond.getZ());

		// On a half turn the 50 dp along the container's right axis runs
		// against world X: the second child stays at x = 50, where offsets
		// taken along world X and Y would put it at x = 150.
		EXPECT_FLOAT_EQ(positionOf(first).getX(), origin.getX());
		EXPECT_FLOAT_EQ(positionOf(second).getX(), origin.getX() - 50.0f);
		EXPECT_FLOAT_EQ(positionOf(second).getY(), origin.getY());
	}

	// #287: turning the container turns the whole group of children: each
	// child keeps the relative pose it had in the unrotated container, so
	// their order, spacing and layer lift are unchanged.
	TEST_F(TestLayoutSystem, ARotatedContainerTurnsItsChildrenAsOneGroup)
	{
		const auto container =
			createContainer(components::Layout::Axis::Horizontal);
		_registry.getComponent<components::Layout>(container)
			.setCrossAxisAlignment(components::Layout::CrossAxisAlignment::End)
			.setSpacing(10.0f);
		const auto first  = addChild(container, 40.0f, 10.0f);
		const auto second = addChild(container, 20.0f, 30.0f);

		_system.update(container);
		const auto baseOrigin =
			_registry.getComponent<components::Transform>(container)
				.getPose()
				.getPosition();
		const auto baseFirst  = positionOf(first);
		const auto baseSecond = positionOf(second);

		// A 45 degree yaw, away from the world origin.
		const float halfYaw = std::numbers::pi_v<float> / 8.0f;
		const utility::graphic::OrientationF orientation(
			0.0f, std::sin(halfYaw), 0.0f, std::cos(halfYaw));
		const utility::graphic::PositionF origin(30.0f, -40.0f, 120.0f);
		_registry.getComponent<components::Transform>(container).setPose(
			utility::graphic::PoseF(origin, orientation));

		_system.update(container);

		const auto expectedFirst = utility::graphic::PositionF(
			origin + orientation.transformPoint(baseFirst - baseOrigin));
		const auto expectedSecond = utility::graphic::PositionF(
			origin + orientation.transformPoint(baseSecond - baseOrigin));

		EXPECT_NEAR(positionOf(first).getX(), expectedFirst.getX(), 1e-4f);
		EXPECT_NEAR(positionOf(first).getY(), expectedFirst.getY(), 1e-4f);
		EXPECT_NEAR(positionOf(first).getZ(), expectedFirst.getZ(), 1e-4f);
		EXPECT_NEAR(positionOf(second).getX(), expectedSecond.getX(), 1e-4f);
		EXPECT_NEAR(positionOf(second).getY(), expectedSecond.getY(), 1e-4f);
		EXPECT_NEAR(positionOf(second).getZ(), expectedSecond.getZ(), 1e-4f);

		// The spacing survives the rotation and the second child is still
		// after the first one along the container's right axis.
		const utility::graphic::OrientationF identity;
		const auto baseDelta   = baseSecond - baseFirst;
		const auto actualDelta = positionOf(second) - positionOf(first);
		EXPECT_NEAR(std::sqrt(utility::math::dot(actualDelta, actualDelta)),
					std::sqrt(utility::math::dot(baseDelta, baseDelta)), 1e-4f);
		EXPECT_NEAR(utility::math::dot(actualDelta, orientation.getRight()),
					utility::math::dot(baseDelta, identity.getRight()), 1e-4f);
		EXPECT_GT(utility::math::dot(actualDelta, orientation.getRight()),
				  0.0f);

		// Both children are lifted by the same content layer toward the
		// viewer; the rest of their offset from the parent lies in its
		// plane.
		const float lift = static_cast<float>(Layout::ContentLayerOffset)
			* Layout::LayerDepthStep;
		const auto forward = orientation.getForward();
		EXPECT_NEAR(utility::math::dot(positionOf(first) - origin, forward),
					-lift, 1e-4f);
		EXPECT_NEAR(utility::math::dot(positionOf(second) - origin, forward),
					-lift, 1e-4f);
	}

}	 // namespace guillaume::systems::tests
