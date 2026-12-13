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

#include <functional>

namespace guillaume
{

	template<InheritFromScene DefaultSceneType, InheritFromScene... SceneTypes>
		requires AllDistinct<DefaultSceneType, SceneTypes...>
	template<typename PhaseType>
	void Application<DefaultSceneType, SceneTypes...>::runPhase(
		PhaseType &phaseDefinition)
	{
		const ecs::Phase phase					= phaseDefinition.getPhase();
		const ecs::EntityTreeTraveler &traveler = phaseDefinition.getTraveler();

		this->getLogger().debug()
			<< "Running systems for phase: " << static_cast<int>(phase);
		for (const auto &system: _systemRegistry.getSystemsByPhase(phase)) {
			system->routine(_sceneManager->getActiveComponentRegistry(),
							_sceneManager->getActiveEntityRegistry(), traveler);
		}
	}

	template<InheritFromScene DefaultSceneType, InheritFromScene... SceneTypes>
		requires AllDistinct<DefaultSceneType, SceneTypes...>
	std::unique_ptr<utility::Engine>
		Application<DefaultSceneType, SceneTypes...>::requireEngine(
			std::unique_ptr<utility::Engine> engine)
	{
		if (engine == nullptr) {
			throw std::invalid_argument(
				"Application requires a non-null engine");
		}
		return engine;
	}

	template<InheritFromScene DefaultSceneType, InheritFromScene... SceneTypes>
		requires AllDistinct<DefaultSceneType, SceneTypes...>
	Application<DefaultSceneType, SceneTypes...>::Application(
		std::shared_ptr<utility::RessourceProvider> ressourceProvider,
		std::unique_ptr<utility::Engine> engine)
		: _engine(requireEngine(std::move(engine)))
		, _sceneManager(nullptr)
		, _eventBus()
		, _quitEventSubscriber(_eventBus)
		, _systemRegistry()
		, _systemPhases()
		, _ressourceProvider(std::move(ressourceProvider))
		, _theme(getActiveTheme())
		, _schemeRole(getActiveSchemeRole())
	{
		systems::registerCoreSystems(_systemRegistry, _eventBus, *_engine,
									 _ressourceProvider);
		_engine->setEventCallback(
			[this](std::shared_ptr<utility::event::Event> &event) {
				this->_eventBus.publish(std::move(event));
			});
		_sceneManager =
			std::make_unique<SceneManager<DefaultSceneType, SceneTypes...>>(
				_ressourceProvider, *_engine);
		_sceneManager->enterActiveScene();
	}

	template<InheritFromScene DefaultSceneType, InheritFromScene... SceneTypes>
		requires AllDistinct<DefaultSceneType, SceneTypes...>
	Application<DefaultSceneType, SceneTypes...>::~Application(void)
	{
	}

	template<InheritFromScene DefaultSceneType, InheritFromScene... SceneTypes>
		requires AllDistinct<DefaultSceneType, SceneTypes...>
	const Theme &
		Application<DefaultSceneType, SceneTypes...>::getTheme(void) const
	{
		return _theme;
	}

	template<InheritFromScene DefaultSceneType, InheritFromScene... SceneTypes>
		requires AllDistinct<DefaultSceneType, SceneTypes...>
	Theme &Application<DefaultSceneType, SceneTypes...>::getTheme(void)
	{
		return _theme;
	}

	template<InheritFromScene DefaultSceneType, InheritFromScene... SceneTypes>
		requires AllDistinct<DefaultSceneType, SceneTypes...>
	void Application<DefaultSceneType, SceneTypes...>::setTheme(
		const Theme &theme)
	{
		_theme = theme;
	}

	template<InheritFromScene DefaultSceneType, InheritFromScene... SceneTypes>
		requires AllDistinct<DefaultSceneType, SceneTypes...>
	ThemeSchemeRole
		Application<DefaultSceneType, SceneTypes...>::getSchemeRole(void) const
	{
		return _schemeRole;
	}

	template<InheritFromScene DefaultSceneType, InheritFromScene... SceneTypes>
		requires AllDistinct<DefaultSceneType, SceneTypes...>
	void Application<DefaultSceneType, SceneTypes...>::setSchemeRole(
		ThemeSchemeRole role)
	{
		_theme.getScheme(role);	   // throws for a value that is not a scheme
		_schemeRole = role;
	}

	template<InheritFromScene DefaultSceneType, InheritFromScene... SceneTypes>
		requires AllDistinct<DefaultSceneType, SceneTypes...>
	void Application<DefaultSceneType, SceneTypes...>::routine(void)
	{
		// Everything the frame does, from the systems to a scene entered
		// by a transition, resolves this application's theme. The guard
		// restores the theme that was active before, even when a system
		// throws, so two applications never share a theme.
		const ScopedActiveTheme activeTheme(_theme, _schemeRole);

		// The roots are placed once per scene entry (see
		// SceneManager::enterActiveScene), with the view captured then. From
		// then on only a bound change re-runs the placement: the view is
		// never read again, so a head or view movement still does not move
		// or rotate the roots, and a re-flow that computes the same poses
		// leaves the render caches keyed on entity state valid.
		// It runs before the phases so the Layout phase lays the children
		// out from the re-placed roots.
		_sceneManager->reflowActiveSceneRoots();
		this->getLogger().debug() << "Current view: " << _engine->getView();
		this->getLogger().debug()
			<< "Forward vector: "
			<< _engine->getView().getPose().getOrientation().getForward();

		_engine->pollEvents();
		_engine->clear();
		_engine->update();
		std::apply(
			[this](auto &...phaseDefinition) {
				(this->runPhase(phaseDefinition), ...);
			},
			_systemPhases);
		_sceneManager->getActiveComponentRegistry().resetChangedFlags();
		_sceneManager->processSceneTransition();
		_engine->present();
	}

	template<InheritFromScene DefaultSceneType, InheritFromScene... SceneTypes>
		requires AllDistinct<DefaultSceneType, SceneTypes...>
	bool Application<DefaultSceneType, SceneTypes...>::shouldQuit(void)
	{
		if (_quitEventSubscriber.hasPendingEvents()) {
			_quitEventSubscriber.getNextEvent();
			return true;
		}
		return false;
	}

	template<InheritFromScene DefaultSceneType, InheritFromScene... SceneTypes>
		requires AllDistinct<DefaultSceneType, SceneTypes...>
	int Application<DefaultSceneType, SceneTypes...>::run(void)
	{
		this->getLogger().info() << "Entering main loop";
		while (!shouldQuit()) {
			try {
				routine();
			} catch (const std::exception &exception) {
				this->getLogger().error()
					<< std::string("Application error: ") << exception.what();
				return EXIT_FAILURE;
			}
		}
		this->getLogger().info() << "Exiting main loop";
		return EXIT_SUCCESS;
	}
}	 // namespace guillaume
