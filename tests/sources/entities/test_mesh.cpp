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

#include "entities/test_mesh.hpp"

#include <memory>
#include <cstddef>
#include <map>
#include <string>

#include <utility/ressource_provider.hpp>
#include <algorithm>
#include <limits>
#include <utility/graphic/color.hpp>

#include "guillaume/components/bound.hpp"
#include "guillaume/components/mesh.hpp"
#include "guillaume/components/transform.hpp"
#include "guillaume/ecs/component_registry.hpp"
#include "guillaume/ecs/entity_registry_container.hpp"
#include "guillaume/ecs/level_order_traveler.hpp"
#include "guillaume/entities/mesh.hpp"
#include "guillaume/mesh_renderable.hpp"
#include "guillaume/systems/measure_mesh.hpp"
#include "guillaume/systems/mesh_render.hpp"

#include "guillaume/entities/view.hpp"
#include "mocks/engine_mock.hpp"
#include "mocks/fake_system_io.hpp"

namespace guillaume::entities::tests
{
	namespace
	{
		/**
		 * @brief Path of the committed model used by the render tests.
		 */
		const std::string DEFAULT_MODEL_ASSET =
			"examples/evan/assets/models/teapot.obj";

		/**
		 * @brief Path of the committed texture used by the render tests.
		 */
		const std::string DEFAULT_TEXTURE_ASSET =
			"examples/evan/assets/textures/default_texture.png";

		/**
		 * @brief Default texture path a loaded model refers to.
		 */
		const std::string MODEL_TEXTURE_PATH = "textures/default_texture.png";

		/**
		 * @brief SystemIO test double that counts the assets it is asked for.
		 *
		 * A model file is read at most once per path because the provider
		 * caches it, so the count shows whether the render system asked for
		 * the model again.
		 */
		class CountingSystemIO: public guillaume::tests::FakeSystemIO
		{
			public:
			std::map<std::string, std::size_t>
				addCallCounts;	  ///< Loads requested per path

			std::shared_ptr<utility::File> add(const std::string &path) override
			{
				++addCallCounts[path];
				return guillaume::tests::FakeSystemIO::add(path);
			}
		};

		/**
		 * @brief Get the smallest Z of the world-space vertices of a mesh
		 * renderable.
		 * @param renderable The renderable to scan.
		 * @return The smallest Z, or the largest float when it has no
		 * vertex.
		 */
		float minimumVertexZ(const guillaume::MeshRenderable &renderable)
		{
			float minimum = std::numeric_limits<float>::max();
			for (const auto &mesh: renderable.getMeshes()) {
				for (const auto &vertex: mesh->getVertices()) {
					minimum = (std::min)(minimum, vertex.getPosition().getZ());
				}
			}
			return minimum;
		}

	}	 // namespace

	TEST_F(TestMesh, ConstructorConfiguresModelComponent)
	{
		ecs::ComponentRegistry registry;
		auto model = entities::Mesh::create(registry, "teapot.obj");

		const auto &component =
			registry.getComponent<components::Mesh>(model->getIdentifier());

		EXPECT_EQ(component.getMeshPath(), "teapot.obj");
	}

	TEST_F(TestMesh, SetPathsUpdateComponent)
	{
		ecs::ComponentRegistry registry;
		auto model = entities::Mesh::create(registry, "teapot.obj");

		model->setMeshPath("other.obj");
		model->setTexturePath("skin.png");

		const auto &component =
			registry.getComponent<components::Mesh>(model->getIdentifier());

		EXPECT_EQ(component.getMeshPath(), "other.obj");
		EXPECT_EQ(component.getTexturePath(), "skin.png");
	}

