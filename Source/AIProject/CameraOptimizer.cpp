// Fill out your copyright notice in the Description page of Project Settings.


#include "CameraOptimizer.h"
#include "CameraMountPoint.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SceneComponent.h"
#include "SecurityCamera.h"
#include "RouteRecorder.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "HAL/PlatformTime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Crc.h"
#include "CameraCoverageModel.h"
#include "ExperimentSettingsSubsystem.h"
#include "Engine/GameInstance.h"

// Sets default values
ACameraOptimizer::ACameraOptimizer()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(
		TEXT("SceneRoot")
	);
}

// Called when the game starts or when spawned
void ACameraOptimizer::BeginPlay()
{
	Super::BeginPlay();

	const auto* Settings =
		GetGameInstance()->GetSubsystem<UExperimentSettingsSubsystem>();

	if (Settings && Settings->SelectedCrossover.IsSet())
	{
		CrossoverMethod = Settings->SelectedCrossover.GetValue();
	}

	NextCrossoverMethod = CrossoverMethod;

	if (Settings && Settings->SelectedMLSelection.IsSet())
	{
		bUseModelForSelection = Settings->SelectedMLSelection.GetValue();
	}

	bNextUseModelForSelection = bUseModelForSelection;

	if (Settings && Settings->SelectedSeed.IsSet())
	{
		RandomSeed = Settings->SelectedSeed.GetValue();
	}

	NextRandomSeed = RandomSeed;

	bMountPointsReady = CollectMountPoints();

	if (bMountPointsReady)
	{
		UE_LOG(LogTemp, Display,
			TEXT("Found %d mount points. Ready for %d cameras."),
			MountPoints.Num(),
			CameraCount
		);

		// let the route load first
		GetWorld()->GetTimerManager().SetTimerForNextTick(
			this, &ACameraOptimizer::CreateCameras
		);
	}
}

// Called every frame
void ACameraOptimizer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

bool ACameraOptimizer::CollectMountPoints()
{
	MountPoints.Empty();

	TArray<AActor*> FoundPoints;
	UGameplayStatics::GetAllActorsOfClass(
		this, ACameraMountPoint::StaticClass(), FoundPoints
	);

	for (int32 i = 0; i < FoundPoints.Num(); i++)
	{
		ACameraMountPoint* Point =
			Cast<ACameraMountPoint>(FoundPoints[i]);

		if (Point != nullptr)
		{
			if (Point->MountID < 0)
			{
				UE_LOG(LogTemp, Error,
					TEXT("MountID cannot be negative."));
				MountPoints.Empty();
				return false;
			}

			MountPoints.Add(Point);
		}
	}

	if (CameraCount < 1 || MountPoints.Num() < CameraCount)
	{
		UE_LOG(LogTemp, Error,
			TEXT("Not enough mount points for the camera count."));
		MountPoints.Empty();
		return false;
	}

	// sort by ID
	for (int32 i = 0; i < MountPoints.Num() - 1; i++)
	{
		for (int32 j = i + 1; j < MountPoints.Num(); j++)
		{
			if (MountPoints[j]->MountID < MountPoints[i]->MountID)
			{
				ACameraMountPoint* Temp = MountPoints[i];
				MountPoints[i] = MountPoints[j];
				MountPoints[j] = Temp;
			}
		}
	}

	// check for repeated IDs
	for (int32 i = 1; i < MountPoints.Num(); i++)
	{
		if (MountPoints[i]->MountID == MountPoints[i - 1]->MountID)
		{
			UE_LOG(LogTemp, Error,
				TEXT("Duplicate MountID: %d"),
				MountPoints[i]->MountID
			);

			MountPoints.Empty();
			return false;
		}
	}

	return true;
}

