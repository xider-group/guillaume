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

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include <utility/system_io/default_system_io.hpp>

#include "guillaume/components/bound.hpp"
#include "guillaume/components/color.hpp"
#include "guillaume/components/glyph.hpp"
#include "guillaume/components/transform.hpp"
#include "guillaume/ecs/component_registry.hpp"

#include "mocks/engine_mock.hpp"
#include "mocks/fake_system_io.hpp"
#include "systems/test_glyph_render.hpp"

#include "guillaume/systems/measure_glyph.hpp"

namespace
{
	const std::string GLYPH_FONT_PATH =
		"fonts/Material_Symbols_Outlined/"
		"MaterialSymbolsOutlined-VariableFont_FILL,GRAD,opsz,wght.ttf";

	const std::string GLYPH_CODEPOINTS_PATH =
		"fonts/Material_Symbols_Outlined/"
		"MaterialSymbolsOutlined[FILL,GRAD,opsz,wght].codepoints";

	const std::string ROUNDED_GLYPH_FONT_PATH =
		"fonts/Material_Symbols_Rounded/"
		"MaterialSymbolsRounded-VariableFont_FILL,GRAD,opsz,wght.ttf";

	const std::string ROUNDED_GLYPH_CODEPOINTS_PATH =
		"fonts/Material_Symbols_Rounded/"
		"MaterialSymbolsRounded[FILL,GRAD,opsz,wght].codepoints";

	const std::string SHARP_GLYPH_FONT_PATH =
		"fonts/Material_Symbols_Sharp/"
		"MaterialSymbolsSharp-VariableFont_FILL,GRAD,opsz,wght.ttf";

	const std::string SHARP_GLYPH_CODEPOINTS_PATH =
		"fonts/Material_Symbols_Sharp/"
		"MaterialSymbolsSharp[FILL,GRAD,opsz,wght].codepoints";

	/**
	 * @brief One style and the assets it must use.
	 *
	 * The code point of "home" differs per style, so the content of the
	 * renderable proves which table was read.
	 */
	struct StyleCase {
		guillaume::components::Glyph::Style style;
		std::string fontPath;
		std::string codePointsPath;
		std::string content;
	};

	class GlyphRenderFixture: public guillaume::systems::tests::TestGlyphRender
	{
		protected:
		std::unique_ptr<guillaume::tests::EngineMock> engine =
			std::make_unique<guillaume::tests::EngineMock>();
		guillaume::tests::FakeSystemIO systemIo;
		std::shared_ptr<utility::RessourceProvider> ressourceProvider;
		std::unique_ptr<guillaume::systems::GlyphRender> glyphRender;
		guillaume::ecs::ComponentRegistry componentRegistry;
		guillaume::ecs::Entity::Identifier entityIdentifier { 1 };

		void SetUp(void) override
		{
			// The library does not bundle Material Symbols: fake the code
			// point tables and stand Roboto in for the icon fonts. The Thai
			// code point is there to ask for a glyph Roboto does not cover.
			systemIo.files[GLYPH_CODEPOINTS_PATH] = "home 41\nthai e01\n";
			systemIo.files[ROUNDED_GLYPH_CODEPOINTS_PATH] = "home 42\n";
			systemIo.files[SHARP_GLYPH_CODEPOINTS_PATH]	  = "home 43\n";
			systemIo.addFileFromDisk(GLYPH_FONT_PATH,
									 "fonts/Roboto/Roboto-Regular.ttf");
			systemIo.addFileFromDisk(ROUNDED_GLYPH_FONT_PATH,
									 "fonts/Roboto/Roboto-Regular.ttf");
			systemIo.addFileFromDisk(SHARP_GLYPH_FONT_PATH,
									 "fonts/Roboto/Roboto-Regular.ttf");
			ressourceProvider =
				std::make_shared<utility::RessourceProvider>(systemIo);
			glyphRender = std::make_unique<guillaume::systems::GlyphRender>(
				ressourceProvider, *engine);

			componentRegistry.addComponent<guillaume::components::Transform>(
				entityIdentifier);
			componentRegistry.addComponent<guillaume::components::Bound>(
				entityIdentifier);
			componentRegistry.addComponent<guillaume::components::Glyph>(
				entityIdentifier);
			componentRegistry.addComponent<guillaume::components::Color>(
				entityIdentifier);

			glyph().setName("home").setFontSize(24.0f);

			glyphRender->bindComponentRegistry(componentRegistry);
		}