	TEST_F(TestMesh, ComponentIsTheSourceOfTruthForThePaths)
	{
		ecs::ComponentRegistry registry;
		auto model = entities::Mesh::create(registry, "teapot.obj");
		model->setTexturePath("skin.png");

		// The entity keeps no copy: the paths are in the component from
		// construction, and a direct component change is not reverted.
		auto &component =
			registry.getComponent<components::Mesh>(model->getIdentifier());
		EXPECT_EQ(component.getMeshPath(), "teapot.obj");
		EXPECT_EQ(component.getTexturePath(), "skin.png");

		component.setMeshPath("mutated.obj").setTexturePath("mutated.png");

		EXPECT_EQ(component.getMeshPath(), "mutated.obj");
		EXPECT_EQ(component.getTexturePath(), "mutated.png");
	}

	TEST_F(TestMesh, BuilderPresetBuildsAndRegistersModel)
	{
		ecs::ComponentRegistry registry;
		ecs::EntityRegistryContainer entityRegistry;

		entities::Mesh::Builder builder(registry, entityRegistry);

		auto model = builder.makeMesh(nullptr, "teapot.obj", "skin.png");

		ASSERT_NE(model, nullptr);
		EXPECT_NE(
			entityRegistry.getEntity<entities::Mesh>(model->getIdentifier()),
			nullptr);

		const auto &component =
			registry.getComponent<components::Mesh>(model->getIdentifier());

		EXPECT_EQ(component.getMeshPath(), "teapot.obj");
		EXPECT_EQ(component.getTexturePath(), "skin.png");
	}

	TEST_F(TestMesh, MeasureMeshSynchronizesBoundWithModelSize)
	{
		guillaume::tests::FakeSystemIO systemIo;
		systemIo.addFileFromDisk("teapot.obj", DEFAULT_MODEL_ASSET);
		systemIo.addFileFromDisk(MODEL_TEXTURE_PATH, DEFAULT_TEXTURE_ASSET);
		auto ressourceProvider =
			std::make_shared<utility::RessourceProvider>(systemIo);

		guillaume::systems::MeasureMesh measureModel(ressourceProvider);

		ecs::ComponentRegistry registry;
		ecs::EntityRegistryContainer entityRegistry;
		auto model = entities::Mesh::create(registry, "teapot.obj");
		entityRegistry.addEntity(model);

		ecs::LevelOrderTraveler traveler;
		measureModel.routine(registry, entityRegistry, traveler);

		const auto &bound =
			registry.getComponent<components::Bound>(model->getIdentifier());

		EXPECT_GT(bound.getWidth(), 0U);
		EXPECT_GT(bound.getHeight(), 0U);
	}

	TEST_F(TestMesh, MeshRenderCreatesMeshRenderable)
	{
		auto engineMock = std::make_unique<guillaume::tests::EngineMock>();
		guillaume::tests::EngineMock *enginePtr = engineMock.get();
		std::unique_ptr<utility::Engine> engine = std::move(engineMock);

		guillaume::tests::FakeSystemIO systemIo;
		systemIo.addFileFromDisk("teapot.obj", DEFAULT_MODEL_ASSET);
		systemIo.addFileFromDisk(MODEL_TEXTURE_PATH, DEFAULT_TEXTURE_ASSET);
		auto ressourceProvider =
			std::make_shared<utility::RessourceProvider>(systemIo);

		guillaume::systems::MeshRender modelRender(ressourceProvider, *engine);

		ecs::ComponentRegistry registry;
		auto model = entities::Mesh::create(registry, "teapot.obj");

		modelRender.bindComponentRegistry(registry);
		modelRender.update(model->getIdentifier());

		EXPECT_EQ(enginePtr->createObjectCallCount, 1);
		EXPECT_EQ(enginePtr->countCreated<guillaume::MeshRenderable>(), 1);
	}

