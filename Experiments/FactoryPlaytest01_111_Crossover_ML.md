# Camera placement on FactoryPlaytest01

The saved route contains 111 samples. Exhaustive search evaluated all 1,512 valid layouts and found that at most 32 samples could be seen (28.83%). Each GA run used three cameras, a population of 20, 20 generations, a mutation rate of 0.15 and 400 exact layout evaluations. Both conditions trained the network after generation 10. The switch controlled whether its predictions were used to choose offspring.

## First generation to reach 32 visible samples

Each cell shows the generation with model selection **off → on**. Generation 1 is the first offspring generation. Every run continued through generation 20.

| Crossover | Seed 42 | Seed 12345 | Seed 2026 |
|---|---|---|---|
| Uniform | Unreached (30/111) → 11 | 6 → 6 | 6 → 6 |
| Single Point | 14 → 17 | 5 → 5 | 13 → 16 |
| Uniform Then Single Point | 2 → 2 | 12 → 12 | 3 → 3 |

With model selection on, all nine crossover/seed combinations reached the optimum. With selection off, eight of nine reached it. Uniform with seed 42 gained two visible samples with model selection. Single Point took three additional generations with selection on for seeds 42 and 2026. These comparisons describe this route and these seeds.

## Run records

[Download the run data](FactoryPlaytest01_111_Crossover_ML.csv). The CSV preserves the 20 recorded rows for the 111-sample route from the experiment log, in their original order. The first 15 columns come from the in-game CSV. The added column, FirstOptimalGeneration, comes from the per-generation Unreal logs. An empty value means the run finished below 32 visible samples.

The table counts 18 distinct combinations. Two combinations at seed 2026 were recorded twice (Single Point with selection on, Uniform Then Single Point with selection off). The CSV retains both repetitions of each combination, including their individual timings.