		void TearDown(void) override
		{
			glyphRender->unbindComponentRegistry();
		}

		guillaume::components::Glyph &glyph(void)
		{
			return componentRegistry.getComponent<guillaume::components::Glyph>(
				entityIdentifier);
		}

		guillaume::components::Bound &bound(void)
		{
			return componentRegistry.getComponent<guillaume::components::Bound>(
				entityIdentifier);
		}

		std::shared_ptr<utility::graphic::Renderable> lastRenderable(void)
		{
			if (!engine->updatedObjects.empty()) {
				return engine->updatedObjects.back();
			}
			if (!engine->createdObjects.empty()) {
				return engine->createdObjects.back();
			}
			return nullptr;
		}

		bool wasRequested(const std::string &path) const
		{
			return std::find(systemIo.requestedPaths.begin(),
							 systemIo.requestedPaths.end(), path)
				!= systemIo.requestedPaths.end();
		}

		std::size_t requestCount(const std::string &path) const
		{
			return static_cast<std::size_t>(
				std::count(systemIo.requestedPaths.begin(),
						   systemIo.requestedPaths.end(), path));
		}
	};

}	 // namespace

TEST_F(GlyphRenderFixture, CreatesOneRenderObjectForAnEntity)
{
	glyphRender->update(entityIdentifier);

	EXPECT_EQ(engine->createObjectCallCount, 1);
	EXPECT_EQ(engine->removeObjectCallCount, 0);
	EXPECT_EQ(glyphRender->size(), 1U);
}

TEST_F(GlyphRenderFixture, UpdatesTheSameRenderObjectOnLaterFrames)
{
	glyphRender->update(entityIdentifier);
	glyphRender->update(entityIdentifier);

	EXPECT_EQ(engine->createObjectCallCount, 1);
	EXPECT_EQ(engine->updateObjectCallCount, 1);
	EXPECT_EQ(glyphRender->size(), 1U);
}

TEST_F(GlyphRenderFixture, SkipsUploadWhenNothingChanged)
{
	glyphRender->update(entityIdentifier);
	componentRegistry.resetChangedFlags();
	glyphRender->update(entityIdentifier);

	EXPECT_EQ(engine->createObjectCallCount, 1);
	EXPECT_EQ(engine->updateObjectCallCount, 0);
	EXPECT_EQ(glyphRender->size(), 1U);

	// The unchanged update still marks the object used, so a full frame
	// around it keeps the handle.
	glyphRender->prepare();
	glyphRender->update(entityIdentifier);
	glyphRender->cleanup();

	EXPECT_EQ(engine->removeObjectCallCount, 0);
	EXPECT_EQ(glyphRender->size(), 1U);

	// Changing the icon marks the entity changed and the next update
	// uploads the new glyph.
	componentRegistry
		.getComponent<guillaume::components::Glyph>(entityIdentifier)
		.setName("favorite");
	glyphRender->update(entityIdentifier);

	EXPECT_EQ(engine->updateObjectCallCount, 1);
	EXPECT_EQ(glyphRender->size(), 1U);
}

TEST_F(GlyphRenderFixture, UnknownGlyphNameStillRenders)
{
	componentRegistry
		.getComponent<guillaume::components::Glyph>(entityIdentifier)
		.setName("definitely-not-a-material-symbol");

	EXPECT_NO_THROW(glyphRender->update(entityIdentifier));
	EXPECT_EQ(engine->createObjectCallCount, 1);
}

TEST_F(GlyphRenderFixture, SkipsAnEmptyGlyphName)
{
	componentRegistry
		.getComponent<guillaume::components::Glyph>(entityIdentifier)
		.setName("");

	glyphRender->prepare();
	glyphRender->update(entityIdentifier);
	glyphRender->cleanup();

	// A widget with an icon slot but no icon shows nothing: no engine object
	// is created, so no zero-size vertex buffer is either.
	EXPECT_EQ(engine->createObjectCallCount, 0);
	EXPECT_EQ(engine->updateObjectCallCount, 0);
	EXPECT_EQ(glyphRender->size(), 0U);
}

