#include "StealthHUD.h"
#include "RouteRecorder.h"
#include "CameraOptimizer.h"
#include "Engine/Canvas.h"
#include "Kismet/GameplayStatics.h"

void AStealthHUD::BeginPlay()
{
    Super::BeginPlay();

    Recorder = Cast<ARouteRecorder>(
        UGameplayStatics::GetActorOfClass(
            this, ARouteRecorder::StaticClass()
        )
    );

    Optimizer = Cast<ACameraOptimizer>(
        UGameplayStatics::GetActorOfClass(
            this, ACameraOptimizer::StaticClass()
        )
    );
}

void AStealthHUD::DrawHUD()
{
    Super::DrawHUD();

    if (Canvas == nullptr)
    {
        return;
    }

    TArray<FString> Lines;
    Lines.Add(TEXT("CAMERA OPTIMIZER"));

    if (Recorder == nullptr || Optimizer == nullptr)
    {
        Lines.Add(TEXT("Missing recorder or optimizer."));
    }
    else
    {
        Lines.Add(FString::Printf(
            TEXT("Current crossover: %s"),
            *Optimizer->GetCrossoverLabel()
        ));

        Lines.Add(FString::Printf(
            TEXT("[1] Next crossover: %s"),
            *Optimizer->GetCrossoverLabel(true)
        ));

        Lines.Add(FString::Printf(
            TEXT("Current ML selection: %s  |  Current seed: %d"),
            Optimizer->IsModelSelectionEnabled() ? TEXT("On") : TEXT("Off"),
            Optimizer->GetRandomSeed()
        ));

        Lines.Add(FString::Printf(
            TEXT("[2] Next ML selection: %s"),
            Optimizer->IsModelSelectionEnabled(true) ? TEXT("On") : TEXT("Off")
        ));

        Lines.Add(FString::Printf(
            TEXT("[3] Next seed: %d"),
            Optimizer->GetRandomSeed(true)
        ));

        Lines.Add(FString::Printf(
            TEXT("Recorded samples: %d"),
            Recorder->GetRecordedPointCount()
        ));

        if (!Recorder->HasPreviousRoute())
        {
            Lines.Add(TEXT("No saved route yet."));
            Lines.Add(TEXT("Record a route for the next round."));
        }
        else
        {
            Lines.Add(FString::Printf(
                TEXT("Previous route samples: %d"),
                Recorder->GetPreviousPointCount()
            ));

            float InitialFitness = Optimizer->GetInitialBestFitness();
            float BestFitness = Optimizer->GetBestFitness();

            if (InitialFitness >= 0.f && BestFitness >= 0.f)
            {
                Lines.Add(TEXT("Previous route coverage:"));

                Lines.Add(FString::Printf(
                    TEXT("Initial population best: %.1f%%"),
                    InitialFitness
                ));

                Lines.Add(FString::Printf(
                    TEXT("GA best: %.1f%%"),
                    BestFitness
                ));

                float CoverageImprovement = BestFitness - InitialFitness;

                Lines.Add(FString::Printf(
                    TEXT("Coverage improvement: %+.1f pp"),
                    CoverageImprovement
                ));

                Lines.Add(FString::Printf(
                    TEXT("Visible samples: %d / %d"),
                    Recorder->GetVisiblePointCount(),
                    Recorder->GetPreviousPointCount()
                ));
            }
            else
            {
                Lines.Add(TEXT("Optimization result unavailable."));
            }
        }
    }

    Lines.Add(TEXT("N: Save route and start next round"));

    if (Recorder && Recorder->HasPreviousRoute())
    {
        Lines.Add(TEXT("R: Rerun saved route with next settings"));
    }

    float Width = 420.f;
    float LineHeight = 28.f;
    float Height = Lines.Num() * LineHeight + 24.f;

    float X = Canvas->ClipX - Width - 20.f;
    float Y = 20.f;

    if (X < 10.f)
    {
        X = 10.f;
    }

    DrawRect(
        FLinearColor(0.f, 0.f, 0.f, 0.8f),
        X, Y, Width, Height
    );

    for (int32 i = 0; i < Lines.Num(); i++)
    {
        DrawText(
            Lines[i],
            FLinearColor::White,
            X + 14.f,
            Y + 12.f + i * LineHeight
        );
    }
}