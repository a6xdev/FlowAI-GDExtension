# FlowAI (v1.1)

## What is FlowAI
FlowAI is a hierarchical pathfinding system (HPA*) for Godot 4, designed for large-scale worlds with multiple simultaneous agents.

## Docs

- [FlowAI Concepts](docs/concepts.md)

## Installation 
1. Download the latest release from the Releases page
2. Copy the `addons/flowai/` folder into your project's `addons/` directory

## Quick How-To

1. Add a `FlowAIManager` node to your scene.
2. Select the `FlowAIManager` to access its action buttons in the **Inspector**.
3. Click **Add New Layer**.
4. A new `FlowAILayer` will be added to the **Scene Tree**. Select it to add a new `FlowAIPathnode`.
5. Select your new `FlowAIPathnode` and click **Add Next Pathnode** in the **Inspector**. Repeat this process to populate your scene with all the pathnodes you need.
6. Add a `FlowAIAgent3D` as a child of a `CharacterBody3D` and assign your target layer to the **Layer Name** property.
7. In your `CharacterBody3D` script, add the following code to test your NPC:

```gdscript
@onready var agent: FlowAIAgent3D = $FlowAIAgent3D

func _ready() -> void:
	agent.set_random_path(false)

func _physics_process(delta: float) -> void:
	if agent.is_path_complete():
		agent.set_random_path(false)

	var target: Vector3 = agent.get_next_pathnode_position()
	var direction: Vector3 = (target - global_position).normalized()
	velocity = direction * 10.0
	move_and_slide()
```

8. Run your scene to verify that the agent navigates along the pathnodes as expected.

## Building From Source
### Requirements
- Python 3.6+
- [SCons](https://scons.org/) 4.0+
- C++17 compiler (MSVC 2019+, GCC 9+, Clang 10+)
- [godot-cpp](https://github.com/godotengine/godot-cpp) (included as submodule)

### Setup
```bash
git clone --recursive https://github.com/a6xdev/FlowAI-GDExtension
cd flowai
git submodule add https://github.com/godotengine/godot-cpp
git submodule update --init --recursive
```

### Compile
Optional (IDE IntelliSense): If you are using Visual Studio / VS Code on Windows, update compilerPath in CppProperties.json to match your local MSVC installation:
```cpp
// Example:
"compilerPath": "C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC/18.xx.xxxxx/bin/Hostx64/x64/cl.exe",
```

Run SCons from the repository root, replacing ``<platform>`` with windows, linux, or macos:

```bash
# Debug (Development)
scons platform=<platform> target=template_debug

# Release (Production)
scons platform=<platform> target=template_release

# Or...
python -m SCons platform=<platform> target=template_debug -j6
```

### Output
The compiled binaries will be generated inside ``flow_ai_project/addons/FlowAI/bin/``.

To use the plugin in another project, copy the entire ``flow_ai_project/addons/FlowAI`` folder into your Godot project's ``addons/`` directory.