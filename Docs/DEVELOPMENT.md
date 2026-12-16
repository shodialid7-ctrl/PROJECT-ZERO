# PROJECT ZERO — UE5 foundation

## Status
Source-only first-pass scaffold. Not compiled or play-tested in Unreal Engine.

## How to open
1. Install Unreal Engine 5, Visual Studio with Game development with C++ and required toolchain.
2. Clone this repository locally, then right-click PROJECT_ZERO.uproject → Generate Visual Studio project files (if available).
3. Open the .uproject with installed Unreal Engine 5; allow the engine to compile its C++ module.
4. Create a Basic level with floor, walls, lights, and Player Start. Set GameMode to ZeroGameMode.
5. Create Blueprint subclass of ZeroDoor and assign any Static Mesh to DoorMesh; place it on the map.
6. Press Play; WASD, mouse, Shift sprint, Ctrl crouch, F flashlight, E interact, Space jump.
7. For a keycard door, mark bRequiresKeycard. GiveKeycard is currently a Blueprint-callable test hook; keycard pickup is not implemented.

## Missing
No demo map, generator, inventory, anomaly, enemy AI, saving, menus, assets, packaged exe, or verified Windows build.
Blueprint subclass of ZeroDoor must have a visible mesh and collision for raycast interaction.
These features need real UE5 editor work and test results.

## Notes
Legacy Action/Axis mappings intentionally avoid requiring a prebuilt Enhanced Input content asset. Engine version has not been confirmed; compiler compatibility must be checked on the owner's machine.
