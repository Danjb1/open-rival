#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <vector>

#include "entity/Building.h"
#include "entity/components/BuildingInteractionComponent.h"
#include "entity/components/BuildingVoiceComponent.h"
#include "entity/components/OwnerComponent.h"
#include "game/BuildingDef.h"
#include "game/PlayerState.h"
#include "game/World.h"
#include "mocks/MockAudioSystem.h"
#include "utils/EntityTestUtils.h"

using namespace Rival;

namespace TestBuildingVoiceComponent {

constexpr int localPlayerId = 0;
constexpr int enemyPlayerId = 1;
constexpr int selectSoundId = 42;

/** AudioSystem that records the IDs of any sounds played. */
class RecordingAudioSystem : public MockAudioSystem
{
public:
    void playSound(const AudioStore&, int soundId, SoundConfig) override
    {
        soundIds.push_back(soundId);
    }

    std::vector<int> soundIds;
};

class TestPlayerStore : public PlayerStore
{
public:
    int getNumPlayers() const override
    {
        return 2;
    }

    int getLocalPlayerId() const override
    {
        return localPlayerId;
    }

    const PlayerState& getLocalPlayerState() const override
    {
        return playerState;
    }

    const PlayerState* getPlayerState(int) const override
    {
        return &playerState;
    }

    bool isLocalPlayer(int playerId) const override
    {
        return playerId == localPlayerId;
    }

    bool isSameTeam(int playerId) const override
    {
        return playerId == localPlayerId;
    }

private:
    PlayerState playerState { Race::Human, 0, 0, 0 };
};

SCENARIO("Buildings should play a sound when selected", "[components][building-voice-component]")
{
    const EntityTestUtils::MockAudioStore audioStore;
    const TestPlayerStore playerStore;
    const BuildingDef buildingDef {
        "Test", 0, {}, { { BuildingSoundType::Select, SoundBank(std::vector<int> { selectSoundId }) } }
    };
    RecordingAudioSystem audioSystem;
    World world(5, 5, false);

    const auto selectBuilding = [&](int playerId) {
        const auto building = std::make_shared<Building>(BuildingType::Fortress, "Test");
        const auto interactionComponent = std::make_shared<BuildingInteractionComponent>(nullptr, nullptr);
        building->attach(std::make_shared<OwnerComponent>(playerId));
        building->attach(std::make_shared<BuildingVoiceComponent>(audioStore, audioSystem, buildingDef));
        building->attach(interactionComponent);
        world.addEntity(building, 2, 2);
        interactionComponent->onSelected(playerStore, true);
    };

    WHEN("the player selects their own building")
    {
        selectBuilding(localPlayerId);

        THEN("the building's select sound is played")
        {
            REQUIRE(audioSystem.soundIds == std::vector<int> { selectSoundId });
        }
    }

    WHEN("the player selects an enemy building")
    {
        selectBuilding(enemyPlayerId);

        THEN("no sound is played")
        {
            REQUIRE(audioSystem.soundIds.empty());
        }
    }
}

}  // namespace TestBuildingVoiceComponent