void ACameraOptimizer::CreateCameras()
{
	ExactEvaluationCount = 0;
	ModelSelectionCount = 0;
	TrainingSamples.Reset();
	TrainIndices.Reset();
	ValidationIndices.Reset();
	TestIndices.Reset();
	OptimizationTimeMs = 0.0;

	if (CameraClass == nullptr)
	{
		UE_LOG(LogTemp, Error,
			TEXT("Choose a CameraClass on CameraOptimizer."));
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// use the first points for now
	for (int32 i = 0; i < CameraCount; i++)
	{
		FVector Location = MountPoints[i]->GetActorLocation();
		FRotator Rotation = MountPoints[i]->GetActorRotation();

		ASecurityCamera* NewCamera =
			GetWorld()->SpawnActor<ASecurityCamera>(
				CameraClass,
				Location,
				Rotation,
				SpawnParams
			);

		if (NewCamera == nullptr)
		{
			UE_LOG(LogTemp, Error,
				TEXT("Camera %d could not be created."), i);

			// remove the others if one fails
			for (int32 j = 0; j < SpawnedCameras.Num(); j++)
			{
				SpawnedCameras[j]->Destroy();
			}

			SpawnedCameras.Empty();
			return;
		}

		SpawnedCameras.Add(NewCamera);
	}

	UE_LOG(LogTemp, Display,
		TEXT("Created %d cameras."), SpawnedCameras.Num());

	RandomStream.Initialize(RandomSeed);

	Recorder = Cast<ARouteRecorder>(
		UGameplayStatics::GetActorOfClass(
			this, ARouteRecorder::StaticClass()
		)
	);

	if (Recorder == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("No RouteRecorder found."));
		return;
	}

	if (!Recorder->HasPreviousRoute())
	{
		CurrentLayout = CreateRandomLayout();
		ApplyLayout(CurrentLayout);

		UE_LOG(LogTemp, Display,
			TEXT("No saved route. Starting with random cameras."));
		return;
	}

	const double StartTime = FPlatformTime::Seconds();

	CreateInitialPopulation();

	if (!RunOptimization())
	{
		return;
	}

	OptimizationTimeMs = (FPlatformTime::Seconds() - StartTime) * 1000.0;
	SaveExperimentResult();

	if (bRunExactBenchmark)
	{
		RunExactBenchmark();
	}

	UE_LOG(LogTemp, Display, TEXT("ML samples: %d unique layouts from %d evaluations"),
		TrainingSamples.Num(), ExactEvaluationCount);

	UE_LOG(LogTemp, Display, TEXT("ML split: train %d, validation %d, test %d"),
		TrainIndices.Num(), ValidationIndices.Num(), TestIndices.Num());

	if (!bTrainModelDuringOptimization || GenerationCount < 2)
	{
		EvaluateCoverageBaseline();
		TrainCoverageModel();
	}
}
	float ACameraOptimizer::TrainCoverageModel()
	{
		if (TrainIndices.IsEmpty() || ValidationIndices.IsEmpty())
		{
			return -1.f;
		}

		CoverageModel.Initialize(TrainingSamples[TrainIndices[0]].Features.Num(), 12345);

	const int32 EpochCount = 100;
	const float LearningRate = 0.05f;
	TArray<int32> TrainingOrder = TrainIndices;
	FRandomStream ShuffleRandom(12345);

	for (int32 Epoch = 0; Epoch < EpochCount; Epoch++)
	{
		for (int32 i = TrainingOrder.Num() - 1; i > 0; i--)
		{
			const int32 OtherIndex = ShuffleRandom.RandRange(0, i);
			TrainingOrder.Swap(i, OtherIndex);
		}

		for (int32 Index : TrainingOrder)
		{
			const FCameraTrainingSample& Sample = TrainingSamples[Index];
			CoverageModel.TrainOne(Sample.Features, Sample.TargetCoverage, LearningRate);
		}
	}

	float TotalError = 0.f;
	for (int32 Index : ValidationIndices)
	{
		const FCameraTrainingSample& Sample = TrainingSamples[Index];
		const float Prediction = CoverageModel.Predict(Sample.Features);
		TotalError += FMath::Abs(Prediction - Sample.TargetCoverage);
	}

	const float ValidationMaePp = 100.f * TotalError / ValidationIndices.Num();

	UE_LOG(LogTemp, Display,
		TEXT("ML network: %d epochs, validation MAE %.2f pp"),
		EpochCount, ValidationMaePp);

	return ValidationMaePp;
}

