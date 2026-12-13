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

#include "guillaume/systems/clip.hpp"

#include <algorithm>

namespace guillaume::systems
{
	namespace
	{
		/**
		 * @brief Intersect two clip rectangles.
		 *
		 * Intersection is commutative: folding every clip of a pass into the
		 * same rectangle gives the same result in any order.
		 * @param left First rectangle.
		 * @param right Second rectangle.
		 * @return The common area. Its width or height is zero when the
		 * rectangles do not overlap.
		 */
		components::Clip::Rect intersect(const components::Clip::Rect &left,
										 const components::Clip::Rect &right)
		{
			const float x = std::max(left.x, right.x);
			const float y = std::max(left.y, right.y);
			const float endX =
				std::min(left.x + left.width, right.x + right.width);
			const float endY =
				std::min(left.y + left.height, right.y + right.height);

			return components::Clip::Rect { x, y, std::max(0.0f, endX - x),
											std::max(0.0f, endY - y) };
		}
	}	 // namespace

	Clip::Clip(utility::Engine &engine)
		: ecs::SystemFiller<components::Transform, components::Bound,
							components::Clip>(ecs::Phase::Layout)
		, _engine(engine)
	{
	}

	void Clip::prepare(void)
	{
		_hasEnabledClip = false;
		_frameRect		= components::Clip::Rect {};
		_engine.clearScissor();
	}

	void Clip::cleanup(void)
	{
		if (!_hasEnabledClip) {
			_engine.clearScissor();
			return;
		}

		_engine.setScissor(utility::graphic::ScissorRect {
			_frameRect.x, _frameRect.y, _frameRect.width, _frameRect.height });
	}

	components::Clip::Rect
		Clip::computeRect(const utility::graphic::PoseF &pose, float width,
						  float height, float margin)
	{
		components::Clip::Rect rect;

		rect.x		= pose.getPosition().getX() + margin;
		rect.y		= pose.getPosition().getY() + margin;
		rect.width	= width - 2.0f * margin;
		rect.height = height - 2.0f * margin;

		return rect;
	}

	void Clip::update(const ecs::Entity::Identifier &entityIdentifier)
	{
		if (!requireComponent<components::Bound>(entityIdentifier)
			|| !requireComponent<components::Transform>(entityIdentifier)
			|| !requireComponent<components::Clip>(entityIdentifier)) {
			return;
		}

		auto &clip = getComponent<components::Clip>(entityIdentifier);
		if (!clip.isEnabled()) {
			// Do not leave the rectangle of the last enabled frame behind.
			clip.setRect(components::Clip::Rect {});
			return;
		}

		const auto &pose =
			getComponent<components::Transform>(entityIdentifier).getPose();
		const auto &bound = getComponent<components::Bound>(entityIdentifier);

		const auto rect = computeRect(pose, bound.getWidth(), bound.getHeight(),
									  clip.getMargin());
		clip.setRect(rect);

		if (!_hasEnabledClip) {
			_frameRect		= rect;
			_hasEnabledClip = true;
		} else {
			_frameRect = intersect(_frameRect, rect);
		}
	}

}	 // namespace guillaume::systems
