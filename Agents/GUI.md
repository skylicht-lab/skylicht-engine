# UI and GUI: basic controls and screen examples

This guide explains how to build a user interface with Skylicht's GUI elements and UI controls. It follows two complementary samples:

| Sample | Workflow | Examples |
| --- | --- | --- |
| [GUI](../Samples/GUI/Source/CViewDemo.cpp) | Import editor-designed `.gui` files and bind behavior to named elements | Category tabs, an item grid, settings, a name-entry dialog, and a loading popup |
| [LuckyDraw](../Samples/LuckyDraw/Source/CViewDemo.cpp) | Create the visual tree in C++ | Text, sprite buttons, a results list, and custom scrolling number reels |

Examples assume the `Skylicht` namespace, an initialized engine, and accessible sample assets. The snippets illustrate integration points rather than a complete application. See [Setup.md](Setup.md) and [Components.md](Components.md) for application and scene setup.

## 1. GUI visuals and UI behavior

Skylicht separates the visual tree from interactive behavior:

| Type | Responsibility |
| --- | --- |
| `CCanvas` | GameObject component that owns the GUI tree and its layout/render data |
| `CGUIElement` | A node with a rectangle, transform, parent, visibility, and layout settings |
| `CGUIText` | Render text using a font |
| `CGUIImage` / `CGUISprite` | Render a texture / an atlas frame |
| `CGUIRect` / `CGUIMask` | Render a colored rectangle / clip content |
| `UI::CUIContainer` | GameObject component owning UI controls and routing their input/updates |
| `UI::CUIBase` | Interactive wrapper around an existing GUI element |
| `UI::CUIButton`, `CUIListView`, and other controls | Add behavior to an element or subtree |
| `UI::CUIEventManager` | Route input across UI containers, manage pointer capture and keyboard focus |

Create `CCanvas` and `CUIContainer` with `GameObject::addComponent()`. Create GUI elements through the canvas and controls with constructors such as `new UI::CUIButton(container, element)`. Buttons, lists, and text boxes are not GameObject components.

A sprite or rectangle alone does not behave as a button. Conversely, creating a `CUIButton` does not draw a background or label: it wraps visuals that must already exist. The default button constructor finds children named `Background` and `Text` for its convenience APIs.

The samples also use Dear ImGui for debugging. The controls described here belong to Skylicht's runtime UI and are separate from ImGui windows/widgets.

## 2. Initialize input, canvas, camera, and rendering

Enable `BUILD_SKYLICHT_UI` and include the UserInterface module in the application build. Initialize the event manager before adding UI containers, as [SampleGUI.cpp](../Samples/GUI/Source/SampleGUI.cpp) does:

```cpp
#include "UserInterface/CUIEventManager.h"
#include "UserInterface/CUIContainer.h"

UI::CUIEventManager::createGetInstance();

// zone belongs to an existing scene.
CGameObject* guiObject = zone->createEmptyObject();
CCanvas* canvas = guiObject->addComponent<CCanvas>();
UI::CUIContainer* container = guiObject->addComponent<UI::CUIContainer>();

CGameObject* cameraObject = zone->createEmptyObject();
CCamera* guiCamera = cameraObject->addComponent<CCamera>();
guiCamera->setProjectionType(CCamera::OrthoUI);
```

Add the canvas before the container; container initialization looks for a canvas on the same GameObject. The event manager registers with the engine's event processor. With the normal Client input path, do not forward the same input to every control manually.

Update the scene and render the GUI each frame:

```cpp
scene->update();

// Render after the 3D scene if this is an overlay.
CGraphics2D::getInstance()->render(guiCamera);
```

SampleFW stores this camera through `CContext::setGUICamera()`. `CContext` is a framework helper; the renderer still needs a valid camera. Hit testing uses the canvas's render camera, so a visible tree that has never been rendered with the correct camera may also fail to receive pointer input.

Load the shaders used by the GUI and its fonts/textures before use. The samples call `initBasicShader()`; a staged application can load just the necessary UI shaders first, as described in [FirstInit.md](FirstInit.md). Handle viewport changes through the application's resize path and test both layout and hit testing after a resize.