FCameraLayout ACameraOptimizer::CreateRandomLayout()
{
	FCameraLayout Layout;
	TArray<int32> AvailablePoints;

	for (int32 i = 0; i < MountPoints.Num(); i++)
	{
		AvailablePoints.Add(i);
	}

	for (int32 i = 0; i < CameraCount; i++)
	{
		int32 Pick = RandomStream.RandRange(
			0, AvailablePoints.Num() - 1
		);

		Layout.MountIndices.Add(AvailablePoints[Pick]);

		// don't use the same point twice
		AvailablePoints.RemoveAt(Pick);

		int32 YawStep = RandomStream.RandRange(-1, 1);
		Layout.YawSteps.Add(YawStep);
	}

	return Layout;
}

void ACameraOptimizer::ApplyLayout(const FCameraLayout& Layout)
{
	for (int32 i = 0; i < SpawnedCameras.Num(); i++)
	{
		int32 PointIndex = Layout.MountIndices[i];
		ACameraMountPoint* Point = MountPoints[PointIndex];

		FRotator Rotation = Point->GetActorRotation();
		Rotation.Yaw += Layout.YawSteps[i] * 45.f;

		SpawnedCameras[i]->SetActorLocationAndRotation(
			Point->GetActorLocation(),
			Rotation
		);

		UE_LOG(LogTemp, Display,
			TEXT("Camera %d: MountID %d, yaw step %d"),
			i,
			Point->MountID,
			Layout.YawSteps[i]
		);
	}
}

int32 ACameraOptimizer::CountVisibleForBenchmark(const FCameraLayout& Layout)
{
	ApplyLayout(Layout);
	Recorder->EvaluatePreviousRoute();
	return Recorder->GetVisiblePointCount();
}

void ACameraOptimizer::RunExactBenchmark()
{
	if (CameraCount != 3)
	{
		UE_LOG(LogTemp, Warning, TEXT("Exact benchmark needs 3 cameras."));
		return;
	}

	const int32 DirectionsPerMount = 3;
	const int32 OptionCount = MountPoints.Num() * DirectionsPerMount;
	int32 TestedLayouts = 0;
	int32 BestVisible = 0;

	for (int32 A = 0; A < OptionCount; A++)
	{
		const int32 MountA = A / DirectionsPerMount;

		for (int32 B = (MountA + 1) * DirectionsPerMount; B < OptionCount; B++)
		{
			const int32 MountB = B / DirectionsPerMount;

			for (int32 C = (MountB + 1) * DirectionsPerMount; C < OptionCount; C++)
			{
				FCameraLayout Layout;
				Layout.MountIndices = { MountA, MountB, C / DirectionsPerMount };
				Layout.YawSteps = { A % 3 - 1, B % 3 - 1, C % 3 - 1 };

				const int32 Visible = CountVisibleForBenchmark(Layout);
				BestVisible = FMath::Max(BestVisible, Visible);
				TestedLayouts++;
			}
		}
	}

	const int32 GAVisible = CountVisibleForBenchmark(BestLayout);

	UE_LOG(LogTemp, Display,
		TEXT("Exact benchmark: %d layouts, optimum %d/%d, GA %d/%d, gap %d points"),
		TestedLayouts, BestVisible, Recorder->GetPreviousPointCount(),
		GAVisible, Recorder->GetPreviousPointCount(), BestVisible - GAVisible);
}

TArray<float> ACameraOptimizer::EncodeLayout(const FCameraLayout& Layout) const
{
	const int32 DirectionsPerMount = 3;

	TArray<float> Features;
	Features.Init(0.f, MountPoints.Num() * DirectionsPerMount);

	for (int32 i = 0; i < Layout.MountIndices.Num(); i++)
	{
		const int32 MountIndex = Layout.MountIndices[i];
		const int32 DirectionIndex = Layout.YawSteps[i] + 1;
		const int32 FeatureIndex = MountIndex * DirectionsPerMount + DirectionIndex;

		Features[FeatureIndex] = 1.f;
	}

	return Features;
}

