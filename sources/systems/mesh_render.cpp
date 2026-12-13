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

#include <vector>

#include <utility/graphic/model.hpp>

#include "guillaume/systems/mesh_render.hpp"

#include "guillaume/components/hierarchy.hpp"
#include "guillaume/systems/shape_mesh.hpp"
#include "guillaume/mesh_renderable.hpp"

namespace guillaume::systems
{
	namespace
	{
		/**
		 * @brief Get the orientation of the surface an entity is laid out
		 * on.
		 *
		 * The depth offset of a model follows the normal of the surface it
		 * sits on, not the model's own rotation: turning the model around
		 * must not move it behind that surface. A child sits on the plane
		 * of its parent, named in its components::Hierarchy, as
		 * systems::Layout reads it. An entity without a parent Transform
		 * has no surface of its own and keeps its own orientation, so it
		 * behaves as before.
		 * @param registry The registry holding the components.
		 * @param identifier The entity whose surface is wanted.
		 * @param orientation The entity's own orientation, the fallback.
		 * @return The orientation of the parent, or @p orientation when
		 * there is no parent Transform.
		 */
		utility::graphic::OrientationF layoutSurfaceOrientationOf(
			const ecs::ComponentRegistry &registry,
			const ecs::Entity::Identifier &identifier,
			const utility::graphic::OrientationF &orientation)
		{
			if (!registry.hasComponent<components::Hierarchy>(identifier)) {
				return orientation;
			}
			const auto parent =
				registry.getComponent<components::Hierarchy>(identifier)
					.getParentIdentifier();
			if (parent == ecs::Entity::InvalidIdentifier
				|| !registry.hasComponent<components::Transform>(parent)) {
				return orientation;
			}
			return registry.getComponent<components::Transform>(parent)
				.getPose()
				.getOrientation();
		}
	}	 // namespace

	MeshRender::MeshRender(
		std::shared_ptr<utility::RessourceProvider> ressourceProvider,
		utility::Engine &engine)
		: ecs::SystemFiller<components::Transform, components::Bound,
							components::Mesh>(ecs::Phase::Render)
		, _ressourceProvider(ressourceProvider)
		, _engine(engine)
	{
	}

	MeshRender::~MeshRender(void)
	{
		clear();
	}

	void MeshRender::prepare(void)
	{
		markAllUnused();
	}

	void MeshRender::cleanup(void)
	{
		removeUnused(_engine);
	}

