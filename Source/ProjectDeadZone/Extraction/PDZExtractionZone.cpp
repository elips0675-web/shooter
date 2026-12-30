#include "Extraction/PDZExtractionZone.h"
#include "Player/PDZPlayerState.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Net/UnrealNetwork.h"

APDZExtractionZone::APDZExtractionZone()
{
    bReplicates = true;
    Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
    SetRootComponent(Trigger);
    Trigger->SetSphereRadius(300.0f);
    Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
    Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    Trigger->OnComponentBeginOverlap.AddDynamic(this, &APDZExtractionZone::OnTriggerBegin);
    Trigger->OnComponentEndOverlap.AddDynamic(this, &APDZExtractionZone::OnTriggerEnd);
}

void APDZExtractionZone::OnTriggerBegin(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
    if (!HasAuthority() || !bExtractionEnabled || !OtherActor || !OtherActor->IsA(ACharacter::StaticClass())) return;
    if (APlayerController* PC = Cast<APlayerController>(Cast<ACharacter>(OtherActor)->GetController()))
    {
        if (APDZPlayerState* PS = PC->GetPlayerState<APDZPlayerState>())
            PS->SetRaidStatus(EPDZRaidStatus::Extracting);
    }

    FTimerHandle Handle;
    TWeakObjectPtr<AActor> WeakActor(OtherActor);
    GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &APDZExtractionZone::CompleteExtraction, WeakActor), RequiredSeconds, false);
    ActiveExtractionTimers.Add(WeakActor, Handle);
}

void APDZExtractionZone::OnTriggerEnd(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int32)
{
    if (!HasAuthority() || !OtherActor) return;
    TWeakObjectPtr<AActor> WeakActor(OtherActor);
    if (FTimerHandle* Handle = ActiveExtractionTimers.Find(WeakActor))
    {
        GetWorldTimerManager().ClearTimer(*Handle);
        ActiveExtractionTimers.Remove(WeakActor);
    }

    if (ACharacter* Character = Cast<ACharacter>(OtherActor))
        if (APlayerController* PC = Cast<APlayerController>(Character->GetController()))
            if (APDZPlayerState* PS = PC->GetPlayerState<APDZPlayerState>())
                if (PS->RaidStatus == EPDZRaidStatus::Extracting)
                    PS->SetRaidStatus(EPDZRaidStatus::InRaid);
}

void APDZExtractionZone::CompleteExtraction(TWeakObjectPtr<AActor> PlayerActor)
{
    if (!HasAuthority() || !PlayerActor.IsValid()) return;
    if (!Trigger->IsOverlappingActor(PlayerActor.Get())) return;

    if (ACharacter* Character = Cast<ACharacter>(PlayerActor.Get()))
        if (APlayerController* PC = Cast<APlayerController>(Character->GetController()))
            if (APDZPlayerState* PS = PC->GetPlayerState<APDZPlayerState>())
                PS->SetRaidStatus(EPDZRaidStatus::Evacuated);

    ActiveExtractionTimers.Remove(PlayerActor);
}

void APDZExtractionZone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(APDZExtractionZone, bExtractionEnabled);
}