float ACameraOptimizer::EvaluateCoverageBaseline() const
{
	if (TrainIndices.IsEmpty() || ValidationIndices.IsEmpty())
	{
		UE_LOG(LogTemp, Display, TEXT("ML baseline: not enough samples."));
		return -1.f;
	}

	float TotalCoverage = 0.f;
	for (int32 Index : TrainIndices)
	{
		TotalCoverage += TrainingSamples[Index].TargetCoverage;
	}

	const float MeanCoverage = TotalCoverage / TrainIndices.Num();

	float TotalError = 0.f;
	for (int32 Index : ValidationIndices)
	{
		const float ActualCoverage = TrainingSamples[Index].TargetCoverage;
		TotalError += FMath::Abs(MeanCoverage - ActualCoverage);
	}

	const float ValidationMae = TotalError / ValidationIndices.Num();

	UE_LOG(LogTemp, Display,
		TEXT("ML baseline: train mean %.2f%%, validation MAE %.2f pp"),
		MeanCoverage * 100.f, ValidationMae * 100.f);

	return ValidationMae * 100.f;
}

void ACameraOptimizer::LogModelTestError() const
{
	if (TrainIndices.IsEmpty() || TestIndices.IsEmpty())
	{
		UE_LOG(LogTemp, Display, TEXT("ML test: not enough samples."));
		return;
	}

	float TotalCoverage = 0.f;
	for (int32 Index : TrainIndices)
	{
		TotalCoverage += TrainingSamples[Index].TargetCoverage;
	}
	const float TrainMean = TotalCoverage / TrainIndices.Num();

	float BaselineError = 0.f;
	float ModelError = 0.f;

	for (int32 Index : TestIndices)
	{
		const FCameraTrainingSample& Sample = TrainingSamples[Index];
		const float Prediction = CoverageModel.Predict(Sample.Features);

		BaselineError += FMath::Abs(TrainMean - Sample.TargetCoverage);
		ModelError += FMath::Abs(Prediction - Sample.TargetCoverage);
	}

	const float BaselineMaePp = 100.f * BaselineError / TestIndices.Num();
	const float ModelMaePp = 100.f * ModelError / TestIndices.Num();

	UE_LOG(LogTemp, Display,
		TEXT("ML test: %d layouts, baseline MAE %.2f pp, network MAE %.2f pp"),
		TestIndices.Num(), BaselineMaePp, ModelMaePp);
}

void ACameraOptimizer::RecordTrainingSample(const FCameraLayout& Layout, float Coverage)
{
	TArray<float> Features = EncodeLayout(Layout);

	for (const FCameraTrainingSample& Sample : TrainingSamples)
	{
		if (Sample.Features == Features)
		{
			return;
		}
	}

	FCameraTrainingSample& NewSample = TrainingSamples.AddDefaulted_GetRef();
	NewSample.Features = MoveTemp(Features);
	NewSample.TargetCoverage = Coverage / 100.f;

	const int32 SampleIndex = TrainingSamples.Num() - 1;
	const int32 ByteCount = NewSample.Features.Num() * sizeof(float);
	const uint32 LayoutHash = FCrc::MemCrc32(NewSample.Features.GetData(), ByteCount);
	const uint32 Bucket = LayoutHash % 100;

	if (Bucket < 60)
	{
		TrainIndices.Add(SampleIndex);
	}
	else if (Bucket < 80)
	{
		ValidationIndices.Add(SampleIndex);
	}
	else
	{
		TestIndices.Add(SampleIndex);
	}
}

float ACameraOptimizer::EvaluateLayout(const FCameraLayout& Layout)
{
	if (Recorder == nullptr)
	{
		return -1.f;
	}

	ApplyLayout(Layout);
	Recorder->EvaluatePreviousRoute();

	float Coverage = Recorder->GetRouteCoverage();

	if (Coverage >= 0.f)
	{
		ExactEvaluationCount++;
		RecordTrainingSample(Layout, Coverage);
	}

	return Coverage;
}