## 3. Load a `.gui` file and bind controls

[GUI/CViewBase.cpp](../Samples/GUI/Source/CViewBase.cpp) creates the canvas/container, installs localization, imports a layout, and applies scaling:

```cpp
#include "Graphics2D/CGUIImporter.h"

// Set canvas->OnLocalize before import when localized text is needed.
if (!CGUIImporter::loadGUI("SampleGUIDemo/Main.gui", canvas))
{
    // Report the failure before binding controls to the missing layout.
    return;
}
canvas->applyGUIScale(1.0f);
canvas->updateEntities();

CGUIElement* element = canvas->getGUIByPath(
    "Canvas/Container/Items/btnShowHide");
if (element)
{
    UI::CUIButton* button = new UI::CUIButton(container, element);
    button->OnPressed = [](UI::CUIBase* sender)
    {
        // Toggle application state or open another screen.
    };
}
```

GUI paths are part of the layout's contract. After renaming or moving an editor node, update the corresponding C++ lookup. Check the result and use `dynamic_cast` when a specific visual type is required.

`applyGUIScale()` uses the canvas's design rectangle and screen dimensions. Its argument selects the width/height scaling blend: `0.0f` uses the width ratio and `1.0f` the height ratio. It is not an arbitrary zoom multiplier; the sample's `1.0f` does not mean scaling is disabled.

To find a child within a cloned item, use `item->getGUIByPath("Text")` or `canvas->getGUIByPath(item, "Text")`, rather than searching the whole canvas for one of many identically named children.

### Importer and exporter API overview

[`CGUIExporter.h`](../Projects/Skylicht/Engine/Graphics2D/CGUIExporter.h) and [`CGUIImporter.h`](../Projects/Skylicht/Engine/Graphics2D/CGUIImporter.h) provide static utilities for saving layouts, loading them, and copying GUI subtrees through serialized data.

| API | Purpose and result |
| --- | --- |
| `CGUIExporter::save(file, canvas)` | Write the canvas visual hierarchy as XML and attempt to write a companion path-info file; returns `bool` |
| `CGUIExporter::createSerializable(element)` | Create a snapshot of an element and its descendants; caller owns the returned `CObjectSerializable*` |
| `CGUIImporter::loadGUI(file, canvas)` | Load a layout synchronously, internally running the staged importer to completion; returns `bool` |
| `CGUIImporter::beginImport(file, canvas)` | Open the file and construct the initial hierarchy for staged loading; returns whether initialization succeeded |
| `CGUIImporter::updateLoadGUI()` | Advance the active staged import; returns `true` when finished |
| `CGUIImporter::getLoadingPercent()` | Read the active import's element-loading fraction, in the 0–1 range |
| `CGUIImporter::loadGUIToSerializable(file, canvas)` | Read a layout into caller-owned serializable data, or return `NULL`; the canvas supplies element-creation context |
| `CGUIImporter::loadGUIFromSerializable(data, canvas)` | Load a full serialized canvas-root tree into a canvas; returns `void` |
| `CGUIImporter::importGUI(canvas, parent, data, generateNewId)` | Instantiate a serialized element subtree under a parent; returns its new GUI root or `NULL` |
| `CGUIImporter::getSerializableByPath(data, path)` | Find a nested serialized node by child-name path; returns a borrowed pointer or `NULL` |
| `CGUIImporter::reset(canvas)` | Apply runtime root adjustments after loading; does not clear the canvas |

These APIs serialize GUI elements and their serializable properties. They do not serialize `CUIButton`/`CUIListView` wrappers, C++ callbacks, view objects, motions attached to UI wrappers, or arbitrary application state. Recreate those bindings after importing. Referenced fonts, images, sprite data, and other assets must still be accessible; saving `.gui` does not package them into the file.

### Save a canvas to a `.gui` file

```cpp
#include "Graphics2D/CGUIExporter.h"

// An illustrative writable output path; create its directory beforehand.
bool saved = CGUIExporter::save("SavedUI/Main.gui", canvas);
if (!saved)
{
    // Report that the layout could not be saved.
}
```

