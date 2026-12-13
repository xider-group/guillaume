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

#include "guillaume/ecs/system_filler.hpp"

#include "guillaume/components/bound.hpp"
#include "guillaume/components/color.hpp"
#include "guillaume/components/divider.hpp"
#include "guillaume/components/line.hpp"
#include "guillaume/components/transform.hpp"

namespace guillaume::systems
{
	/**
	 * @brief Turns the configuration of a divider (a thin horizontal
	 * separator line) into the geometry that is drawn.
	 *
	 * Runs in the Layout phase, after systems::Layout and after the widget
	 * systems that arrange their own children, on entities with Divider,
	 * Transform, Bound, Color and Line.
	 *
	 * **The Transform of a divider has one writer: this system.**
	 * systems::Layout arranges a divider like any other child, but instead
	 * of writing its Transform it hands the resolved slot to
	 * components::Divider (setOriginPose). This system then runs, in the
	 * same phase, and writes the drawn pose: the slot moved right by the
	 * leading inset. The inset is therefore applied once per frame, to the
	 * slot of that frame, and reading back the Transform it wrote never
	 * compounds it. A divider that no layout arranges (no parent, or a
	 * parent that does not list it) keeps the origin pose its owner gave it
	 * in components::Divider and is placed from there.
	 *
	 * - Reads: components::Divider (length, thickness, leading and trailing
	 *   insets, color, origin pose).
	 * - Writes: components::Transform (the slot moved right by the leading
	 *   inset), components::Bound (the length minus both insets, by the
	 *   thickness), the thickness of components::Line and
	 *   components::Color. systems::LineRender draws the result.
	 * - It also writes the drawn pose back into components::Divider, where
	 *   getAppliedPose() returns it.
	 *
	 * This is the reference example of the widget shape used across the
	 * library: components::Divider holds the state, this system holds the
	 * rules, and entities::Divider only creates the entity. The system can
	 * be driven on a bare identifier:
	 * @code
	 * registry.getComponent<components::Divider>(divider).setLength(240.0f);
	 * systems::Divider::apply(registry, divider);
	 * @endcode
	 *
	 * Transform, Bound, the Line thickness and Color of a divider are
	 * overwritten every frame: change components::Divider, not them. Moving
	 * a divider inside a layout is not possible: its parent layout owns its
	 * slot and hands it over every frame.
	 *
	 * @see components::Divider, entities::Divider
	 * @see systems::Layout, systems::LineRender
	 */
	class Divider:
		public ecs::SystemFiller<components::Divider, components::Transform,
								 components::Bound, components::Color,
								 components::Line>
	{
		public:
		/**
		 * @brief Create the system in the Layout phase.
		 */
		Divider(void);

		/**
		 * @brief Destroy the system. It owns no resource.
		 */
		~Divider(void) override = default;

		/**
		 * @brief Write the geometry of one divider from its configuration.
		 *
		 * Writes the transform as the origin pose moved right by the
		 * leading inset, then the Bound, the Line thickness and the Color.
		 * It does not look at the current Transform: the origin pose in
		 * components::Divider is the only input, so calling it twice in a
		 * row gives the same result and never compounds the inset.
		 *
		 * update() calls it every frame, with the origin pose refreshed
		 * from the slot the layout resolved. Call it directly when the
		 * result is needed before the next frame, for example right after
		 * changing the configuration while building a scene; a divider the
		 * layout arranges is placed at its slot again on the next pass.
		 * @param componentRegistry The registry holding the components.
		 * @param entityIdentifier The divider entity. It must have Divider,
		 * Transform, Bound, Color and Line.
		 * @throws ecs::EntityComponentNotFoundException When one of the five
		 * components is missing.
		 */
		static void apply(ecs::ComponentRegistry &componentRegistry,
						  const ecs::Entity::Identifier &entityIdentifier);

		/**
		 * @brief Write the geometry of one divider for this frame.
		 *
		 * Applies from the origin pose, which systems::Layout has just
		 * refreshed with the slot when it arranges the divider.
		 * @param entityIdentifier The divider entity. It is skipped, with a
		 * log message, when one of the five components is missing.
		 */
		void update(const ecs::Entity::Identifier &entityIdentifier) override;
	};

}	 // namespace guillaume::systems