void ACameraOptimizer::CreateInitialPopulation()
{
	Population.Empty();
	BestLayout = FCameraLayout();

	if (PopulationSize < 2)
	{
		UE_LOG(LogTemp, Error,
			TEXT("Population size must be at least 2."));
		return;
	}

	// try some layouts
	for (int32 i = 0; i < PopulationSize; i++)
	{
		FCameraLayout Layout = CreateRandomLayout();
		Layout.Fitness = EvaluateLayout(Layout);

		if (Layout.Fitness < 0.f)
		{
			UE_LOG(LogTemp, Error,
				TEXT("Starting population could not be evaluated."));
			Population.Empty();
			return;
		}

		Population.Add(Layout);

		if (Layout.Fitness > BestLayout.Fitness)
		{
			BestLayout = Layout;
		}

		UE_LOG(LogTemp, Display,
			TEXT("Layout %d: %.1f%%"),
			i + 1,
			Layout.Fitness
		);
	}

	// show the best one
	CurrentLayout = BestLayout;
	ApplyLayout(CurrentLayout);
	Recorder->EvaluatePreviousRoute();

	UE_LOG(LogTemp, Display,
		TEXT("Best starting layout: %.1f%%"),
		BestLayout.Fitness
	);
}

FCameraLayout ACameraOptimizer::SelectParent()
{
	int32 BestIndex = RandomStream.RandRange(
		0, Population.Num() - 1
	);

	// compare with two more
	for (int32 i = 0; i < 2; i++)
	{
		int32 Pick = RandomStream.RandRange(
			0, Population.Num() - 1
		);

		if (Population[Pick].Fitness > Population[BestIndex].Fitness)
		{
			BestIndex = Pick;
		}
	}

	return Population[BestIndex];
}

FCameraLayout ACameraOptimizer::Crossover(
	const FCameraLayout& ParentA,
	const FCameraLayout& ParentB)
{
	if (CrossoverMethod != ECrossoverMethod::UniformThenSinglePoint)
	{
		return CrossoverOnce(ParentA, ParentB, CrossoverMethod);
	}

	FCameraLayout FirstChild = CrossoverOnce(
		ParentA, ParentB, ECrossoverMethod::Uniform);

	if (CameraCount < 2)
	{
		return FirstChild;
	}

	if (RandomStream.RandRange(0, 1) == 0)
	{
		return CrossoverOnce(FirstChild, ParentA, ECrossoverMethod::SinglePoint);
	}

	return CrossoverOnce(FirstChild, ParentB, ECrossoverMethod::SinglePoint);
}

FCameraLayout ACameraOptimizer::CrossoverOnce(
	const FCameraLayout& ParentA,
	const FCameraLayout& ParentB,
	ECrossoverMethod Method)
{
	FCameraLayout Child;

	int32 SplitIndex = 0;
	bool bUseSinglePoint = Method == ECrossoverMethod::SinglePoint && CameraCount > 1;

	if (bUseSinglePoint)
	{
		SplitIndex = RandomStream.RandRange(1, CameraCount - 1);
	}

	for (int32 i = 0; i < CameraCount; i++)
	{
		int32 PointIndex = ParentA.MountIndices[i];
		int32 YawStep = ParentA.YawSteps[i];

		bool bUseParentB;

		if (bUseSinglePoint)
		{
			bUseParentB = i >= SplitIndex;
		}
		else
		{
			bUseParentB = RandomStream.RandRange(0, 1) == 1;
		}

		if (bUseParentB)
		{
			PointIndex = ParentB.MountIndices[i];
			YawStep = ParentB.YawSteps[i];
		}

		// fix repeated points
		if (Child.MountIndices.Contains(PointIndex))
		{
			TArray<int32> AvailablePoints;

			for (int32 j = 0; j < MountPoints.Num(); j++)
			{
				if (!Child.MountIndices.Contains(j))
				{
					AvailablePoints.Add(j);
				}
			}

			int32 Pick = RandomStream.RandRange(
				0, AvailablePoints.Num() - 1
			);

			PointIndex = AvailablePoints[Pick];
		}

		Child.MountIndices.Add(PointIndex);
		Child.YawSteps.Add(YawStep);
	}

	return Child;
}

