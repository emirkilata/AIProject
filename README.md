# Adaptive camera placement in a stealth game

This Unreal Engine 5.7 project uses a genetic algorithm (GA) to place three security cameras in a factory. The cameras start in a random layout on your first run. Walk through the factory and save your route. In the next round, the GA uses that route to look for camera positions and viewing angles that would have covered more of it.

## Run the Windows build

Download the standalone ZIP from the Google Drive link supplied with the assessment. Extract the entire ZIP, open the `Windows` folder and launch `AIProject.exe`. Leave the `AIProject` and `Engine` folders next to the executable. The packaged game runs without the Unreal Editor.

## Controls

| Key | Action |
| --- | --- |
| WASD / mouse | Move and look around. |
| 1 | Switch between Uniform, Single Point and Uniform Then Single Point for the next run. |
| 2 | Toggle ML-assisted candidate selection for the next run. |
| 3 | Cycle the random seed through 42, 12345 and 2026. |
| N | Save the route you just walked and start the next round. This overwrites the previous saved route. |
| R | Rerun the last saved route with the selected settings. The game discards any movement since the last save. |

On the HUD, **Current** shows the settings used for the results on screen. **Next** shows the settings the game will use on the next run. Your saved route is still there when you reopen the game.

## Try a controlled comparison

1. On a fresh installation, the HUD shows **No saved route yet**. Walk past a camera and behind cover, and watch **Recorded samples** go up as you move.
2. Press **2** to set **Next ML selection** to **Off**, then press **N**. Note the current crossover and seed, along with **Previous route samples** and **Visible samples**.
3. Press **2** to turn ML selection **On**, then press **R**. This reuses the same route, crossover and seed. Compare **Visible samples** and **GA best** across the two runs. The final scores can tie.

**GA best** is the percentage of saved route samples that at least one camera can see in the best layout the GA found. **Coverage improvement** measures how many percentage points that layout gained over the best member of the same run’s initial population. Use the two final **GA best** scores to measure the effect of ML selection.

## How the search works

Each candidate picks three distinct camera mounts from eight and assigns one of three horizontal orientations to each camera. To calculate fitness, the GA counts route samples that at least one camera can see within its range and viewing angle, after checking for walls and other obstacles. The GA uses tournament selection, crossover, mutation and elitism. The recorded experiments ran with a population of 20 for 20 generations and used 400 exact fitness evaluations per run.

The supervised neural network uses 24 mount-and-orientation features to predict route coverage. In the recorded comparison, the GA trained the network halfway through the run in both conditions. When ML selection is enabled, the GA can use the network to choose among candidate offspring if the network’s validation error is lower than the error of a baseline that always predicts the mean training coverage. The GA still evaluates the chosen offspring’s exact fitness.

## Experiment records

Exhaustive search checked all 1,512 layouts for the 111-sample route. In the best layout, the cameras covered 32 of the 111 samples. On that route, ML-assisted selection reached the optimum in 9 of 9 combinations of the three tested seeds and three crossover methods. With selection off, the GA reached it in 8 of 9. For Uniform crossover with seed 42, the visible sample count went from 30 with selection off to 32 with it on.

[Comparison table](Experiments/FactoryPlaytest01_111_Crossover_ML.md) · [111-sample run data](Experiments/FactoryPlaytest01_111_Crossover_ML.csv) · [74-sample run data](Experiments/FactoryRoute_74_UniformThenSinglePoint.csv)

After each completed optimization, the game appends the results to `CameraExperiments_ML.csv`. In the supplied Windows build, you’ll find it under `Windows/AIProject/Saved/` after a run. The CSV records the seed, crossover, coverage, evaluation count, runtime and number of candidates selected using model predictions.

## Open the source project

Install Unreal Engine **5.7**, Visual Studio 2022 with **Game development with C++**, and Git LFS. The repository uses Git LFS to store Unreal maps and assets.

```sh
git lfs install
git clone https://github.com/emirkilata/AIProject.git
cd AIProject
git lfs pull
```

Open `AIProject.uproject`. If Unreal prompts you to build the project modules, let it build them. The default map is `/Game/Maps/Lvl_FactoryStealth`. The main implementations are the [genetic optimizer](Source/AIProject/CameraOptimizer.cpp), [coverage prediction model](Source/AIProject/CameraCoverageModel.h) and [route recorder](Source/AIProject/RouteRecorder.cpp).

## Environment credit

The factory level uses assets from *Factory Environment Collection* by Denys Rutkovskyi. The project builds on the Unreal Engine Third Person template.