The exporter starts at `canvas->getRootElement()` and recursively serializes its children. In addition to `Main.gui`, it attempts to write `Main.txt` by replacing the extension. Despite the `.txt` extension, this companion file contains XML node names and paths, which can help when writing `getGUIByPath()` bindings. The current path-info traversal starts from the first child of the serialized canvas root; do not treat it as a complete inventory of arbitrary sibling trees.

`save()` returns `false` if it cannot create the main XML writer. The companion-file helper has no separate success result, so a `true` return is not confirmation that both files were written successfully. Use a writable application path rather than an asset archive, and validate saved output when implementing an editor or save workflow.

### Load a large layout across updates

For a loading screen that must keep rendering, begin an import once and advance it from the frame loop:

```cpp
// Begin once. loading is application-owned state retained between frames.
bool loading = CGUIImporter::beginImport("SampleGUIDemo/Main.gui", canvas);
if (!loading)
{
    // Handle failure; do not call updateLoadGUI() without an active import.
}
```

```cpp
// In subsequent updates, while the loading indicator continues to render.
if (loading)
{
    bool finished = CGUIImporter::updateLoadGUI();
    if (finished)
    {
        loading = false;
        canvas->applyGUIScale(1.0f);
        canvas->updateEntities();
        // Bind UI controls now that all element properties have loaded.
    }
    else
    {
        float fraction = CGUIImporter::getLoadingPercent();
        // Display fraction on an independent loading UI.
    }
}
```

This is incremental work on the calling thread, not a background I/O API. `beginImport()` still scans the file and builds the hierarchy synchronously; later steps deserialize a bounded number of elements, and individual asset loads may still take time. The current implementation uses a batch size of 10 elements per step.

The importer stores its active reader, canvas, and progress in shared file-level state. Run one staged GUI import at a time, keep its target canvas alive until completion, and do not interleave it with `loadGUI()` on another canvas. The public header exposes no cancellation API. Only call `getLoadingPercent()` during an active, nonempty import before completion: completion clears the element list used as its denominator. Track the completed state as 100% in application code.

### Clone a reusable GUI subtree in memory

This is the mechanism behind `CUIListView` item templates. Given a valid `source` element and `targetParent` on the destination canvas:

```cpp
#include "Graphics2D/CGUIExporter.h"
#include "Graphics2D/CGUIImporter.h"

CObjectSerializable* snapshot = CGUIExporter::createSerializable(source);
CGUIElement* copy = CGUIImporter::importGUI(
    canvas, targetParent, snapshot, true);
delete snapshot;

if (copy)
{
    UI::CUIButton* copiedButton = new UI::CUIButton(container, copy);
    copiedButton->OnPressed = [](UI::CUIBase* sender)
    {
        // Bind behavior for this new instance.
    };
}
```

`createSerializable()` captures the source's current serializable state and descendants. The snapshot can be reused for multiple imports while it remains alive; importing does not transfer its ownership. `importGUI(..., true)` regenerates IDs recursively for the new subtree. The default is `false`, which retains serialized IDs, so request new IDs when independent copies need unique identities. Names remain unchanged; use relative paths under each copy to find repeated child names.

The imported GUI tree belongs to the destination canvas hierarchy, while the snapshot belongs to the caller. Deleting the snapshot after import does not delete the imported elements. Recreate any required UI wrappers and callbacks explicitly, as shown above. Only wrap the root as a button when that subtree is actually a button layout.

### Read a serialized layout before instantiation

```cpp
CObjectSerializable* layout = CGUIImporter::loadGUIToSerializable(
    "SampleGUIDemo/Main.gui", canvas);
if (layout)
{
    CObjectSerializable* panel = CGUIImporter::getSerializableByPath(
        layout, "Canvas/Container/Items");
    // Inspect panel if non-NULL; it is borrowed from layout, not separately owned.

    // destinationCanvas is a prepared, empty canvas for the resulting screen.
    CGUIImporter::loadGUIFromSerializable(layout, destinationCanvas);
    delete layout;
    destinationCanvas->applyGUIScale(1.0f);
    destinationCanvas->updateEntities();
    // Rebind controls and callbacks on destinationCanvas.
}
```