void ACameraOptimizer::Mutate(FCameraLayout& Layout)
{
	for (int32 i = 0; i < Layout.MountIndices.Num(); i++)
	{
		// change a point
		if (RandomStream.FRand() < MutationRate)
		{
			TArray<int32> AvailablePoints;

			for (int32 j = 0; j < MountPoints.Num(); j++)
			{
				if (!Layout.MountIndices.Contains(j))
				{
					AvailablePoints.Add(j);
				}
			}

			if (AvailablePoints.Num() > 0)
			{
				int32 Pick = RandomStream.RandRange(
					0, AvailablePoints.Num() - 1
				);

				Layout.MountIndices[i] = AvailablePoints[Pick];
			}
		}

		// change the direction
		if (RandomStream.FRand() < MutationRate)
		{
			TArray<int32> OtherSteps;

			for (int32 Step = -1; Step <= 1; Step++)
			{
				if (Step != Layout.YawSteps[i])
				{
					OtherSteps.Add(Step);
				}
			}

			int32 Pick = RandomStream.RandRange(
				0, OtherSteps.Num() - 1
			);

			Layout.YawSteps[i] = OtherSteps[Pick];
		}
	}

	Layout.Fitness = -1.f;
}

bool ACameraOptimizer::RunOptimization()
{
	if (Population.Num() != PopulationSize || BestLayout.Fitness < 0.f)
	{
		UE_LOG(LogTemp, Error,
			TEXT("A valid starting population is needed."));
		return false;
	}

	if (GenerationCount < 0 || MutationRate < 0.f || MutationRate > 1.f)
	{
		UE_LOG(LogTemp, Error,
			TEXT("Check generation count and mutation rate."));
		return false;
	}

	CurrentGeneration = 0;
	InitialBestFitness = BestLayout.Fitness;

	BestFitnessHistory.Empty();
	BestFitnessHistory.Add(BestLayout.Fitness);

	bool bModelReadyForSelection = false;

	for (int32 Generation = 1; Generation <= GenerationCount; Generation++)
	{
		TArray<FCameraLayout> NewPopulation;

		// keep the best one
		NewPopulation.Add(BestLayout);

		while (NewPopulation.Num() < PopulationSize)
		{
			FCameraLayout ParentA = SelectParent();
			FCameraLayout ParentB = SelectParent();

			FCameraLayout Child = Crossover(ParentA, ParentB);
			Mutate(Child);

			if (bModelReadyForSelection && NewPopulation.Num() % 4 != 0)
			{
				float BestPrediction = CoverageModel.Predict(EncodeLayout(Child));

				for (int32 Extra = 0; Extra < 2; Extra++)
				{
					FCameraLayout Candidate = Crossover(ParentA, ParentB);
					Mutate(Candidate);

					const float Prediction = CoverageModel.Predict(EncodeLayout(Candidate));
					if (Prediction > BestPrediction)
					{
						Child = Candidate;
						BestPrediction = Prediction;
					}
				}

				ModelSelectionCount++;
			}

			Child.Fitness = EvaluateLayout(Child);

			if (Child.Fitness < 0.f)
			{
				UE_LOG(LogTemp, Error,
					TEXT("A new layout could not be evaluated."));
				return false;
			}

			NewPopulation.Add(Child);

			if (Child.Fitness > BestLayout.Fitness)
			{
				BestLayout = Child;
			}
		}

		Population = NewPopulation;
		CurrentGeneration = Generation;
		BestFitnessHistory.Add(BestLayout.Fitness);

		if (bTrainModelDuringOptimization && GenerationCount >= 2 &&
			Generation == GenerationCount / 2)
		{
			UE_LOG(LogTemp, Display,
				TEXT("ML checkpoint: generation %d, exact evaluations %d, train %d, validation %d"),
				Generation, ExactEvaluationCount, TrainIndices.Num(), ValidationIndices.Num());

			const float BaselineMae = EvaluateCoverageBaseline();
			const float ModelMae = TrainCoverageModel();

			if (ModelMae >= 0.f)
			{
				LogModelTestError();
			}

			bModelReadyForSelection = bUseModelForSelection &&
				BaselineMae >= 0.f && ModelMae >= 0.f && ModelMae < BaselineMae;
		}

		UE_LOG(LogTemp, Display,
			TEXT("Generation %d: best %.1f%%"),
			CurrentGeneration,
			BestLayout.Fitness
		);
	}

	CurrentLayout = BestLayout;
	ApplyLayout(CurrentLayout);
	Recorder->EvaluatePreviousRoute();

	UE_LOG(LogTemp, Display,
		TEXT("Finished optimization: %.1f%% -> %.1f%%"),
		InitialBestFitness,
		BestLayout.Fitness
	);

	UE_LOG(LogTemp, Display, TEXT("ML selection: %d children selected using predictions"),
		ModelSelectionCount);

	return true;
}

