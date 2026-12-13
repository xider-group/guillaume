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

#include <string>

#include "guillaume/components/glyph.hpp"

/**
 * @file
 * @brief Resource paths of the three Material Symbols styles.
 *
 * components::Glyph::Style names the family of the icon font an icon is
 * drawn with. systems::MeasureGlyph and systems::GlyphRender call
 * guillaume::systems::glyph::assetPaths() to turn that style into the font
 * file and the code point table to load. The library bundles only Roboto,
 * so an application provides the three Material Symbols directories under
 * its resource root, as the evan example does:
 *
 * @code
 * fonts/Material_Symbols_Outlined/
 * fonts/Material_Symbols_Rounded/
 * fonts/Material_Symbols_Sharp/
 * @endcode
 *
 * Each directory holds the variable font and the `.codepoints` file of its
 * family, with the names the Google Fonts archive uses:
 *
 * @code
 * MaterialSymbols<Family>-VariableFont_FILL,GRAD,opsz,wght.ttf
 * MaterialSymbols<Family>[FILL,GRAD,opsz,wght].codepoints
 * @endcode
 */

/**
 * @namespace guillaume::systems::glyph
 * @brief Asset paths shared by the glyph systems.
 * @see guillaume::components::Glyph, guillaume::systems::MeasureGlyph,
 * guillaume::systems::GlyphRender
 */
namespace guillaume::systems::glyph
{
	/**
	 * @brief Font file and code point table of one Material Symbols style.
	 */
	struct AssetPaths {
		std::string fontPath;		   ///< Path of the variable font file
		std::string codePointsPath;	   ///< Path of the name to code point
									   ///< table
	};

	/**
	 * @brief Paths of the font and of the code point table of a style.
	 *
	 * Outlined is the default and maps to `fonts/Material_Symbols_Outlined/`;
	 * Rounded and Sharp map to the directory of the same name. The file
	 * names inside the directory are identical up to the family, so the
	 * result is `MaterialSymbols<Family>-VariableFont_FILL,GRAD,opsz,wght.ttf`
	 * and `MaterialSymbols<Family>[FILL,GRAD,opsz,wght].codepoints`.
	 *
	 * @param style The Material Symbols family of the icon.
	 * @return The two paths, relative to the resource root.
	 */
	inline AssetPaths assetPaths(components::Glyph::Style style)
	{
		std::string family = "Outlined";

		switch (style) {
			case components::Glyph::Style::Outlined:
				family = "Outlined";
				break;
			case components::Glyph::Style::Rounded:
				family = "Rounded";
				break;
			case components::Glyph::Style::Sharp:
				family = "Sharp";
				break;
		}

		const std::string directory = "fonts/Material_Symbols_" + family + "/";
		const std::string stem		= "MaterialSymbols" + family;

		return AssetPaths {
			directory + stem + "-VariableFont_FILL,GRAD,opsz,wght.ttf",
			directory + stem + "[FILL,GRAD,opsz,wght].codepoints"
		};
	}

}	 // namespace guillaume::systems::glyph
