#include "SortingManager.h"

#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

ASortingManager::ASortingManager()
{
    PrimaryActorTick.bCanEverTick = true;
}

void ASortingManager::BeginPlay()
{
    Super::BeginPlay();

    // Input baðla (1,2,3,R,Space)
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
    {
        EnableInput(PC);

        if (InputComponent)
        {
            InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ASortingManager::OnKeyOne);
            InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ASortingManager::OnKeyTwo);
            InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ASortingManager::OnKeyThree);
            InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ASortingManager::OnKeyR);
            InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ASortingManager::OnKeySpace);
        }
    }

    GenerateRandomArray();
    SpawnBars();
    UpdateBars();

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            -1, 8.f, FColor::Green,
            TEXT("Sorting Manager Loaded | 1:BUBBLE  2:SELECTION  3:INSERTION  |  SPACE: Start  R: Reset")
        );
    }
}

void ASortingManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bIsSorting)
        return;

    TimeSinceLastStep += DeltaTime;
    if (TimeSinceLastStep < AnimationDelay)
        return;

    TimeSinceLastStep = 0.f;

    bool bContinue = false;

    switch (SortType)
    {
    case 1: bContinue = BubbleSortStep();     break;
    case 2: bContinue = SelectionSortStep();  break;
    case 3: bContinue = InsertionSortStep();  break;
    default: break;
    }

    UpdateBars();

    if (!bContinue)
    {
        bIsSorting = false;

        if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(
                -1, 4.f, FColor::Yellow,
                TEXT("Sorting Finished!")
            );
        }
    }
}

// -----------------------------------------------------
//  Input helper’lar
// -----------------------------------------------------

void ASortingManager::HandleInput(int32 Key)
{
    if (Key == 1) StartSorting(1);
    if (Key == 2) StartSorting(2);
    if (Key == 3) StartSorting(3);

    if (Key == 10) // Space
        bIsSorting = true;

    if (Key == 20) // R
    {
        bIsSorting = false;
        GenerateRandomArray();
        UpdateBars();
    }
}

void ASortingManager::OnKeyOne() { HandleInput(1); }
void ASortingManager::OnKeyTwo() { HandleInput(2); }
void ASortingManager::OnKeyThree() { HandleInput(3); }
void ASortingManager::OnKeySpace() { HandleInput(10); }
void ASortingManager::OnKeyR() { HandleInput(20); }

// -----------------------------------------------------
//  Array & Bars
// -----------------------------------------------------

void ASortingManager::GenerateRandomArray()
{
    Numbers.Empty();
    for (int32 i = 0; i < ArraySize; ++i)
    {
        Numbers.Add(FMath::RandRange(10, 90));
    }

    // State reset
    BubbleI = BubbleJ = 0;
    SelI = 0; SelJ = 1; SelMinIndex = 0;
    InsI = 1; InsJ = 0; InsKey = 0; bInsertionActive = false;
}

void ASortingManager::SpawnBars()
{
    // Eski barlarý sil
    for (AActor* Bar : Bars)
    {
        if (Bar)
        {
            Bar->Destroy();
        }
    }
    Bars.Empty();

    if (!CubeMesh || !GetWorld())
    {
        if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(
                -1, 5.f, FColor::Red,
                TEXT("CubeMesh atanmadý! Details'tan bir StaticMesh seçmelisin.")
            );
        }
        return;
    }

    for (int32 i = 0; i < ArraySize; ++i)
    {
        FVector Location(
            GetActorLocation().X + i * 120.f,
            GetActorLocation().Y,
            GetActorLocation().Z
        );

        AActor* Bar = GetWorld()->SpawnActor<AActor>(
            AActor::StaticClass(),
            Location,
            FRotator::ZeroRotator
        );

        if (!Bar)
            continue;

        UStaticMeshComponent* MeshComp =
            NewObject<UStaticMeshComponent>(Bar);

        MeshComp->RegisterComponent();
        MeshComp->SetStaticMesh(CubeMesh);

        if (BarMaterial)
        {
            MeshComp->SetMaterial(0, BarMaterial);
        }

        Bar->SetRootComponent(MeshComp);

        Bars.Add(Bar);
    }
}

void ASortingManager::UpdateBars()
{
    if (Bars.Num() == 0 || Bars.Num() != Numbers.Num())
        return;

    const float Spacing = 120.f;                 // Sütunlar arasý mesafe
    const FVector BaseLocation = GetActorLocation();

    for (int32 i = 0; i < Bars.Num(); ++i)
    {
        if (!Bars[i])
            continue;

        const float Value = Numbers[i];
        const float HeightScale = Value / 10.f;   // Yüksekliði skala olarak kullan

        // Yükseklik
        Bars[i]->SetActorScale3D(FVector(1.f, 1.f, HeightScale));

        // Konum: X ekseninde i*Spacing kadar kaydýr,
        // Z ekseninde de yüksekliðin yarýsý kadar yukarý kaldýr.
        FVector Loc = BaseLocation;
        Loc.X += i * Spacing;
        Loc.Z += HeightScale * 25.f;

        Bars[i]->SetActorLocation(Loc);
    }
}


void ASortingManager::StartSorting(int32 NewType)
{
    SortType = NewType;
    bIsSorting = false;

    // State reset
    BubbleI = BubbleJ = 0;
    SelI = 0; SelJ = 1; SelMinIndex = 0;
    InsI = 1; InsJ = 0; InsKey = 0; bInsertionActive = false;

    FString SortName =
        (NewType == 1 ? TEXT("Bubble")
            : NewType == 2 ? TEXT("Selection")
            : TEXT("Insertion"));

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            -1, 4.f, FColor::Green,
            FString::Printf(TEXT("Selected Sort: %s"), *SortName)
        );
    }
}

// -----------------------------------------------------
//  Bubble Sort step
// -----------------------------------------------------

bool ASortingManager::BubbleSortStep()
{
    const int32 N = Numbers.Num();
    if (BubbleI >= N - 1)
        return false;

    if (BubbleJ < N - BubbleI - 1)
    {
        if (Numbers[BubbleJ] > Numbers[BubbleJ + 1])
        {
            Numbers.Swap(BubbleJ, BubbleJ + 1);
        }

        ++BubbleJ;
        return true;
    }

    BubbleJ = 0;
    ++BubbleI;
    return true;
}

// -----------------------------------------------------
//  Selection Sort step
// -----------------------------------------------------

bool ASortingManager::SelectionSortStep()
{
    const int32 N = Numbers.Num();
    if (SelI >= N - 1)
        return false;

    if (SelJ < N)
    {
        if (Numbers[SelJ] < Numbers[SelMinIndex])
        {
            SelMinIndex = SelJ;
        }

        ++SelJ;
        return true;
    }

    Numbers.Swap(SelI, SelMinIndex);

    ++SelI;
    SelJ = SelI + 1;
    SelMinIndex = SelI;

    return true;
}

// -----------------------------------------------------
//  Insertion Sort step
// -----------------------------------------------------

bool ASortingManager::InsertionSortStep()
{
    const int32 N = Numbers.Num();

    if (!bInsertionActive)
    {
        if (InsI >= N)
            return false;

        InsKey = Numbers[InsI];
        InsJ = InsI - 1;
        bInsertionActive = true;
        return true;
    }

    if (InsJ >= 0 && Numbers[InsJ] > InsKey)
    {
        Numbers[InsJ + 1] = Numbers[InsJ];
        --InsJ;
        return true;
    }

    Numbers[InsJ + 1] = InsKey;
    ++InsI;
    bInsertionActive = false;

    return true;
}