TEST_F(GlyphRenderFixture, SkipsAGlyphMissingFromTheFont)
{
	componentRegistry
		.getComponent<guillaume::components::Glyph>(entityIdentifier)
		.setName("thai");

	glyphRender->prepare();
	glyphRender->update(entityIdentifier);
	glyphRender->cleanup();

	// The code point resolves but the font has no glyph for it: the mesh is
	// vertexless and must not be uploaded.
	EXPECT_EQ(engine->createObjectCallCount, 0);
	EXPECT_EQ(engine->updateObjectCallCount, 0);
	EXPECT_EQ(glyphRender->size(), 0U);
}

TEST_F(GlyphRenderFixture, RemovesRenderObjectWhenTheIconBecomesEmpty)
{
	glyphRender->prepare();
	glyphRender->update(entityIdentifier);
	glyphRender->cleanup();
	ASSERT_EQ(engine->createObjectCallCount, 1);

	componentRegistry
		.getComponent<guillaume::components::Glyph>(entityIdentifier)
		.setName("");

	// The entity draws nothing this frame, so it is not marked used and
	// cleanup() drops the object the previous frame drew.
	glyphRender->prepare();
	glyphRender->update(entityIdentifier);
	glyphRender->cleanup();

	EXPECT_EQ(engine->updateObjectCallCount, 0);
	EXPECT_EQ(engine->removeObjectCallCount, 1);
	EXPECT_EQ(engine->lastRemovedObject, 1);
	EXPECT_EQ(glyphRender->size(), 0U);
}

TEST_F(GlyphRenderFixture, RecreatesRenderObjectWhenTheIconReturns)
{
	glyphRender->prepare();
	glyphRender->update(entityIdentifier);
	glyphRender->cleanup();

	componentRegistry
		.getComponent<guillaume::components::Glyph>(entityIdentifier)
		.setName("");
	glyphRender->prepare();
	glyphRender->update(entityIdentifier);
	glyphRender->cleanup();
	ASSERT_EQ(engine->removeObjectCallCount, 1);

	componentRegistry
		.getComponent<guillaume::components::Glyph>(entityIdentifier)
		.setName("home");
	glyphRender->prepare();
	glyphRender->update(entityIdentifier);
	glyphRender->cleanup();

	EXPECT_EQ(engine->createObjectCallCount, 2);
	EXPECT_EQ(engine->removeObjectCallCount, 1);
	EXPECT_EQ(glyphRender->size(), 1U);
}

TEST_F(GlyphRenderFixture, SkipsEntityMissingARequiredComponent)
{
	const guillaume::ecs::Entity::Identifier incomplete { 2 };
	componentRegistry.addComponent<guillaume::components::Glyph>(incomplete);

	glyphRender->update(incomplete);

	EXPECT_EQ(engine->createObjectCallCount, 0);
	EXPECT_EQ(glyphRender->size(), 0U);
}

TEST_F(GlyphRenderFixture, CleanupRemovesEntitiesNotUpdatedThisFrame)
{
	glyphRender->update(entityIdentifier);

	// Next frame: the entity is not visited between prepare and cleanup.
	glyphRender->prepare();
	glyphRender->cleanup();

	EXPECT_EQ(engine->removeObjectCallCount, 1);
	EXPECT_EQ(glyphRender->size(), 0U);
}

TEST_F(GlyphRenderFixture, CleanupKeepsEntitiesUpdatedThisFrame)
{
	glyphRender->update(entityIdentifier);

	glyphRender->prepare();
	glyphRender->update(entityIdentifier);
	glyphRender->cleanup();

	EXPECT_EQ(engine->removeObjectCallCount, 0);
	EXPECT_EQ(glyphRender->size(), 1U);
}

TEST_F(GlyphRenderFixture, RendersNothingWhenTheIconFontIsMissing)
{
	// A resource root without the Material Symbols assets.
	guillaume::tests::FakeSystemIO emptyIo;
	auto emptyProvider = std::make_shared<utility::RessourceProvider>(emptyIo);
	guillaume::systems::GlyphRender fontless { emptyProvider, *engine };
	fontless.bindComponentRegistry(componentRegistry);

	EXPECT_NO_THROW(fontless.update(entityIdentifier));

	fontless.unbindComponentRegistry();

	EXPECT_EQ(engine->createObjectCallCount, 0);
	EXPECT_EQ(fontless.size(), 0U);
}

