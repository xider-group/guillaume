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

#include <functional>
#include <string>
#include <utility>

#include <gtest/gtest.h>

#include <utility/graphic/color.hpp>

#include <guillaume/components/glyph.hpp>
#include <guillaume/ecs/component_registry.hpp>
#include <guillaume/entities/backdrop.hpp>
#include <guillaume/entities/button.hpp>
#include <guillaume/entities/image.hpp>
#include <guillaume/entities/text.hpp>
#include <guillaume/theme/typescale.hpp>

namespace guillaume::entities::tests
{
	namespace
	{
		/**
		 * @brief Whether Backdrop::create() accepts these argument types.
		 *
		 * The predicate is a template so that a rejected call is a
		 * substitution failure (false) instead of a hard error.
		 * @tparam Arguments The types of the arguments to try.
		 */
		template<typename... Arguments>
		constexpr bool canCreateBackdrop = requires(Arguments &&...arguments) {
			entities::Backdrop::create(std::forward<Arguments>(arguments)...);
		};

		/// Whether Button::create() accepts these argument types.
		template<typename... Arguments> constexpr bool canCreateButton =
			requires(Arguments &&...arguments) {
				entities::Button::create(std::forward<Arguments>(arguments)...);
			};

		/// Whether Image::create() accepts these argument types.
		template<typename... Arguments> constexpr bool canCreateImage =
			requires(Arguments &&...arguments) {
				entities::Image::create(std::forward<Arguments>(arguments)...);
			};

		/// Whether Text::create() accepts these argument types.
		template<typename... Arguments> constexpr bool canCreateText =
			requires(Arguments &&...arguments) {
				entities::Text::create(std::forward<Arguments>(arguments)...);
			};

		// A widget whose constructor takes only the registry.
		static_assert(canCreateBackdrop<ecs::ComponentRegistry &>);

		// A widget whose constructor takes the registry and a string.
		static_assert(
			canCreateImage<ecs::ComponentRegistry &, const std::string &>);
		static_assert(canCreateImage<ecs::ComponentRegistry &, std::string>);

		// A widget whose constructor takes the long, builder-oriented
		// argument list of Button.
		static_assert(
			canCreateButton<ecs::ComponentRegistry &, const std::string &,
							const components::Glyph::Style &,
							const std::string &, bool, Button::Color,
							Button::Shape, Button::Size, bool, bool, bool,
							const std::string &, std::function<void(void)>>);

		// A widget with two constructors: an explicit font size, or a
		// typescale role with the size derived from the theme.
		static_assert(
			canCreateText<ecs::ComponentRegistry &, const std::string &,
						  const float &, const utility::graphic::Color32Bit &>);
		static_assert(canCreateText<ecs::ComponentRegistry &,
									const std::string &, theme::TypeRole,
									const utility::graphic::Color32Bit &>);

		// Wrong types and arities are rejected by the constraint, not
		// accepted and reported inside create().
		static_assert(!canCreateBackdrop<>);
		static_assert(!canCreateBackdrop<int>);
		static_assert(!canCreateButton<>);
		static_assert(!canCreateButton<int, int, int>);
		static_assert(!canCreateImage<ecs::ComponentRegistry &>);
		static_assert(!canCreateImage<ecs::ComponentRegistry &, int>);
		static_assert(!canCreateText<ecs::ComponentRegistry &, std::string>);
	}	 // namespace

	TEST(CreateConstraints, ValidCallsStillBuild)
	{
		ecs::ComponentRegistry registry;

		const auto backdrop = Backdrop::create(registry);
		ASSERT_NE(backdrop, nullptr);

		const auto image = Image::create(registry, "images/photo.png");
		ASSERT_NE(image, nullptr);

		const auto text =
			Text::create(registry, "Hello", 14.0f,
						 utility::graphic::Color32Bit(0, 0, 0, 255));
		ASSERT_NE(text, nullptr);

		const auto button = Button::create(
			registry, "home", components::Glyph::Style::Outlined, "Save", false,
			Button::Color::Filled, Button::Shape::Round, Button::Size::Medium,
			false, false, false, "", std::function<void(void)>());
		ASSERT_NE(button, nullptr);
	}
}	 // namespace guillaume::entities::tests