	TEST_F(TestMesh, MeshRenderSkipsWhenModelCannotBeLoaded)
	{
		auto engineMock = std::make_unique<guillaume::tests::EngineMock>();
		guillaume::tests::EngineMock *enginePtr = engineMock.get();
		std::unique_ptr<utility::Engine> engine = std::move(engineMock);

		guillaume::tests::FakeSystemIO systemIo;
		auto ressourceProvider =
			std::make_shared<utility::RessourceProvider>(systemIo);

		guillaume::systems::MeshRender modelRender(ressourceProvider, *engine);

		ecs::ComponentRegistry registry;
		auto model = entities::Mesh::create(registry, "missing.obj");

		modelRender.bindComponentRegistry(registry);
		modelRender.update(model->getIdentifier());

		EXPECT_EQ(enginePtr->createObjectCallCount, 0);
	}

	TEST_F(TestMesh, MeshRenderSkipsUnchangedEntity)
	{
		auto engineMock = std::make_unique<guillaume::tests::EngineMock>();
		guillaume::tests::EngineMock *enginePtr = engineMock.get();
		std::unique_ptr<utility::Engine> engine = std::move(engineMock);

		CountingSystemIO systemIo;
		systemIo.addFileFromDisk("teapot.obj", DEFAULT_MODEL_ASSET);
		systemIo.addFileFromDisk(MODEL_TEXTURE_PATH, DEFAULT_TEXTURE_ASSET);
		auto ressourceProvider =
			std::make_shared<utility::RessourceProvider>(systemIo);

		guillaume::systems::MeshRender modelRender(ressourceProvider, *engine);

		ecs::ComponentRegistry registry;
		auto model			  = entities::Mesh::create(registry, "teapot.obj");
		const auto identifier = model->getIdentifier();

		modelRender.bindComponentRegistry(registry);
		modelRender.update(identifier);

		ASSERT_EQ(enginePtr->createObjectCallCount, 1);
		ASSERT_EQ(enginePtr->countCreated<guillaume::MeshRenderable>(), 1);
		const std::size_t meshLoads = systemIo.addCallCounts["teapot.obj"];
		ASSERT_EQ(meshLoads, 1u);

		registry.resetChangedFlags();
		modelRender.update(identifier);

		// Nothing changed: the model was not loaded again, no new
		// MeshRenderable was built and no object was uploaded.
		EXPECT_EQ(enginePtr->createObjectCallCount, 1);
		EXPECT_EQ(enginePtr->countCreated<guillaume::MeshRenderable>(), 1);
		EXPECT_EQ(enginePtr->updateObjectCallCount, 0);
		EXPECT_TRUE(enginePtr->updatedObjects.empty());
		EXPECT_EQ(systemIo.addCallCounts["teapot.obj"], meshLoads);

		// The unchanged update still marks the object used, so a full frame
		// around it keeps the handle.
		modelRender.prepare();
		modelRender.update(identifier);
		modelRender.cleanup();

		EXPECT_EQ(enginePtr->removeObjectCallCount, 0);
		EXPECT_EQ(modelRender.size(), 1u);
		modelRender.unbindComponentRegistry();
	}

	TEST_F(TestMesh, MeshRenderChangeAfterResetUploadsAgain)
	{
		auto engineMock = std::make_unique<guillaume::tests::EngineMock>();
		guillaume::tests::EngineMock *enginePtr = engineMock.get();
		std::unique_ptr<utility::Engine> engine = std::move(engineMock);

		guillaume::tests::FakeSystemIO systemIo;
		systemIo.addFileFromDisk("teapot.obj", DEFAULT_MODEL_ASSET);
		systemIo.addFileFromDisk(MODEL_TEXTURE_PATH, DEFAULT_TEXTURE_ASSET);
		auto ressourceProvider =
			std::make_shared<utility::RessourceProvider>(systemIo);

		guillaume::systems::MeshRender modelRender(ressourceProvider, *engine);

		ecs::ComponentRegistry registry;
		auto model			  = entities::Mesh::create(registry, "teapot.obj");
		const auto identifier = model->getIdentifier();

		modelRender.bindComponentRegistry(registry);
		modelRender.update(identifier);
		registry.resetChangedFlags();
		registry.getComponent<components::Transform>(identifier)
			.setPose(utility::graphic::PoseF(
				utility::graphic::PositionF(10.0f, 20.0f, 0.0f),
				utility::graphic::OrientationF()));
		modelRender.update(identifier);

		EXPECT_EQ(enginePtr->createObjectCallCount, 1);
		EXPECT_EQ(enginePtr->updateObjectCallCount, 1);
		EXPECT_EQ(enginePtr->countCreated<guillaume::MeshRenderable>(), 1);
		modelRender.unbindComponentRegistry();
	}

