# VRGEditorTools

Editor-only plugin that lets Claude read and edit Blueprint graphs in the **open** UE 4.27 editor, through Python remote execution. It is an `Editor` module, so it is never part of the `FSDGame` build or the pak.

## Pieces

- `Source/VRGEditorTools/`: `UVRGEditorToolsLibrary`, exposed to Python as `unreal.VRGEditorToolsLibrary`. Describe a Blueprint or graph, export (Ctrl+C text), import (Ctrl+V), add functions, parameters, variables and locals, remove functions, variables and locals, link or unlink pins, set pin defaults, remove or move nodes, compile, focus, format a graph with Blueprint Assist (`FormatGraph` = "Format All Events"; only for new graphs, it moves every linked node). Also outside graphs: `AddStructMember` (new member of a User Defined Struct, with a default), `AddComponent` (new component in an actor Blueprint's Components panel, under a parent, with a relative location/rotation; `describe-bp` now prints each component's parent and non-default transform), `DuplicateWidget` (designer copy-paste of a widget and its children, inserted right after it, with renames; widget variables stay variables) and `SetWidgetProperty` (a designer property from text, `Slot.X` for the slot). `CreatePoseAnimation` builds a one-frame AnimSequence (a fixed hand pose) from bone transforms, e.g. captured in game by the `VRGFistCapture` Lua mod (call it from `ue.py exec`, then save the asset with `unreal.EditorAssetLibrary.save_loaded_asset`). Types and conventions are documented in the header.
- `Scripts/ue.py`: command-line client (`py -3 ue.py --help`). It finds the running FSD editor, sends the job through a file in `FSD/Saved/VRGEditorTools/` and reads the result back from a file (the stock 4.27 client only reads 4 KB of reply).
- `Scripts/bp2pseudo.py`: turns `ue.py describe` output into compact pseudo-code (exec flow with inlined pure inputs, `goto [node]` at joins, `--ids` to keep node names). Much easier to read and diff than the raw describe output.
- Project setup: `PythonScriptPlugin` and `EditorScriptingUtilities` enabled in `FSD.uproject`, `bRemoteExecution=True` in `Config/DefaultEngine.ini`.

## Rules

- **`ue.py save` is the intended way to write to disk** (it compiles first and refuses a Blueprint with errors). But the user's editor has `SaveOnCompile=SoC_Always` (seen 2026-11-09), so `compile` saves the Blueprint too: only compile what is meant to be saved. `save` only handles Blueprints: save a struct with `unreal.EditorAssetLibrary.save_asset(path, False)` from `exec` (`save_loaded_asset` refuses struct objects), and save it before or with the Blueprints that use a new member. The user reviews the saved change with the editor's git diff. Each edit command is one undo step (Ctrl+Z).
- **Never edit through a commandlet** (`UE4Editor-Cmd -run=pythonscript`): on exit it saves every modified package silently. The module is `EditorNoCommandlet` (since 2026-11-11, for the Blueprint Assist dependency), so it isn't loaded in commandlets at all.
- After a paste, `describe` the new nodes: node names in the pasted text are kept when they don't collide, and links to nodes outside the pasted text are dropped (re-create them with `link`).
- Paste doesn't rebuild pins: the text must list every pin of each node (export a node of the same kind as a template). Nodes written this way for new native calls (`GetFSDGameUserSettings`, `StopAllCameraShakes`…) resolved and compiled fine on 2026-11-03.
- Linking a pin of an `Equal (Enum)` node resets its other pin's default (to the first enum value). Run `set` on enum defaults after the links, then `describe` to check.
- In `exec` scripts, never `+` two `unreal.Array` results (e.g. the two `get_dirty_*_packages()` lists): with an empty one it trips an engine assertion and crashes the editor (2026-11-09). Convert with `list()` first.
- Recompile the plugin after editing its C++: the editor must be closed, then run `Build.bat FSDEditor Win64 Development -Project=...` (see the VRG `CLAUDE.md`).
- **`describe` with an empty graph name crashed the editor** (2026-11-27, null graph in `CollectNodes`; came from a blank line in a scripted loop over graph names). Fixed: `CollectNodes` refuses a null graph, and `ue.py` rejects an empty GRAPH argument.
- **`set-widget` on a CheckBox crashed the editor** (2026-11-15, `Assertion failed: IsValid()` in `SharedPointer.h`): `SetWidgetProperty` called `SynchronizeProperties` on a designer template that has no Slate widget, and `UCheckBox` dereferences it. Fixed: it only syncs when `GetCachedWidget()` is valid. The designer value is still set; the preview refreshes on the next compile.

- **`set-asset ASSET PROPERTY [VALUE]`** (2026-11-25) reads or sets any asset property from UE export text, including properties Python can't reach (e.g. a Font's `CompositeFont`; dotted paths go into structs: `CompositeFont.FallbackTypeface`). It also reads widget designer templates by full path (`/Game/…/WBP.WBP:WidgetTree.Name`), handy to read a value before `set-widget`. It doesn't save: use `save_asset` from `exec`. Pin defaults of type Text: `ue.py set` stores `NSLOCTEXT(...)` as a plain English string, not a localized one; paste the node with `DefaultTextValue=NSLOCTEXT(...)` instead.
- **`add-dispatcher BP NAME`** (2026-12-04) adds an event dispatcher without parameters (used for the dummy `SCREEN_CharacterSelection_Base.Back`; a dummy with another parent: set the factory's `parent_class` before `create_asset`). Several function outputs: repeat the flag (`--out Location:vector --out Rotation:rotator`), not a comma list. Pasted nodes and comment boxes can land offset from the given position: `move` them afterwards.
- **`add-override BP NAME`** (2026-12-04) overrides a parent function that returns a value (e.g. a widget's `OnKeyDown`) as a function graph, like the My Blueprint "Override" menu; then fill it with `paste`/`link`. Events without a return value don't need it: paste a `K2Node_Event`. New Widget Blueprints can be created from `exec` with `unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.WidgetBlueprint, unreal.WidgetBlueprintFactory())` (parent `UserWidget`, root `CanvasPanel`); a class default such as `is_focusable` is set on `unreal.get_default_object(cls)` and survives compile and save. With `MSYS_NO_PATHCONV=1` (needed for `/Game/...` arguments in Git Bash), give file arguments as `C:/...` paths.

## Examples

```bash
py -3 ue.py describe-bp VRUIManager
py -3 ue.py describe VRUIManager FindMapZoomDistance
py -3 ue.py -o nodes.txt export VRUIManager FindMapZoomDistance K2Node_CallFunction_0
py -3 ue.py add-function VRUIManager MyFunc --in "Window:object:WindowWidget" --out "Ok:bool"
py -3 ue.py paste VRUIManager MyFunc nodes.txt
py -3 ue.py link VRUIManager MyFunc K2Node_FunctionEntry_0.then K2Node_IfThenElse_0.execute
py -3 ue.py compile VRUIManager
py -3 ue.py focus VRUIManager MyFunc
```