void ACameraOptimizer::SaveExperimentResult() const
{
	const FString FilePath = FPaths::Combine(
		FPaths::ProjectSavedDir(), TEXT("CameraExperiments_ML.csv"));

	FString CsvText;
	if (IFileManager::Get().FileSize(*FilePath) <= 0)
	{
		CsvText = TEXT("Crossover,Seed,Cameras,Population,Generations,MutationRate,")
			TEXT("RouteSamples,VisibleSamples,InitialBestPct,FinalBestPct,")
			TEXT("ExactEvaluations,TimeMs,TrainDuringGA,UseModelForSelection,ModelSelections");
		CsvText += LINE_TERMINATOR;
	}

	const FString MethodName = StaticEnum<ECrossoverMethod>()
		->GetNameStringByValue(static_cast<int64>(CrossoverMethod));

	CsvText += FString::Printf(
		TEXT("%s,%d,%d,%d,%d,%.4f,%d,%d,%.3f,%.3f,%d,%.3f"),
		*MethodName, RandomSeed, CameraCount, PopulationSize, CurrentGeneration,
		MutationRate, Recorder->GetPreviousPointCount(), Recorder->GetVisiblePointCount(),
		InitialBestFitness, BestLayout.Fitness, ExactEvaluationCount, OptimizationTimeMs);
	CsvText += FString::Printf(
		TEXT(",%d,%d,%d"),
		static_cast<int32>(bTrainModelDuringOptimization),
		static_cast<int32>(bUseModelForSelection),
		ModelSelectionCount);
	CsvText += LINE_TERMINATOR;

	const bool bSaved = FFileHelper::SaveStringToFile(
		CsvText, *FilePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
		&IFileManager::Get(), FILEWRITE_Append);

	if (!bSaved)
	{
		UE_LOG(LogTemp, Warning, TEXT("Could not write experiment results to %s"), *FilePath);
	}
}

void ACameraOptimizer::CycleNextCrossover()
{
	auto* Settings =
		GetGameInstance()->GetSubsystem<UExperimentSettingsSubsystem>();

	if (!Settings)
	{
		return;
	}

	switch (NextCrossoverMethod)
	{
	case ECrossoverMethod::Uniform:
		NextCrossoverMethod = ECrossoverMethod::SinglePoint;
		break;

	case ECrossoverMethod::SinglePoint:
		NextCrossoverMethod = ECrossoverMethod::UniformThenSinglePoint;
		break;

	case ECrossoverMethod::UniformThenSinglePoint:
		NextCrossoverMethod = ECrossoverMethod::Uniform;
		break;
	}

	Settings->SelectedCrossover = NextCrossoverMethod;
}

void ACameraOptimizer::ToggleNextMLSelection()
{
	auto* Settings =
		GetGameInstance()->GetSubsystem<UExperimentSettingsSubsystem>();

	if (!Settings || !bTrainModelDuringOptimization)
	{
		return;
	}

	bNextUseModelForSelection = !bNextUseModelForSelection;
	Settings->SelectedMLSelection = bNextUseModelForSelection;
}

void ACameraOptimizer::CycleNextSeed()
{
	auto* Settings =
		GetGameInstance()->GetSubsystem<UExperimentSettingsSubsystem>();

	if (!Settings)
	{
		return;
	}

	switch (NextRandomSeed)
	{
	case 42:
		NextRandomSeed = 12345;
		break;

	case 12345:
		NextRandomSeed = 2026;
		break;

	default:
		NextRandomSeed = 42;
		break;
	}

	Settings->SelectedSeed = NextRandomSeed;
}