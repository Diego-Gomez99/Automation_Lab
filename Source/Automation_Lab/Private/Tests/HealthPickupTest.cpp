#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "HealthPickup.h"
#include "Mechanics/HealthComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

BEGIN_DEFINE_SPEC(FHealthPickupActorSpec, "AutomationLab.Actors.HealthPickup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

	UWorld* TestWorld = nullptr;
	ACharacter* TestPlayer = nullptr;
	UHealthComponent* PlayerHealthComp = nullptr;
	AHealthPickup* SpawnedPickup = nullptr;

END_DEFINE_SPEC(FHealthPickupActorSpec)

void FHealthPickupActorSpec::Define()
{
	Describe("AHealthPickup Overlap Behavior", [this]()
	{
		// GIVEN: Valid engine world, injured character with HealthComponent, and spawned pickup
		BeforeEach([this]()
		{
			if (!GEngine)
			{
				return;
			}

			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				if (Context.World() && (Context.WorldType == EWorldType::Editor || Context.WorldType == EWorldType::PIE || Context.WorldType == EWorldType::Game))
				{
					TestWorld = Context.World();
					break;
				}
			}

			if (!TestWorld)
			{
				return;
			}

			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			TestPlayer = TestWorld->SpawnActor<ACharacter>(ACharacter::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
			if (TestPlayer)
			{
				PlayerHealthComp = NewObject<UHealthComponent>(TestPlayer, TEXT("HealthComponent"));
				PlayerHealthComp->RegisterComponent();
				PlayerHealthComp->TakeDamage(50.0f); // Starts at 50 HP
			}

			UClass* PickupBPClass = StaticLoadClass(
				AHealthPickup::StaticClass(),
				nullptr,
				TEXT("/Game/Game/Blueprints/BP_HealthPickup.BP_HealthPickup_C")
			);

			if (PickupBPClass)
			{
				SpawnedPickup = TestWorld->SpawnActor<AHealthPickup>(PickupBPClass, FVector(500.0f, 0.0f, 0.0f), FRotator::ZeroRotator, SpawnParams);
			}
		});

		// WHEN & THEN: Trigger pickup overlap logic and verify healing and destruction
		It("Should heal the player and destroy itself when overlapped", [this]()
		{
			if (!TestPlayer || !PlayerHealthComp || !SpawnedPickup)
			{
				AddError(TEXT("Test actors or HealthComponent were not initialized properly."));
				return;
			}

			TWeakObjectPtr<AHealthPickup> WeakPickup = SpawnedPickup;

			// Call your public helper or OnSphereBeginOverlap directly
			FHitResult HitResult;
			SpawnedPickup->OnSphereBeginOverlap(nullptr, TestPlayer, nullptr, 0, false, HitResult);

			TestEqual(TEXT("Player health should increase to 80 after overlapping the pickup"), PlayerHealthComp->GetCurrentHealth(), 80.0f);
			TestTrue(TEXT("Pickup should be destroyed after healing"), !WeakPickup.IsValid());
		});

		It("Should NOT heal or destroy itself when player is already at max health", [this]()
		{
			// Arrange: We make sure the our player's health is 100% 
			const float MaxHealth = PlayerHealthComp->GetMaxHealth();
			PlayerHealthComp->Heal(MaxHealth);
			TWeakObjectPtr<AHealthPickup> WeakPickup = SpawnedPickup;

			//Action: Simulate the collision / overlap the player
			FHitResult HitResult;
			SpawnedPickup->OnSphereBeginOverlap(nullptr, TestPlayer, nullptr, 0, false, HitResult);
			TestWorld->Tick(LEVELTICK_ALL,0.016f);

			//Aseertion: The health is still max and the pickup still existing
			TestEqual(TEXT("Player Health should remain at max health"), PlayerHealthComp->GetCurrentHealth(), MaxHealth);
			TestTrue(TEXT("Pickup should NOT be destroyed when player is at max health"), WeakPickup.IsValid());
		}

		// Clean up spawned actors after each test
		AfterEach([this]()
		{
			if (SpawnedPickup && IsValid(SpawnedPickup))
			{
				SpawnedPickup->Destroy();
			}
			if (TestPlayer && IsValid(TestPlayer))
			{
				TestPlayer->Destroy();
			}
			SpawnedPickup = nullptr;
			TestPlayer = nullptr;
			PlayerHealthComp = nullptr;
			TestWorld = nullptr;
		});
	});
}

#endif