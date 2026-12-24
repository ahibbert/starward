#include "UI.h"
#include "DataFile.h"
#include "Files.h"
#include "GameData.h"
#include "Hardpoint.h"
#include "Mission.h"
#include "Outfit.h"
#include "PilotProfile.h"
#include "Planet.h"
#include "PlayerInfo.h"
#include "Ship.h"
#include "StartConditions.h"
#include "System.h"
#include "TaskQueue.h"
#include "Weapon.h"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void Require(bool ok, const std::string &message)
{
	if(!ok)
		throw std::runtime_error(message);
}

void Validate(PlayerInfo &player, const std::string &model, bool combat, bool carrier, bool barge)
{
	Require(player.GetSystem() && player.GetSystem()->TrueName() == "Rutilicus"
		&& player.GetPlanet() && player.GetPlanet()->TrueName() == "New Boston", "wrong start location");
	for(const char *flag : {"license: Pilot's", "species: human", "human space start", "start: default", "start: vanilla"})
		Require(player.Conditions().Get(flag) != 0, std::string("missing start condition: ") + flag);
	Ship *flagship = player.Flagship();
	Require(flagship && flagship->TrueModelName() == model && flagship->CanBeFlagship()
		&& flagship->IsYours(), "missing legitimate flagship");
	Require(player.Ships().size() == (carrier ? 2u : 1u), "wrong owned fleet size");
	for(const auto &ship : player.Ships())
	{
		Require(ship->IsYours() && !ship->IsParked() && !ship->IsDisabled()
			&& ship->GetSystem() == player.GetSystem() && ship->GetPlanet() == player.GetPlanet()
			&& ship->Crew() >= ship->RequiredCrew(), "invalid ownership, crew or ship location");
		for(const auto &[attribute, value] : ship->Attributes())
			if(attribute.ends_with(" capacity") || attribute == "outfit space" || attribute == "gun ports" || attribute == "turret mounts")
				Require(value >= 0., "negative ship capacity: " + attribute);
		for(const std::string &check : ship->FlightCheck())
			throw std::runtime_error(ship->TrueModelName() + " flight check: " + check);
	}
	Require(player.FlightCheck().empty(), "fleet flight check failed");
	Require(player.Conditions().Get("ship model: " + model) == 1
		&& player.Conditions().Get("ships: " + flagship->Attributes().Category()) == 1,
		"derived flagship ship conditions mismatch");
	if(combat)
	{
		bool armed = false;
		for(const auto &mount : flagship->Weapons())
		{
			const Weapon *weapon = mount.GetWeapon();
			if(weapon && weapon->Icon() && weapon->Ammo())
			{
				auto ammo = flagship->Outfits().find(weapon->Ammo());
				armed |= ammo != flagship->Outfits().end() && ammo->second >= weapon->AmmoUsage();
			}
		}
		Require(armed, "no mounted secondary with ammunition");
	}
	if(barge)
	{
		Require(flagship->TrueModelName() == "Star Barge", "negative fixture is not a Star Barge");
		int installedWeapons = 0;
		bool hasOnlyAntiMissileTurret = true;
		for(const auto &mount : flagship->Weapons())
			if(mount.GetOutfit())
			{
				++installedWeapons;
				hasOnlyAntiMissileTurret &= mount.GetOutfit()->TrueName() == "Anti-Missile Turret";
			}
		Require(installedWeapons == 1 && hasOnlyAntiMissileTurret,
			"Star Barge must retain only its stock Anti-Missile Turret weapon");
	}
	if(carrier)
	{
		const auto &fighter = player.Ships().back();
		Require(fighter->TrueModelName() == "Dagger" && fighter->CanBeCarried()
			&& flagship->CanCarry(*fighter) && player.Conditions().Get("ships: Fighter") == 1,
			"missing compatible owned fighter");
	}
	// Query the real landing offer, without accepting it or manufacturing mission state.
	Mission *intro = player.MissionToOffer(Mission::LANDING);
	if(intro && intro->TrueName() == "Archon Personality Compatibility Patch")
	{
		// Resolve only this invisible compatibility patch. Passing a UI lets the engine
		// preserve any visible offer choice instead of bypassing it.
		UI ui;
		Require(intro->Do(Mission::OFFER, player, &ui) && !ui.Top(), "compatibility action opened UI");
		intro = player.MissionToOffer(Mission::LANDING);
	}
	Require(intro && intro->TrueName() == "Intro [0]" && intro->Passengers() == 1
		&& intro->Destination() && intro->Destination()->TrueName() == "New Greenland",
		"exact Intro [0] landing passenger offer unavailable");
}

