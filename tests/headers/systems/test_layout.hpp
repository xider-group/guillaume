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

#pragma once

#include <gtest/gtest.h>

#include <utility/graphic/pose.hpp>

#include "guillaume/ecs/component_registry.hpp"

#include "guillaume/components/bound.hpp"
#include "guillaume/components/layout.hpp"
#include "guillaume/components/transform.hpp"

#include "guillaume/systems/layout.hpp"

namespace guillaume::systems::tests
{

	/**
	 * @brief Fixture driving systems::Layout on containers of bare entity
	 * identifiers.
	 */
	class TestLayoutSystem: public ::testing::Test
	{
		protected:
		guillaume::systems::Layout _system;	   ///< System under test.
		ecs::ComponentRegistry _registry;	   ///< Component storage.

		TestLayoutSystem(void)			 = default;
		~TestLayoutSystem(void) override = default;

		void SetUp(void) override
		{
			_system.bindComponentRegistry(_registry);
		}

		void TearDown(void) override
		{
			_system.unbindComponentRegistry();
		}

		/**
		 * @brief Create a container with Layout, Transform and Bound.
		 * @param axis The main axis of its layout.
		 * @return The identifier of the container.
		 */
		ecs::Entity::Identifier createContainer(components::Layout::Axis axis)
		{
			ecs::Entity entity;
			const auto identifier = entity.getIdentifier();

			_registry.registerComponentsForEntity<
				components::Layout, components::Transform, components::Bound>(
				identifier);
			_registry.getComponent<components::Layout>(identifier)
				.setAxis(axis);
			return identifier;
		}

		/**
		 * @brief Create a child sized by its Bound and list it in a
		 * container, last.
		 * @param container The container that arranges the child.
		 * @param width Width of the child, in dp.
		 * @param height Height of the child, in dp.
		 * @return The identifier of the child.
		 */
		ecs::Entity::Identifier
			addChild(const ecs::Entity::Identifier &container, float width,
					 float height)
		{
			ecs::Entity entity;
			const auto identifier = entity.getIdentifier();

			_registry.registerComponentsForEntity<components::Transform,
												  components::Bound>(
				identifier);
			_registry.getComponent<components::Bound>(identifier)
				.setWidth(width)
				.setHeight(height);
			_registry.getComponent<components::Layout>(container).addChild(
				identifier);
			return identifier;
		}

		/**
		 * @brief Get the position of a child after the layout ran.
		 * @param identifier The child to look up.
		 * @return The position written by systems::Layout.
		 */
		utility::graphic::PositionF
			positionOf(const ecs::Entity::Identifier &identifier) const
		{
			return _registry.getComponent<components::Transform>(identifier)
				.getPose()
				.getPosition();
		}
	};

}	 // namespace guillaume::systems::tests