`getSerializableByPath()` walks child names relative to the supplied serialized root, accepting `/` or `\` separators. Match the actual exported hierarchy; passing the full-canvas snapshot and passing a subtree snapshot require different relative paths. Do not delete the returned nested node separately from its owning tree.

`loadGUIToSerializable()` uses temporary GUI elements on the supplied canvas to obtain type-specific serialization structures, then removes them; it is not a pure file parser independent of GUI state. Run it with a valid canvas and supported GUI types on the normal GUI thread. `loadGUIFromSerializable()` expects the full root representation with a `Childs` hierarchy. Use `importGUI()` for a standalone subtree.

### Root adjustment, callbacks, and replacement

Full file loading and `loadGUIFromSerializable()` call `reset()` after loading. Outside editor mode, it resets root position, preserves the loaded dimensions as the canvas's design rectangle, sizes the root to the current screen, and makes the first root child transparent when that child is a `CGUIRect`. This is why the sample applies GUI scaling after import. `reset()` is not a removal or cancellation operation, and subtree `importGUI()` does not perform this full-canvas reset.

The importer invokes `canvas->OnGUILoaded(element)` as elements are loaded. Install that callback and `OnLocalize` before import if needed; avoid assuming the entire screen is ready inside a per-element callback. Bind controls that depend on multiple nodes after the complete import finishes.

Loading into an existing canvas does not automatically destroy its previous children or UI wrappers. For screen replacement, stop the outgoing screen's input/tweens and remove its owned GUI tree through the screen lifetime path, or load into a new canvas and hand it over once ready. Otherwise repeated loads can accumulate duplicate elements and callbacks that still reference the old screen.

Implementation references: [CGUIExporter.cpp](../Projects/Skylicht/Engine/Graphics2D/CGUIExporter.cpp), [CGUIImporter.cpp](../Projects/Skylicht/Engine/Graphics2D/CGUIImporter.cpp), and the template snapshot/import usage in [CUIListView.cpp](../Projects/Skylicht/UserInterface/UserInterface/CUIListView.cpp).

## 4. Text and fonts

LuckyDraw registers font faces during initialization, then creates `CGlyphFont` objects with different sizes. A basic label can be created as follows once its font file is accessible:

```cpp
CGlyphFreetype::getInstance()->initFont("Sans", "LuckyDraw/droidsans.ttf");

// Keep this application-owned font alive while GUI text uses it.
CGlyphFont* font = new CGlyphFont();
font->setFont("Sans", 30.0f);

CGUIText* title = canvas->createText(font);
title->setRect(core::rectf(0.0f, 0.0f, 600.0f, 60.0f));
title->setAlign(EGUIHorizontalAlign::Center, EGUIVerticalAlign::Middle);
title->setPosition(core::vector3df(0.0f, -150.0f, 0.0f));
title->setTextAlign(EGUIHorizontalAlign::Center, EGUIVerticalAlign::Middle);
title->setColor(SColor(255, 255, 255, 255));
title->setText("Choose an item");
```

`setAlign()` positions the element according to its parent layout; `setTextAlign()` aligns glyphs inside the text rectangle. Changing one does not replace the other. Size the rectangle for the intended font and content, and use `setMultiLine(true)` when multiline text is required.

`setText()` accepts narrow and wide strings; the sample also uses wide strings for profile names. Make sure the selected font covers the characters required by every supported language. `CGUIText::setTextStrim()` is available for the engine's trimmed-text path; the spelling is part of the API.

For imported text, [CViewBase::onLocalize](../Samples/GUI/Source/CViewBase.cpp) resolves `getTextId()`, falls back to the default text or key, and chooses `setText()` or `setTextStrim()`. See [Localize.md](Localize.md) for the full callback and language refresh flow. Updating a profile or prize value still requires application code to call `setText()`; there is no automatic binding to arbitrary C++ fields.

## 5. Build a button in C++

The following follows [LuckyDraw/CUIHelper.cpp](../Samples/LuckyDraw/Source/CUIHelper.cpp). Assume `frame` is a valid `SFrame*` and `font` is a live `CGlyphFont*`:

```cpp
#include "UserInterface/CUIButton.h"