	TEST_F(TestMesh, MeshRenderKeepsRotatedModelInFrontOfItsPage)
	{
		auto engineMock = std::make_unique<guillaume::tests::EngineMock>();
		guillaume::tests::EngineMock *enginePtr = engineMock.get();
		std::unique_ptr<utility::Engine> engine = std::move(engineMock);

		guillaume::tests::FakeSystemIO systemIo;
		systemIo.addFileFromDisk("teapot.obj", DEFAULT_MODEL_ASSET);
		systemIo.addFileFromDisk(MODEL_TEXTURE_PATH, DEFAULT_TEXTURE_ASSET);
		auto ressourceProvider =
			std::make_shared<utility::RessourceProvider>(systemIo);

		guillaume::systems::MeasureMesh measureMesh(ressourceProvider);
		guillaume::systems::MeshRender modelRender(ressourceProvider, *engine);

		ecs::ComponentRegistry registry;
		auto model = entities::Mesh::create(registry, "teapot.obj");
		model->setFitSize(100.0f);
		const auto identifier = model->getIdentifier();

		// An opaque page at Z 0, with the fitted model as its only child.
		// The page is flat: everything it shows must stay in front of it.
		const float pageZ = 0.0f;
		auto page		  = entities::View::create(
			registry,
			utility::graphic::PoseF(
				utility::graphic::PositionF(0.0f, 0.0f, pageZ),
				utility::graphic::OrientationF()),
			utility::graphic::Color32Bit(255, 255, 255, 255), 0.0f,
			entities::View::Axis::Vertical,
			entities::View::MainAxisAlignment::Start,
			entities::View::CrossAxisAlignment::Start, 0.0f, 0.0f, true, 400.0f,
			true, 300.0f, { model });
		ASSERT_NE(page, nullptr);

		measureMesh.bindComponentRegistry(registry);
		measureMesh.update(identifier);

		modelRender.bindComponentRegistry(registry);
		modelRender.update(identifier);

		auto upright = std::dynamic_pointer_cast<guillaume::MeshRenderable>(
			enginePtr->lastCreated());
		ASSERT_NE(upright, nullptr);

		// Yaw 180: the model's own forward now points at the page, but its
		// depth offset must still follow the page normal.
		auto &transform =
			registry.getComponent<components::Transform>(identifier);
		auto pose = transform.getPose();
		pose.setOrientation(
			utility::graphic::OrientationF(0.0f, 1.0f, 0.0f, 0.0f));
		transform.setPose(pose);
		modelRender.update(identifier);

		auto flipped = std::dynamic_pointer_cast<guillaume::MeshRenderable>(
			enginePtr->lastUpdate());
		ASSERT_NE(flipped, nullptr);

		// Issue #277 reported this for a fitted model: yaw 0 put it at
		// Z +17.4..+71.4 while yaw 180 put it at Z -65.4..-11.5, behind
		// the page at Z 0, because the offset followed the model's own
		// rotated forward.
		EXPECT_GT(minimumVertexZ(*upright), pageZ);
		EXPECT_GT(minimumVertexZ(*flipped), pageZ);

		modelRender.unbindComponentRegistry();
		measureMesh.unbindComponentRegistry();
	}

}	 // namespace guillaume::entities::tests
