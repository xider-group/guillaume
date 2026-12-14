# Touch Input and the On-Screen Keyboard

## Status

Design note. It records where the interaction model stands, what a touch and
IME path has to add, and in which order. It is not a schedule: the dependency
order below is what matters, and nothing here promises a date. The note itself
changes no code; the components and systems it describes are follow-ups.

Umbrella issue: [#273](https://github.com/xider-group/guillaume/issues/273).
The platform work this depends on is tracked upstream, in utility and evan
(see [Upstream issues](#upstream-issues)).

## Where things stand

Guillaume is a desktop and XR UI today. A pointing device is always somewhere
on the surface before it presses anything, which is what hover styling is
built on; in XR, hands take that role.

- pointer position: `utility::event::MouseMotionEvent`, consumed by
  `systems::MouseMotion` and `systems::Drag`;
- pointer button: `utility::event::MouseButtonEvent`, consumed by
  `systems::MouseButton` and `systems::Overlay`;
- wheel: `utility::event::MouseWheelEvent`, consumed by `systems::Scroll`;
- keys: `utility::event::KeyboardEvent`, consumed by `systems::Focus`,
  `systems::KeyboardControl` and `systems::Overlay`;
- committed text: `utility::event::TextInputEvent`, consumed by
  `systems::TextInput`.

The two pointer events identify no device and carry no phase or timestamp:
`MouseButtonEvent` holds a position, a button and a pressed flag,
`MouseMotionEvent` a position. Two fingers are therefore indistinguishable
from one. The hand family (`systems::HandPoke`, `systems::HandPinch`,
`systems::HandSqueeze`, `systems::HandTrigger`, `systems::HandThumbStick`,
`systems::HandThumbRest`, `systems::HandButton`) covers the XR case with its
own event types.

Everything downstream is built on those events:

- **Hit testing starts from a mouse position.**
  `sources/systems/mouse_button.cpp:67` and
  `sources/systems/mouse_motion.cpp:63` turn the event position into a ray
  with `_engine.getView().viewPointToRay(position)`, then call
  `systems::hitTest` against the entity's `Transform` and `Bound`.
- **Widgets are wired for hover and for a left mouse button.**
  `systems::interaction::makeInteractive()`
  (`sources/systems/interaction_helpers.cpp:51-102`) gives every interactive
  widget a `MouseHoverInteraction`, a `HandHoverInteraction`, a
  `MouseButtonInteraction` on `Button::Left` and a `HandButtonInteraction` on
  `Button::A`, then stores the press and restyle callbacks.
- **Styling depends on hover.** `isHovered()`
  (`sources/systems/interaction_helpers.cpp:120-140`) drives
  `stateLayerColor()` (`:165-200`), so the state layer of a control follows the
  hover flag, not only the pressed one.
- **Scroll listens to the wheel.** `systems::Scroll`
  (`sources/systems/scroll.cpp:34`) is an
  `EventManager<utility::event::MouseWheelEvent>` that adds
  `offset * getScrollStep()` to `Scrollable::contentOffset` and clamps it.
  Entities that track hover only scroll while hovered (`:47-57`).
- **Focus moves with Tab.** `systems::Focus` subscribes to `KeyboardEvent`
  and its `cleanup()` traverses the focusables on `Tab` / `Shift+Tab`
  (`sources/systems/focus.cpp:326-345`). It also takes focus from a press
  found on `MouseButtonInteraction` / `HandButtonInteraction` / pinch / poke
  (`sources/systems/focus.cpp:168-230`).
- **Overlays close on Escape.** `systems::Overlay` reads the Escape scancode
  in `prepare()` (`sources/systems/overlay.cpp:56-60`) and dismisses the
  topmost overlay whose `dismissesOnEscape()` is set (`:247`).
- **Text entry needs a hardware keyboard.** `systems::TextInput` inserts
  `TextInputEvent` text into the focused `Text`
  (`sources/systems/text_input.cpp:31`, `:48-60`), and
  `systems::KeyboardControl` handles arrows, Home/End, Backspace and Delete
  from `KeyboardEvent`. Nothing in the repository calls
  `utility::Engine::requestTextInput()`, `cancelTextInput()` or
  `isTextInputAvailable()`: the command
  `grep -rn requestTextInput headers sources` returns nothing, and
  `TextEditingEvent` has no consumer either.
- **Accessibility is internal.** `components::Accessibility` holds the label,
  hint, role, selected/checked/expanded state, range value, live region and
  focus order, and `systems::Focus` and the widgets read it. Nothing
  publishes it to a platform accessibility service.
- **The touch token exists but only widens hit areas.**
  `theme::SpacingScale::MinTouchTarget = 48`
  (`headers/guillaume/theme/tokens.hpp:434`) with
  `SpacingScale::touchMargin(extent)` (`:448-457`) already grows the
  accessibility margin of a control that is smaller than 48 dp, through
  `Button::applyTouchTarget()` (`sources/systems/button.cpp:197-210`). No
  input path branches on the kind of pointer, and no control is *required* to
  reach the 48 dp.

In one frame, `Application::routine()` polls the engine, publishes each event
on the `event::EventBus`, and each input system takes **one** event of its
type per frame (`headers/guillaume/event/event_manager.hpp:83-90`); the rest
wait for the following frames.

## What a mouse mapping already gets right

If a platform turns a touch into a press at the touch-down point and a release
at the touch-up point, then today's code already: hits the entity under the
finger, runs its release handler (a tap activates a button), moves focus to it
through `Focus::update`, and shows the pressed state layer. That is the reason
the pointer event is worth adding as a *second* path rather than replacing the
mouse one.

## Why mapping touch onto mouse events is not enough

1. **Drag to scroll and fling.** `Scroll` only consumes `MouseWheelEvent`. A
   finger drag produces motion events, not wheel steps, so a list cannot be
   dragged; and there is no fling, because a fling needs the release velocity
   of one identified pointer (phase `Up` plus a timestamp), which no mouse
   event carries.
2. **Hover-free styling.** A touch has no hover. Keeping the mouse path means
   synthesising a hover at the touch-down point, which lights the hover state
   layer for the whole gesture and again under every later finger; dropping
   hover means `isHovered()` is always false, and `stateLayerColor()` loses the
   only "the user is on this control" highlight. Either way the styling rules
   need a third answer: *pressed without preceding hover*.
3. **Multi-touch.** With no pointer id, a pinch, a two-finger scroll or a
   two-finger tap is a sequence of unrelated positions. `MouseButtonEvent`
   cannot say *which* finger was released, so a gesture engine cannot be built
   above it.
4. **One event per frame per system.** Even with a correct single pointer, a
   touch panel produces bursts: with `EventManager` taking one event per frame,
   a 10-event burst costs 10 frames of latency unless the queue is drained
   deliberately. Any touch system has to decide its draining policy rather
   than inherit the mouse one.
5. **Keyboard focus and Back.** A tap can focus today only because the mouse
   mapping turns it into a pressed left button that `Focus::update` reads; a
   `PointerEvent` path must keep that, or tap focus is lost. `Tab` has no
   phone equivalent, and the system Back gesture has to become the Escape that
   overlays and dialogs already understand. Neither is expressible with the
   current events.
6. **The on-screen keyboard.** A soft keyboard is raised by the host, not by a
   key event. Without `Engine::requestTextInput()` the keyboard never appears,
   and without a view that can return text, `TextInputEvent` never arrives.
   Even with both, the keyboard covers the bottom of the surface and nothing
   in guillaume knows by how much, so the focused field ends up behind it.
7. **Accessibility.** A screen reader drives the UI with its own focus and
   activation path, and reads role, label and state from the platform's
   accessibility tree. Widgets that only respond to ray-cast mouse presses
   are invisible to it, and store-quality mobile builds are required to be
   reachable.

## The pointer event

Utility already defines the event this needs:
`utility::event::PointerEvent`
(`headers/utility/event/pointer_event.hpp`, added by
[utility#135](https://github.com/xider-group/utility/issues/135) and
documented by [utility#136](https://github.com/xider-group/utility/issues/136)
in utility's `docs/ARCHITECTURE.md`, "Input Model"). It carries:

- a `PointerId`, stable for the duration of one touch and released after
  `Phase::Up` or `Phase::Cancel`;
- a `Phase`: `Down`, `Move`, `Up`, `Cancel`;
- a `Kind`: `Touch`, `Mouse`, `Pen`;
- a `SurfacePosition` in surface pixels, origin top-left;
- a normalised `pressure`, `0` when the device does not report it;
- a monotonic `timestamp` in milliseconds, meaningful as a difference.

The model is deliberately narrow: **mouse events remain the button contract**.
`PointerEvent` carries no button, so a platform may emit a position-only
pointer stream next to the mouse family, and a consumer picks one path per
physical input. That is what makes the addition non-breaking: `MouseButton`,
`MouseMotion`, `Scroll`, `Drag`, `Focus` and `Overlay` keep working unchanged
on desktop, while touch systems subscribe to `PointerEvent` and ignore any
mouse event synthesised from the same finger.

For guillaume the consumption is mechanical, because the event bus is
type-agnostic: `Application` publishes whatever the engine polls
(`headers/guillaume/application.hpp:102`), and a system derives from
`event::EventManager<utility::event::PointerEvent>` exactly like the mouse
systems do. No change to `event::EventBus` or `Application` is needed.

On the platform side, evan's Android input issue
([evan#205](https://github.com/xider-group/evan/issues/205)) is the place where
`AInputQueue` motion events become these fields; it is still open and it
covers the touch and key halves, not the keyboard.

## The text input contract

The same upstream work is done for text: `utility::Engine` has
`requestTextInput(const TextInputRequest &)`, `cancelTextInput()` and
`isTextInputAvailable()`, all virtual with a no-op / `false` default
([utility#137](https://github.com/xider-group/utility/issues/137)).
`TextInputRequest` carries the current UTF-8 text, the selection as byte
offsets and a layout hint (`Text`, `Number`, `Multiline`). Text flows the
other way through the existing events: committed text as `TextInputEvent`,
incremental IME composition as `TextEditingEvent`.

Two things are still missing for a usable phone field, and they are tracked in
[utility#164](https://github.com/xider-group/utility/issues/164): a
`TextInputRequest` cannot say *where* the caret is on the surface, and the UI
cannot learn how much of the surface the keyboard covers. Without the second,
guillaume cannot keep the focused widget out from under the keyboard, because
it draws widgets into a scene rather than into a stack of views.

## Upstream issues

- utility [#164](https://github.com/xider-group/utility/issues/164): a caret
  rectangle on `TextInputRequest`, and the keyboard height on `Engine`.
- evan [#205](https://github.com/xider-group/evan/issues/205): `AInputQueue`
  touch and key events, as `PointerEvent`; `Cancel` on focus loss; Back as a
  key.
- evan [#241](https://github.com/xider-group/evan/issues/241): raise the
  Android on-screen keyboard, return committed text, report its height.

The pointer event and the keyboard request themselves already exist in
utility (issues #135, #136 and #137, all closed); only the caret rectangle,
the keyboard height and the evan side are open.

## Follow-ups, in dependency order

Each step below is a separate change. A step needs the one before it.

### 1. Touch interaction components and hover-free styling

- **Goal.** A touch can press a widget without pretending a mouse hovered
  over it first, and the visual state of a pressed control is defined for
  touch.
- **Where.** New components under `headers/guillaume/components/` mirroring
  `MouseButtonInteraction` (`TouchButtonInteraction` tracking pressed state by
  pointer id), new systems next to `sources/systems/mouse_button.cpp` deriving
  from `EventManager<PointerEvent>`, and
  `systems::interaction::makeInteractive()`
  in `sources/systems/interaction_helpers.cpp` to wire them for every widget;
  `isHovered()` / `stateLayerColor()` gain the pressed-without-hover answer.
  Reference counts per pointer id, so a second finger cannot release a press
  the first one started.
- **Done when.** A button activates on a `PointerEvent` `Down`/`Up` pair on
  the same id and the same entity, shows its pressed layer during the gesture,
  and a `Cancel` clears the pressed state. The mouse and hand paths are
  unchanged.

### 2. Scroll: drag and fling

- **Goal.** A finger drag scrolls a `Scrollable`, a release flings it, and the
  wheel still scrolls on desktop.
- **Where.** `sources/systems/scroll.cpp` gains a `PointerEvent` manager: a
  `Down` on a scrollable starts a drag, `Move` translates the surface delta
  into `contentOffset` using the entity's on-screen size, `Up` keeps the
  release velocity for a decaying fling, `Cancel` stops it. `Scrollable`
  already owns `contentOffset` and `clampOffset(viewport)`, and needs a fling
  state (velocity, decay) beside them. The hover gate (`:47-57`) becomes
  "hovered, or the pointer that started the drag".
- **Done when.** A drag with one pointer scrolls and clamps, a release glides
  and stops, a second finger's events are ignored, and the wheel path is
  untouched.

### 3. Tap focus and Back as Escape

- **Goal.** Tapping a focusable widget focuses it; the platform Back action
  dismisses overlays and dialogs exactly like Escape.
- **Where.** `systems::Focus` (`sources/systems/focus.cpp:168-230`) takes focus
  from a touch press as well as a mouse press — the press it reads comes from
  `MouseButtonInteraction` / `HandButtonInteraction` today, so it needs the
  touch interaction from step 1 — and `systems::Overlay`
  (`sources/systems/overlay.cpp:56-60`) treats the Back key code like the
  Escape scancode. The key mapping itself belongs to evan (evan#205); guillaume
  only has to accept it.
- **Done when.** A tap focuses the entity under the finger, Back closes the
  topmost dismissible overlay, and a keyboard-only desktop session behaves as
  before.

### 4. IME consumer in TextField and Search

- **Goal.** Focusing a `TextField` or a `Search` raises the host keyboard with
  the current text and selection, and the committed text edits the field.
- **Where.** A system on `components::Focus` calls
  `engine.requestTextInput(TextInputRequest)` on focus gain and
  `engine.cancelTextInput()` on focus loss, using `isTextInputAvailable()` to
  stay silent on hosts without a keyboard; `systems::TextInput` keeps
  consuming `TextInputEvent`, and gains a `TextEditingEvent` path that renders
  the composition instead of the field content. The caret rectangle and the
  keyboard height come from utility#164; until then the request carries text
  and selection only, and `KeyboardControl` keeps handling Backspace, Delete
  and arrows for a host keyboard that reports them.
- **Done when.** On a host with a keyboard, focusing a field raises it with
  the field content and selection, typing commits into the field, the
  composition is visible, and blurring hides it. On a host without one,
  nothing changes.

### 5. Accessibility bridge

- **Goal.** The platform accessibility service can read the UI and drive it.
- **Where.** A publisher that walks the scene and maps `AccessibilityRole`,
  label, hint, checked/selected state, range value, live region and focus
  order (`headers/guillaume/components/accessibility.hpp`) onto the platform's
  tree, plus the reverse path: an activate action reaches the widget's press
  handler, and a focus request reaches `systems::Focus`. This needs the
  pointer path from step 1 to exist, because that is where an external
  activation enters.
- **Done when.** A screen reader announces a button by its label and role,
  activates it, and follows focus order.

## The MinTouchTarget rule

`theme::SpacingScale::MinTouchTarget` is 48 dp, and a control must expose at
least that much *hit area* on both axes, whether or not its visible size is
that large.

- The margin comes from `SpacingScale::touchMargin(extent)`, which is `0` when
  the control is already wide enough.
- It is applied today through `Button::applyTouchTarget()`
  (`sources/systems/button.cpp:197-210`), which sets the accessibility margin
  of the hover interactions; `systems::hitMargin()`
  (`headers/guillaume/systems/hit_test.hpp:130-156`) is what grows the tested
  rectangle, so that margin is the hit area for every pointer and hand test.
- The rule for the touch work is that a new interactive control applies the
  same margin, and that a *new* touch path keeps honouring it: a touch test
  uses `hitMargin()` like the mouse and hand tests do, and never shrinks it
  because a finger is less precise than a mouse.
- Neighbouring targets must keep at least 8 dp of clear space, so the grown
  areas do not overlap; where they would, the visual size grows instead of the
  margin.

## Out of scope for this note

- Gesture recognition beyond what steps 1 to 3 need: long press, pinch and
  rotation on a 2D surface, double tap. They can be layered on the pointer
  event later without changing this plan.
- Pen-specific behaviour (pressure, tilt, eraser) beyond carrying `Kind::Pen`.
- Hover on a pen or a stylus held over the surface.
- Any platform code: evan owns the Android input and keyboard paths, utility
  owns the event and engine contracts.