core::rectf buttonRect(0.0f, 0.0f, frame->getWidth(), frame->getHeight());
CGUIElement* root = canvas->createElement(buttonRect);
root->setAlign(EGUIHorizontalAlign::Center, EGUIVerticalAlign::Middle);
root->setPosition(core::vector3df(0.0f, 100.0f, 0.0f));

CGUISprite* background = canvas->createSprite(root, frame);
background->setName("Background");

CGUIText* label = canvas->createText(root, font);
label->setName("Text");
label->setText("Spin");
label->setTextAlign(EGUIHorizontalAlign::Center, EGUIVerticalAlign::Middle);

UI::CUIButton* button = new UI::CUIButton(container, root);
button->OnPressed = [title](UI::CUIBase* sender)
{
    title->setText("Spinning...");
};
```

Create the `Background` and `Text` children before constructing the button so the default constructor can find them. `button->setLabel("Stop")` updates the discovered label; `getText()` and `getBackground()` allow direct customization. Check these pointers for imported layouts that may use different child names, or use the constructor accepting explicit background/text pointers.

For atlas frames created at runtime, LuckyDraw calls `CSpriteAtlas::addFrame()` and then `updateTexture()` before using the atlas. Keep the atlas and its frames alive while sprites and motions reference them. `CUIHelper` is a helper defined by the sample, not a built-in engine singleton.

### Hover and press feedback

```cpp
button->addMotion(UI::EMotionEvent::PointerHover,
    background, new UI::CAlphaMotion(0.8f));
button->addMotion(UI::EMotionEvent::PointerOut,
    background, new UI::CAlphaMotion());
button->addMotion(UI::EMotionEvent::PointerDown,
    new UI::CPositionMotion(2.0f, 2.0f, 0.0f))->setTime(0.0f, 50.0f);
button->addMotion(UI::EMotionEvent::PointerUp,
    new UI::CPositionMotion())->setTime(0.0f, 50.0f);
```

Motions can target the entire control or a particular visual child. Timing values above are milliseconds. The GUI sample also uses `CScaleMotion`, `CColorMotion`, and `CFrameMotion`. Configure these once when constructing the control; repeated setup can accumulate motions unless old ones are removed.

| API/event | Use |
| --- | --- |
| `OnPressed(CUIBase*)` | Handle an activated control |
| `OnPointerDown` / `OnPointerUp` | Handle raw pointer phases when needed |
| `setEnable(false)` | Disable interaction while keeping the visuals |
| `setVisible(false)` | Hide the control's underlying element and exclude it from normal interaction |
| `container->OnPressed` | Observe presses across a screen, for example shared feedback |

LuckyDraw changes Spin, Stop, Accept, and Ignore visibility according to application state. Keep the state transition in application code and update controls from that state, rather than relying on the displayed label to determine the current action.

## 6. Lists and grids

`CUIListView` adds scrolling, layout, and clipping to a viewport element. It takes an item template, serializes that template at construction, hides the original, and clones it for each `addItem()` call. Build all template children before constructing the list.

### A list created entirely in code

```cpp
#include "UserInterface/CUIListView.h"

core::rectf viewportRect(0.0f, 0.0f, 500.0f, 300.0f);
CGUIRect* viewport = canvas->createRect(viewportRect, SColor(180, 20, 20, 30));

core::rectf rowRect(0.0f, 0.0f, 500.0f, 50.0f);
CGUIElement* rowTemplate = canvas->createElement(viewport, rowRect);
rowTemplate->setName("Item");
CGUIText* rowLabel = canvas->createText(rowTemplate, rowRect, font);
rowLabel->setName("Text");
rowLabel->setTextAlign(EGUIHorizontalAlign::Left, EGUIVerticalAlign::Middle);

