#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SortingManager.generated.h"

class UStaticMesh;
class UMaterialInterface;

UCLASS()
class COKSORTYA_API ASortingManager : public AActor
{
    GENERATED_BODY()

public:
    ASortingManager();

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

private:

    // ---------- Visualization ----------
    UPROPERTY()
    TArray<AActor*> Bars;

    // Koddan otomatik atanýyor (constructor'da)
    UPROPERTY(EditAnywhere, Category = "Sorting|Visual")
    UStaticMesh* CubeMesh;

    UPROPERTY(EditAnywhere, Category = "Sorting|Visual")
    UMaterialInterface* BarMaterial;

    UPROPERTY(EditAnywhere, Category = "Sorting")
    int32 ArraySize = 10;

    UPROPERTY()
    TArray<int32> Numbers;

    UPROPERTY(EditAnywhere, Category = "Sorting|Visual")
    float AnimationDelay = 0.08f;

    float TimeSinceLastStep = 0.f;
    bool  bIsSorting = false;

    // 1 = Bubble, 2 = Selection, 3 = Insertion
    int32 SortType = 1;

    // Bubble Sort state
    int32 BubbleI = 0;
    int32 BubbleJ = 0;

    // Selection Sort state
    int32 SelI = 0;
    int32 SelJ = 1;
    int32 SelMinIndex = 0;

    // Insertion Sort state
    int32 InsI = 1;
    int32 InsJ = 0;
    int32 InsKey = 0;
    bool  bInsertionActive = false;

    // ---------- Helpers ----------
    void GenerateRandomArray();
    void SpawnBars();
    void UpdateBars();

    void StartSorting(int32 NewType);

    // Adým adým algoritma fonksiyonlarý
    bool BubbleSortStep();
    bool SelectionSortStep();
    bool InsertionSortStep();

    // Klavye input callback’leri
    void OnKeyOne();
    void OnKeyTwo();
    void OnKeyThree();
    void OnKeySpace();
    void OnKeyR();

public:
    // Ýstersen Blueprint’ten de çaðýrabil diye býrakýyorum
    void HandleInput(int32 Key);
};