TEST_F(GlyphRenderFixture, MeasuresNothingWhenTheIconFontIsMissing)
{
	guillaume::tests::FakeSystemIO emptyIo;
	auto emptyProvider = std::make_shared<utility::RessourceProvider>(emptyIo);
	guillaume::systems::MeasureGlyph fontless { emptyProvider, *engine };
	fontless.bindComponentRegistry(componentRegistry);

	auto &bound = componentRegistry.getComponent<guillaume::components::Bound>(
		entityIdentifier);
	bound.setWidth(12.0f).setHeight(34.0f);

	EXPECT_NO_THROW(fontless.update(entityIdentifier));

	fontless.unbindComponentRegistry();

	// The bound is left as it was.
	EXPECT_FLOAT_EQ(bound.getWidth(), 12.0f);
	EXPECT_FLOAT_EQ(bound.getHeight(), 34.0f);
}

TEST_F(GlyphRenderFixture, MeasureIgnoresTheColorOfTheIcon)
{
	guillaume::systems::MeasureGlyph measureGlyph { ressourceProvider,
													*engine };
	measureGlyph.bindComponentRegistry(componentRegistry);
	engine->textMeasurement = { 24.0f, 24.0f };

	measureGlyph.update(entityIdentifier);
	componentRegistry
		.getComponent<guillaume::components::Color>(entityIdentifier)
		.setColor(utility::graphic::Color32Bit(12, 34, 56, 255));
	measureGlyph.update(entityIdentifier);

	measureGlyph.unbindComponentRegistry();

	// The color does not change the size: one measurement, one entry.
	EXPECT_EQ(engine->measureTextCallCount, 1);
	EXPECT_EQ(measureGlyph.size(), 1U);
}

TEST_F(GlyphRenderFixture, MeasureCacheStaysBounded)
{
	const std::size_t limit = guillaume::systems::MeasureGlyph::MaxCacheEntries;
	guillaume::systems::MeasureGlyph measureGlyph { ressourceProvider,
													*engine };
	measureGlyph.bindComponentRegistry(componentRegistry);
	engine->textMeasurement = { 24.0f, 24.0f };

	// An icon whose name changes every frame: a new cache key each time.
	for (std::size_t frame = 0; frame < limit + 10; ++frame) {
		componentRegistry
			.getComponent<guillaume::components::Glyph>(entityIdentifier)
			.setName("icon" + std::to_string(frame));
		measureGlyph.update(entityIdentifier);
		ASSERT_LE(measureGlyph.size(), limit);
	}

	measureGlyph.unbindComponentRegistry();

	EXPECT_EQ(measureGlyph.size(), 10U);
}

TEST_F(GlyphRenderFixture, OutlinedIsTheDefaultStyle)
{
	EXPECT_EQ(glyph().getStyle(),
			  guillaume::components::Glyph::Style::Outlined);

	glyphRender->update(entityIdentifier);

	auto text =
		std::dynamic_pointer_cast<utility::graphic::Text>(lastRenderable());
	ASSERT_NE(text, nullptr);
	EXPECT_EQ(text->getFontFamily(), GLYPH_FONT_PATH);
}

TEST_F(GlyphRenderFixture, RendersEachStyleWithItsOwnFontAndCodePoints)
{
	const std::vector<StyleCase> cases {
		{ guillaume::components::Glyph::Style::Outlined, GLYPH_FONT_PATH,
		  GLYPH_CODEPOINTS_PATH, "A" },
		{ guillaume::components::Glyph::Style::Rounded, ROUNDED_GLYPH_FONT_PATH,
		  ROUNDED_GLYPH_CODEPOINTS_PATH, "B" },
		{ guillaume::components::Glyph::Style::Sharp, SHARP_GLYPH_FONT_PATH,
		  SHARP_GLYPH_CODEPOINTS_PATH, "C" },
	};

	for (const auto &styleCase: cases) {
		glyph().setStyle(styleCase.style);
		glyphRender->update(entityIdentifier);

		auto text =
			std::dynamic_pointer_cast<utility::graphic::Text>(lastRenderable());
		ASSERT_NE(text, nullptr);
		EXPECT_EQ(text->getFontFamily(), styleCase.fontPath);
		EXPECT_EQ(text->getContent(), styleCase.content);
		EXPECT_TRUE(wasRequested(styleCase.fontPath));
		EXPECT_TRUE(wasRequested(styleCase.codePointsPath));
	}
}