UI::CUIListView* list = new UI::CUIListView(container, viewport, rowTemplate);
list->setVertical(true);
list->setItemSpacing(4.0f);

for (int i = 0; i < 12; ++i)
{
    CGUIElement* row = list->addItem();
    if (!row)
        continue;
    CGUIText* text = dynamic_cast<CGUIText*>(row->getGUIByPath("Text"));
    if (text)
    {
        std::string name = "Result " + std::to_string(i + 1);
        text->setText(name.c_str());
    }
}
```

LuckyDraw's helper creates a blank 50-unit row template; `checkToShowListLuckyPeople()` adds text columns after each row is cloned. Either approach works: prepare a complete reusable template, or populate the returned row in application code.

The list creates its own mask and assigns it to added items. It updates item positions, scroll limits, drag motion, and inertia through the container's update path. `setVertical(false)` switches to a horizontal list. `setOffset(0.0f)` returns to the beginning and resets inertia speed.

### Bind an imported grid

The GUI sample uses a list for category tabs and a grid for item cards:

```cpp
#include "UserInterface/CUIGridView.h"

CGUIElement* viewport = canvas->getGUIByPath("Canvas/Container/Items/ListItems");
CGUIElement* itemTemplate = canvas->getGUIByPath("Canvas/Container/Items/ListItems/Item");
if (viewport && itemTemplate)
{
    UI::CUIGridView* grid = new UI::CUIGridView(container, viewport, itemTemplate);
    grid->setItemSpacing(8.0f, 8.0f);

    CGUIElement* item = grid->addItem();
    if (item)
    {
        CGUIText* text = dynamic_cast<CGUIText*>(item->getGUIByPath("Text"));
        if (text)
            text->setText("Item 1");
        CGUIImage* image = dynamic_cast<CGUIImage*>(item->getGUIByPath("Image"));
        if (image)
            image->setImage(itemTexture); // An already loaded ITexture*.
    }
}
```

`CUIGridView` inherits list scrolling and arranges cells in rows/columns according to dimensions and spacing. It does not infer application data or create item labels/images automatically.

### Clickable items and selection

Wrap an added row/cell with a button when it needs input:

```cpp
UI::CUIButton* itemButton = new UI::CUIButton(container, item);
itemButton->setSkipPointerEventWhenDrag(true);
itemButton->setToggleButton(true);
itemButton->OnToggle = [](UI::CUIBase* sender, bool selected)
{
    // Update selection visuals and application state.
};
```

Here `item` must be a valid added GUI element. `setSkipPointerEventWhenDrag(true)` allows a drag to cancel the item press so scrolling does not also select it. Use this for buttons inside scrolling lists/grids, as the GUI sample does.

Toggle mode does not create a radio group. The sample keeps a vector of buttons, turns other buttons off, and disables interaction on the selected one. `setToggle(value)` invokes `OnToggle` by default; use `setToggle(value, false)` when synchronizing state without invoking the callback, and update visuals explicitly in that case. Guard empty collections before selecting the first item.

### Refresh and remove items

Use `list->removeItem(row)` for one row and `list->clear()` to remove added rows. These methods also request removal of UI wrappers in the removed GUI subtrees. Clear application vectors of row/control pointers afterward; those pointers must no longer be used.

The template remains available after `clear()`. The implementation does not explicitly reset the scroll offset there, so call `setOffset(0.0f)` if a new dataset should start at the top. Each `addItem()` creates GUI nodes; this list is not automatically virtualized for a very large dataset. Consider paging or a dedicated recycling strategy when data volume demands it.

Source: [CUIListView.cpp](../Projects/Skylicht/UserInterface/UserInterface/CUIListView.cpp) and [CUIGridView.h](../Projects/Skylicht/UserInterface/UserInterface/CUIGridView.h).

## 7. Text input

[CViewPopupEnterName.cpp](../Samples/GUI/Source/CViewPopupEnterName.cpp) wraps `Canvas/Dialog/InputName` in a `CUITextBox`:

```cpp
#include "UserInterface/CUITextBox.h"

