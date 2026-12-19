#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"

class FCameraCoverageModel
{
public:
    void Initialize(int32 InputCount, int32 Seed)
    {
        NumInputs = InputCount;
        FRandomStream ModelRandom(Seed);

        InputWeights.SetNum(NumInputs * HiddenCount);
        HiddenBiases.Init(0.f, HiddenCount);
        OutputWeights.SetNum(HiddenCount);
        OutputBias = 0.f;

        const float InputLimit = FMath::Sqrt(6.f / (NumInputs + HiddenCount));
        const float OutputLimit = FMath::Sqrt(6.f / (HiddenCount + 1));

        for (float& Weight : InputWeights)
        {
            Weight = ModelRandom.FRandRange(-InputLimit, InputLimit);
        }

        for (float& Weight : OutputWeights)
        {
            Weight = ModelRandom.FRandRange(-OutputLimit, OutputLimit);
        }
    }

    float Predict(const TArray<float>& Features) const
    {
        float HiddenValues[HiddenCount];
        return Forward(Features, HiddenValues);
    }

    void TrainOne(const TArray<float>& Features, float Target, float LearningRate)
    {
        float HiddenValues[HiddenCount];
        const float Prediction = Forward(Features, HiddenValues);
        const float Error = Prediction - Target;
        const float OutputGradient = 2.f * Error * Prediction * (1.f - Prediction);

        for (int32 Hidden = 0; Hidden < HiddenCount; Hidden++)
        {
            const float Value = HiddenValues[Hidden];
            const float HiddenGradient =
                OutputGradient * OutputWeights[Hidden] * (1.f - Value * Value);

            for (int32 Input = 0; Input < NumInputs; Input++)
            {
                const int32 WeightIndex = Hidden * NumInputs + Input;
                InputWeights[WeightIndex] -= LearningRate * HiddenGradient * Features[Input];
            }

            HiddenBiases[Hidden] -= LearningRate * HiddenGradient;
            OutputWeights[Hidden] -= LearningRate * OutputGradient * Value;
        }

        OutputBias -= LearningRate * OutputGradient;
    }


private:
    static constexpr int32 HiddenCount = 16;

    float Forward(const TArray<float>& Features, float(&HiddenValues)[HiddenCount]) const
    {
        check(NumInputs > 0 && Features.Num() == NumInputs);

        float OutputSum = OutputBias;

        for (int32 Hidden = 0; Hidden < HiddenCount; Hidden++)
        {
            float HiddenSum = HiddenBiases[Hidden];

            for (int32 Input = 0; Input < NumInputs; Input++)
            {
                const int32 WeightIndex = Hidden * NumInputs + Input;
                HiddenSum += InputWeights[WeightIndex] * Features[Input];
            }

            const float HiddenValue = FMath::Tanh(HiddenSum);
            HiddenValues[Hidden] = HiddenValue;
            OutputSum += OutputWeights[Hidden] * HiddenValue;
        }

        return 1.f / (1.f + FMath::Exp(-OutputSum));
    }

    int32 NumInputs = 0;
    TArray<float> InputWeights;
    TArray<float> HiddenBiases;
    TArray<float> OutputWeights;
    float OutputBias = 0.f;
};