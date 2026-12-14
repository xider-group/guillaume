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
#include "guillaume/components/clip.hpp"
#include "guillaume/components/transform.hpp"

#include "guillaume/systems/clip.hpp"

#include "mocks/engine_mock.hpp"

namespace guillaume::systems::tests
{

	/**
	 * @brief Fixture driving systems::Clip on bare entity identifiers, with a
	 * mock engine recording the scissor.
	 */
	class TestClipSystem: public ::testing::Test
	{
		protected:
		guillaume::tests::EngineMock _engine;		  ///< Mock engine.
		Clip _system { _engine };					  ///< System under test.
		ecs::ComponentRegistry _componentRegistry;	  ///< Component storage.

		TestClipSystem(void)		   = default;
		~TestClipSystem(void) override = default;

		void SetUp(void) override
		{
			_system.bindComponentRegistry(_componentRegistry);
		}

		void TearDown(void) override
		{
			_system.unbindComponentRegistry();
		}

		/**
		 * @brief Create an entity with Transform, Bound and Clip.
		 * @param x Left edge of the bound, in dp.
		 * @param y Top edge of the bound, in dp.
		 * @param width Width of the bound, in dp.
		 * @param height Height of the bound, in dp.
		 * @param margin Inset of the clip, in dp.
		 * @return The identifier of the created entity.
		 */
		ecs::Entity::Identifier createClipEntity(float x, float y, float width,
												 float height,
												 float margin = 0.0f)
		{
			ecs::Entity entity;
			const auto identifier = entity.getIdentifier();

			_componentRegistry.registerComponentsForEntity<
				components::Transform, components::Bound, components::Clip>(
				identifier);

			_componentRegistry.getComponent<components::Transform>(identifier)
				.setPose(utility::graphic::PoseF(
					utility::graphic::PositionF(x, y, 0.0f),
					utility::graphic::OrientationF()));
			_componentRegistry.getComponent<components::Bound>(identifier)
				.setWidth(width)
				.setHeight(height);
			_componentRegistry.getComponent<components::Clip>(identifier)
				.setMargin(margin);

			return identifier;
		}
	};

}	 // namespace guillaume::systems::tests