CGUIElement* inputRoot = canvas->getGUIByPath("Canvas/Dialog/InputName");
if (inputRoot)
{
    UI::CUITextBox* input = new UI::CUITextBox(container, inputRoot);
    input->setMaxLength(40);
    input->setText(L"Player");
    input->OnTextChanged = [input](UI::CUIBase* sender)
    {
        const wchar_t* value = input->getTextW();
        // Validate or copy the value into application state.
    };
}
```

The default constructor discovers `Background`, a `CGUIText` child named `Text`, and an optional `CGUIText` named `Hint`. A root rectangle without the text child is insufficient. The event manager handles focus and keyboard routing; focus/unfocus motions can change the background frame.

The sample reads `getTextW()` on confirmation, trims whitespace, and accepts only a nonempty name. Maximum length and visual editing are separate from application validation. Programmatic `setText()` updates the displayed value; do not assume it emits the same change notification as user editing. Verify text entry and the platform text-field integration on every target platform.

## 8. Sliders, switches, checkboxes, and progress

[CViewPopupSetting.cpp](../Samples/GUI/Source/CViewPopupSetting.cpp) demonstrates a settings dialog, while [CViewPopupLoading.cpp](../Samples/GUI/Source/CViewPopupLoading.cpp) demonstrates progress.

| Control | Named children discovered by the default constructor | Main API |
| --- | --- | --- |
| `UI::CUISlider` | `Background`, `FillBar`, `Handle` | `setValue()`, `getValue()`, `OnChanged(CUISlider*, float)` |
| `UI::CUISwitch` | `Background`, `HandleOff`, `HandleOn` | `setToggle()`, `OnChanged(CUISwitch*, bool)` |
| `UI::CUICheckbox` | `Background`, `Checked` | `setToggle()`, `OnChanged(CUICheckbox*, bool)` |
| `UI::CUIProgressBar` | `Background`, `Loading` | `setPercent()` |

Use the sample layouts as references for the required hierarchy and geometry. These constructors bind existing visuals; they do not generate a complete settings control from an empty element.

```cpp
// sliderRoot, switchRoot, checkboxRoot, and progressRoot are valid GUI nodes.
UI::CUISlider* slider = new UI::CUISlider(container, sliderRoot);
slider->setValue(0.5f, false);
slider->OnChanged = [](UI::CUISlider* sender, float value)
{
    // Apply a normalized setting such as volume.
};

UI::CUISwitch* option = new UI::CUISwitch(container, switchRoot);
option->setToggle(true, false);
option->OnChanged = [](UI::CUISwitch* sender, bool enabled)
{
    // Update the setting and any custom background visuals.
};

UI::CUICheckbox* checkbox = new UI::CUICheckbox(container, checkboxRoot);
checkbox->setToggle(true, false);

UI::CUIProgressBar* progress = new UI::CUIProgressBar(container, progressRoot);
progress->setPercent(0.75f);
```

Slider values and progress fractions use the 0–1 range, so `0.75f` means 75%. Keep supplied values in range. Setters that expose `invokeEvent` use `true` by default; pass `false` during initialization when a saved value should not trigger application side effects.

The settings sample changes the switch background using `switch-on` and `switch-off` atlas frames in `OnChanged`. The loading popup animates progress with a two-second tween for demonstration; a production loading screen should report actual loading progress, with any deliberate visual smoothing handled separately.

## 9. Layout, masks, and popups

### Placement and clipping

`setRect()` defines local bounds, `setPosition()` adds a local position, and `setAlign()` selects layout alignment. `setDock(EGUIDock::DockFill)` is useful for full-parent backgrounds. Docked elements can be driven by margins; moving them only through position may conflict with layout.

The GUI sample's show/hide panel animates `SMargin::Left` because the panel is docked left, calls `setMargin()`, and then `invalidate()`. It also assigns a `CGUIMask` to clip the moving panel. Masks affect visible content and are considered by UI hit testing; use them when content moves outside its viewport.

### Popup layers and input blocking

The GUI sample initializes three SampleFW view layers and uses matching canvas depths:

| View layer | Canvas depth | Role |
| --- | --- | --- |
| 0 | 0 | Main interface |
| 1 | 1 | Header |
| 2 | 2 | Popups |

Set the depth with `canvas->setSortDepth(depth)`. View layers manage view lifetimes; canvas depth determines GUI ordering and input priority between containers. They are separate settings. Higher-depth containers are tested first for pointer input.

For a modal popup, wrap its full-screen background in a `CUIBase` as well as wrapping the dialog controls. The loading sample uses this background wrapper to intercept touches. A rendered dim background alone does not establish a modal input boundary. Check keyboard focus separately so a previously focused text box is not left receiving input behind a popup.

The sample opens a dialog with `CViewManager::getInstance()->getLayer(2)->pushView<CViewPopupEnterName>()`. This is SampleFW navigation, not an API of `CCanvas` itself.

### In/out transitions

Configure motions on the popup's background/dialog wrappers, then start them through the container:

```cpp
dialog->addMotion(UI::EMotionEvent::In, new UI::CAlphaMotion(0.0f))
    ->setInverse(true)->setTime(0.0f, 200.0f);