	void MeshRender::update(const ecs::Entity::Identifier &entityIdentifier)
	{
		getLogger().debug()
			<< "Updating MeshRender system for entity " << entityIdentifier;
		if (!requireComponent<components::Transform>(entityIdentifier)
			|| !requireComponent<components::Bound>(entityIdentifier)
			|| !requireComponent<components::Mesh>(entityIdentifier)) {
			return;
		}

		// Nothing changed since the last upload: the engine object kept
		// from the previous frame is still correct, so skip the rebuild.
		// This is what keeps a static model from being loaded, scanned and
		// re-uploaded on every frame.
		if (keepIfUnchanged(getComponentRegistry().hasChanged(entityIdentifier),
							entityIdentifier)) {
			return;
		}

		const auto &transformComponent =
			getComponent<components::Transform>(entityIdentifier);
		const auto &modelComponent =
			getComponent<components::Mesh>(entityIdentifier);

		const std::string &meshPath	   = modelComponent.getMeshPath();
		const std::string &texturePath = modelComponent.getTexturePath();
		const auto &pose			   = transformComponent.getPose();

		getLogger().debug() << "Rendering model '" << meshPath
							<< "' for entity " << entityIdentifier;

		auto model = texturePath.empty()
			? _ressourceProvider->loadModel(meshPath, pose)
			: _ressourceProvider->loadModel(meshPath, pose, texturePath);

		if (!model) {
			getLogger().warning() << "Failed to load model '" << meshPath
								  << "' for entity " << entityIdentifier;
			return;
		}

		// The model's vertices are in its own local units, around its own
		// origin, and MeshRenderable draws vertices as given: move them into
		// the entity's box. The model is scaled to its fit size (see
		// components::Mesh::setFitSize), centred in the Bound, and rotated
		// with the entity, like the other renderers do.
		utility::graphic::PositionF localMin(0.0f, 0.0f, 0.0f);
		utility::graphic::PositionF localMax(0.0f, 0.0f, 0.0f);
		bool first = true;
		for (const auto &mesh: model->getMeshes()) {
			for (const auto &vertex: mesh->getVertices()) {
				const auto position = vertex.getPosition();
				for (std::size_t axis = 0; axis < 3; ++axis) {
					if (first || position[axis] < localMin[axis]) {
						localMin[axis] = position[axis];
					}
					if (first || position[axis] > localMax[axis]) {
						localMax[axis] = position[axis];
					}
				}
				first = false;
			}
		}
		const float scale = modelComponent.scaleFor(localMax[0] - localMin[0],
													localMax[1] - localMin[1]);
		const auto &bound = getComponent<components::Bound>(entityIdentifier);
		// The model has depth: move its centre toward the viewer by half its
		// depth, so it sits in front of the surface it is laid out on
		// instead of half inside it. The direction is the normal of that
		// surface, not the model's own rotated forward, so rotating the
		// model never sends it behind the surface.
		const float halfDepth = (localMax[2] - localMin[2]) * scale / 2.0f;
		const auto surfaceOrientation = layoutSurfaceOrientationOf(
			getComponentRegistry(), entityIdentifier, pose.getOrientation());
		const auto towardViewer =
			-surfaceOrientation.getForward() * (halfDepth + 1.0f);
		const utility::graphic::PositionF center =
			shape::pointInPlane(pose, bound.getWidth() / 2.0f,
								-bound.getHeight() / 2.0f)
				.translated(utility::graphic::PositionF(towardViewer));

		std::vector<utility::graphic::Mesh> meshes;
		meshes.reserve(model->getMeshes().size());
		for (const auto &mesh: model->getMeshes()) {
			std::vector<utility::graphic::VertexF> vertices;
			vertices.reserve(mesh->getVertices().size());
			for (auto vertex: mesh->getVertices()) {
				const auto position = vertex.getPosition();
				const utility::graphic::PositionF local(
					(position[0] - (localMin[0] + localMax[0]) / 2.0f) * scale,
					(position[1] - (localMin[1] + localMax[1]) / 2.0f) * scale,
					(position[2] - (localMin[2] + localMax[2]) / 2.0f) * scale);
				const auto rotated = shape::rotatePositionByQuaternion(
					local, pose.getOrientation());
				vertex.setPosition(utility::graphic::PositionF(
					center[0] + rotated[0], center[1] + rotated[1],
					center[2] + rotated[2]));
				vertices.push_back(vertex);
			}
			meshes.emplace_back(vertices, mesh->getIndices());
		}

		auto renderable = std::make_shared<MeshRenderable>(
			std::move(meshes),
			texturePath.empty() ? "default_material" : "image_" + texturePath);

		// A model whose meshes have no vertex (an empty or unreadable file)
		// would create a zero-size vertex buffer in the engine. Submit
		// nothing instead; the handle is left unused and cleanup() removes
		// the object a previous frame drew.
		if (!hasGeometry(*renderable)) {
			return;
		}

		RenderHandle *handle = find(entityIdentifier);
		if (handle == nullptr) {
			size_t objectId = _engine.createObject(renderable);
			insert(entityIdentifier,
				   RenderHandle { objectId, renderable, true });
		} else {
			if (!_engine.updateObject(renderable, handle->objectId)) {
				handle->objectId = _engine.createObject(renderable);
			}
			handle->renderable = renderable;
			handle->used	   = true;
		}
	}

}	 // namespace guillaume::systems