TEST_F(GlyphRenderFixture, RequestsTheAssetsOfAStyleOnlyOnce)
{
	const std::vector<StyleCase> cases {
		{ guillaume::components::Glyph::Style::Outlined, GLYPH_FONT_PATH,
		  GLYPH_CODEPOINTS_PATH, "A" },
		{ guillaume::components::Glyph::Style::Rounded, ROUNDED_GLYPH_FONT_PATH,
		  ROUNDED_GLYPH_CODEPOINTS_PATH, "B" },
		{ guillaume::components::Glyph::Style::Sharp, SHARP_GLYPH_FONT_PATH,
		  SHARP_GLYPH_CODEPOINTS_PATH, "C" },
	};

	for (const auto &styleCase: cases) {
		glyph().setStyle(styleCase.style);
		glyphRender->update(entityIdentifier);
	}

	// Coming back to a style must reuse the font and the table loaded the
	// first time.
	for (const auto &styleCase: cases) {
		glyph().setStyle(styleCase.style);
		glyphRender->update(entityIdentifier);

		EXPECT_EQ(requestCount(styleCase.fontPath), 1U);
		EXPECT_EQ(requestCount(styleCase.codePointsPath), 1U);
	}
}

TEST_F(GlyphRenderFixture, ChangingTheStyleReRenders)
{
	glyphRender->update(entityIdentifier);
	componentRegistry.resetChangedFlags();
	ASSERT_FALSE(componentRegistry.hasChanged(entityIdentifier));

	glyph().setStyle(guillaume::components::Glyph::Style::Sharp);

	EXPECT_TRUE(componentRegistry.hasChanged(entityIdentifier));

	glyphRender->update(entityIdentifier);

	EXPECT_EQ(engine->createObjectCallCount, 1U);
	EXPECT_EQ(engine->updateObjectCallCount, 1U);

	auto text =
		std::dynamic_pointer_cast<utility::graphic::Text>(engine->lastUpdate());
	ASSERT_NE(text, nullptr);
	EXPECT_EQ(text->getFontFamily(), SHARP_GLYPH_FONT_PATH);
}

TEST_F(GlyphRenderFixture, MeasureUsesTheFontAndCodePointsOfTheStyle)
{
	guillaume::systems::MeasureGlyph measureGlyph { ressourceProvider,
													*engine };
	measureGlyph.bindComponentRegistry(componentRegistry);
	engine->textMeasurement = { 12.0f, 34.0f };

	glyph().setStyle(guillaume::components::Glyph::Style::Rounded);
	measureGlyph.update(entityIdentifier);

	measureGlyph.unbindComponentRegistry();

	EXPECT_EQ(engine->lastMeasuredFontPath, ROUNDED_GLYPH_FONT_PATH);
	EXPECT_EQ(engine->lastMeasuredContent, "B");
	EXPECT_FLOAT_EQ(bound().getWidth(), 12.0f);
	EXPECT_FLOAT_EQ(bound().getHeight(), 34.0f);
}

TEST_F(GlyphRenderFixture, ChangingTheStyleReMeasures)
{
	guillaume::systems::MeasureGlyph measureGlyph { ressourceProvider,
													*engine };
	measureGlyph.bindComponentRegistry(componentRegistry);
	engine->textMeasurement = { 24.0f, 24.0f };

	measureGlyph.update(entityIdentifier);
	componentRegistry.resetChangedFlags();

	glyph().setStyle(guillaume::components::Glyph::Style::Sharp);

	EXPECT_TRUE(componentRegistry.hasChanged(entityIdentifier));

	measureGlyph.update(entityIdentifier);

	measureGlyph.unbindComponentRegistry();

	// The style is part of the cache key: the second style is measured
	// instead of reusing the Outlined size.
	EXPECT_EQ(engine->measureTextCallCount, 2U);
	EXPECT_EQ(measureGlyph.size(), 2U);
	EXPECT_EQ(engine->lastMeasuredFontPath, SHARP_GLYPH_FONT_PATH);
	EXPECT_EQ(engine->lastMeasuredContent, "C");
}