dialog->addMotion(UI::EMotionEvent::Out, new UI::CAlphaMotion(0.0f))
    ->setTime(0.0f, 200.0f);
container->startInMotion();
```

On close, install `OnMotionOutFinish`, call `startOutMotion()`, and remove the view through its owner after the transition finishes. The sample container disables child interaction when starting out-motion. Keep scene/container updates running until completion; deleting the popup immediately prevents its closing motion from finishing.

Stop any separately registered tweens that capture the view or its GUI elements when that view closes early. The main GUI view explicitly stops its panel tween in its destructor; apply the same lifetime rule to loading animations and custom transitions.

## 10. Ownership and cleanup

`CUIBase` constructors register controls with their `CUIContainer`; the container owns and updates them. Do not add them a second time or directly delete a registered control while the container still holds it. Call `control->remove()` to request removal through the container. Removal is deferred; stop using the pointer immediately.

Removing a UI wrapper does not remove its underlying GUI tree. For rows, use the list's `removeItem()` or `clear()` so both row visuals and associated controls are removed. For a whole screen, remove its owner GameObject or destroy the owning scene through its normal lifetime path. [CViewBase](../Samples/GUI/Source/CViewBase.cpp) requests removal of its GUI GameObject when the view is destroyed.

GUI element pointers are borrowed from the canvas tree. Application-owned fonts, atlases, textures, callback targets, and custom scroller objects must remain valid while their users can update or render. Stop input/callbacks/tweens and release the GUI users before freeing those resources. Finish destroying UI containers before releasing `CUIEventManager`.

Callbacks often capture a view pointer or a control pointer. Queue screen changes through the owning framework and do not retain row pointers across a list rebuild. Shared model/profile changes can be broadcast through SampleFW's `onData()` flow, as the name-entry and header samples demonstrate.

## 11. Validation checklist

- **Visible but unresponsive controls:** check `BUILD_SKYLICHT_UI`, event manager initialization, container registration, enable/visibility state, render camera, and valid GUI paths.
- **Missing labels or incorrect styling:** check child names, fonts/glyph coverage, atlas lifetime, and the types returned by GUI lookup.
- **Wrong layout after resize:** check the design rectangle, `applyGUIScale()` policy, docking/margins, and viewport size.
- **Clicks while scrolling:** enable drag cancellation on item buttons and test with pointer/touch input.
- **Unexpected selection callbacks:** check `invokeEvent` arguments and explicit single-selection logic.
- **Input passing through a popup:** check canvas depth, a full-screen interactive background, and keyboard focus.
- **Crashes after closing or refreshing:** check tween/callback captures, stale item pointers, deferred removals, and resource lifetimes.

Use [Samples/GUI](../Samples/GUI/Source/CViewDemo.cpp) for complete imported layouts and popup navigation, and [Samples/LuckyDraw](../Samples/LuckyDraw/Source/CViewDemo.cpp) for complete C++ construction and state-driven screen behavior.