void MakeFixture(PlayerInfo &player, const DataNode &startNode, const std::string &first,
	const std::string &last, const std::string &model, bool combat = false, bool carrier = false,
	bool barge = false)
{
	StartConditions start(startNode, &GameData::GlobalConditions(), &player.Conditions());
	start.FinishLoading();
	Require(start.IsValid(), "default start failed engine validation");
	auto pilot = PilotProfile::NewProfile();
	pilot->New(GameData::GetGamerules());
	player.New(start, pilot);
	player.SetName(first, last);
	const auto save = Files::Saves() / (player.Identifier() + ".txt");
	const auto profile = Files::Pilots() / (player.Identifier() + ".txt");
	Require(!std::filesystem::exists(save) && !std::filesystem::exists(profile), "fixture output already exists");
	Require(player.GiftShip(GameData::Ships().Get(model), model, "") != nullptr, "could not gift flagship");
	Ship &ship = *player.Ships().front();
	if(combat && !carrier)
	{
		// The 14-space Meteor Missile Launcher exceeds the 12 space left after its beam laser.
		Require(ship.AddOutfit(GameData::Outfits().Get("Beam Laser"), -1) == -1, "could not remove beam laser");
		for(const auto &[name, count] : {std::pair<const char *, int>{"Meteor Missile Pod", 1}, {"Meteor Missile", 7}})
		{
			const Outfit *outfit = GameData::Outfits().Get(name);
			Require(outfit && ship.Attributes().CanAdd(*outfit, count) >= count, std::string("outfit does not fit: ") + name);
			Require(ship.AddOutfit(outfit, count) == count, std::string("could not install: ") + name);
		}
	}
	if(carrier)
		Require(player.GiftShip(GameData::Ships().Get("Dagger"), "M2v2 Carried Dagger", "") != nullptr, "could not gift fighter");
	// Gifted ships update their own cargo, but not the player's aggregate capacities.
	// Refresh those before mission-offer checks, which depend on aggregate free bunks.
	player.UpdateCargoCapacities();
	Validate(player, model, combat, carrier, barge);
	player.Save();
	// Save() also creates a first-save spaceport snapshot. This directory was
	// exclusively created above; discard only this redundant generated snapshot.
	const auto snapshot = Files::Saves() / (player.Identifier() + "~~previous-spaceport.txt");
	if(std::filesystem::exists(snapshot))
	{
		Require(std::filesystem::remove(snapshot), "could not remove generated spaceport snapshot");
		auto &registered = pilot->Files();
		registered.erase(std::remove_if(registered.begin(), registered.end(), [&](const auto &entry) {
			return std::filesystem::path(entry.first).filename() == snapshot.filename();
		}), registered.end());
		pilot->Save();
	}
	Require(std::filesystem::is_regular_file(save) && std::filesystem::is_regular_file(profile), "save/profile not written");
	// Reload into the SAME object: GameData's condition expressions retain this store's address.
	player.Load(save, pilot);
	Validate(player, model, combat, carrier, barge);
	std::cout << "ENGINE_RELOAD_OK pilot=" << player.Identifier() << " flagship=" << model
		<< " intro=Intro[0] passengers=1 destination=NewGreenland secondary=" << combat
		<< " owned_fighter=" << carrier << '\n';
}
}

int main(int argc, char **argv)
{
	try
	{
		Require(argc == 3, "usage: fixture-generator <absolute resource-root> <fresh disposable config dir>");
		const std::filesystem::path resources(argv[1]), config(argv[2]);
		Require(resources.is_absolute() && std::filesystem::is_regular_file(resources / "data" / "starts.txt"), "invalid absolute resource root");
		Require(config.is_absolute() && !std::filesystem::exists(config), "config must be absolute and must not already exist");
		Require(std::filesystem::create_directories(config), "could not create isolated config");
		const char *args[] = {argv[0], "--resources", argv[1], "--config", argv[2], nullptr};
		Files::Init(args);
		TaskQueue::SetWorkerThreadCount(8);
		PlayerInfo player;
		TaskQueue queue;
		GameData::BeginLoad(queue, player, true, false, false).get();
		GameData::CheckReferences();
		GameData::FinishLoading();
		DataFile starts(Files::Data() / "starts.txt");
		auto node = std::find_if(starts.begin(), starts.end(), [](const DataNode &item) {
			return item.Token(0) == "start" && item.Size() > 1 && item.Token(1) == "default";
		});
		Require(node != starts.end(), "default start missing");
		MakeFixture(player, *node, "M2v2 Intro", "Pilot", "Sparrow");
		MakeFixture(player, *node, "M2v2 Sparrow", "Combat", "Sparrow", true);
		MakeFixture(player, *node, "M2v2 Carrier", "Combat", "Carrier", true, true);
		MakeFixture(player, *node, "M2v2 Intro", "Repeat", "Sparrow");
		MakeFixture(player, *node, "M2v2 Barge", "Negative", "Star Barge", false, false, true);
		Require(Files::List(Files::Saves()).size() == 5 && Files::List(Files::Pilots()).size() == 5,
			"expected exactly five save/profile pairs");
		std::cout << "M2V2_FIXTURES_OK\n";
		return 0;
	}
	catch(const std::exception &error)
	{
		std::cerr << "M2V2_FIXTURE_GENERATION_FAILED " << error.what() << '\n';
		return 1;
	}
}
