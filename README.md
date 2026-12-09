# RGB Whimsical Collision Machines

- a real-time Rube Goldberg machine viewer. 

## Build and run

1. Open the top-level [CMakeLists.txt](CMakeLists.txt) in Qt Creator and select a desktop Qt 6 kit with OpenGL Widgets
2. Build and run the `RubeGoldberg` target
3. Click **Upload Scene File** and open [final_scene-2.json](simulation_scenefiles/final_scene-2.json)

## Rendering controls

| Sidebar | What is it? |
| --- | --- |
| **Extra Credit 1** | Toggle directional shadows |
| **Extra Credit 2** | Toggle material textures |
| **Extra Credit 3** | Toggle depth of field |

## Camera controls

| Option | What is it? |
| --- | --- |
| **follow ball** | The camera aims at the marble and uses its horizontal momentum to choose which side to trail, unless at a switchback in which case it swings around gradually |
| **scene orbit** | The camera circles the scene along a spline |
| **besier** | The camera moves along a cubic Bezier curve while looking at the marble. |
| **fixed camera** | use camera position and viewing direction defined in the scene file. |

## Collaboration/References

We used [Project 5 viewer](rendering/realtime/src/mainwindow.cpp) as the frontend, from the Brown CS1230 course. Used Codex to help assemble the original machine and additional demo scenes and paths from the existing primitives, as well as to organize documentation. Also checked out *Physically Based Rendering*, 4th ed., “Bounding Volume Hierarchies.”
