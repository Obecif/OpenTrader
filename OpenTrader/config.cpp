class CfgPatches
{
	class OpenTrader
	{
		units[] =
		{
			"OT_Wallet",
			"OT_VehicleKey",
			"OT_VehicleKey_Red",
			"OT_VehicleKey_Blue",
			"OT_VehicleKey_Green",
			"OT_VehicleKey_Yellow",
			"OT_VehicleKey_White",
			"OT_RoadCone",
			"OT_Banknote_1",
			"OT_Banknote_2",
			"OT_Banknote_5",
			"OT_Banknote_10",
			"OT_Banknote_25",
			"OT_Banknote_50",
			"OT_Banknote_100",
			"OT_Banknote_500",
			"OT_Banknote_1000",
			"OT_Banknote_2000",
			"OT_Banknote_5000"
		};
		weapons[] = {};
		requiredVersion = 0.1;
		requiredAddons[] =
		{
			"DZ_Data",
			"DZ_Scripts",
			"DZ_Gear_Containers",
			"DZ_Gear_Tools"
		};
	};
};

class CfgMods
{
	class OpenTrader
	{
		dir = "OpenTrader";
		picture = "";
		action = "";
		hideName = 0;
		hidePicture = 1;
		name = "OpenTrader";
		credits = "OpenTrader Contributors";
		author = "Obecif";
		authorID = "0";
		version = "1.7.4";
		extra = 0;
		type = "mod";
		dependencies[] = {"Game", "World", "Mission"};

		class defs
		{
			class gameScriptModule
			{
				value = "";
				files[] = {"OpenTrader/scripts/3_Game"};
			};
			class worldScriptModule
			{
				value = "";
				files[] = {"OpenTrader/scripts/4_World"};
			};
			class missionScriptModule
			{
				value = "";
				files[] = {"OpenTrader/scripts/5_Mission"};
			};
		};
	};
};

class CfgVehicles
{
	class Inventory_Base;
	class Container_Base;
	class HouseNoDestruct;

	class OT_BanknoteBase: Inventory_Base
	{
		scope = 0;
		displayName = "$STR_OT_BANKNOTE_NAME";
		descriptionShort = "$STR_OT_BANKNOTE_DESC";
		model = "\OpenTrader\models\ot_banknote.p3d";
		hiddenSelections[] = {"camo"};
		hiddenSelectionsMaterials[] = {"OpenTrader\data\ot_note.rvmat"};
		isMeleeWeapon = 0;
		weight = 1;
		itemSize[] = {1, 1};
		canBeSplit = 1;
		varQuantityInit = 1;
		varQuantityMin = 0;
		varQuantityMax = 100;
		varQuantityDestroyOnMin = 1;
		varStackMax = 100;
		absorbency = 0.5;
		rotationFlags = 16;
		itemBehaviour = 1;
		class DamageSystem
		{
			class GlobalHealth
			{
				class Health
				{
					hitpoints = 50;
					healthLevels[] =
					{
						{1.0, {"OpenTrader\data\ot_note.rvmat"}},
						{0.7, {"OpenTrader\data\ot_note.rvmat"}},
						{0.5, {"OpenTrader\data\ot_note.rvmat"}},
						{0.3, {"OpenTrader\data\ot_note.rvmat"}},
						{0.0, {"OpenTrader\data\ot_note.rvmat"}}
					};
				};
			};
		};
	};

	class OT_Banknote_1: OT_BanknoteBase
	{
		scope = 2;
		displayName = "$STR_OT_BANKNOTE_1_NAME";
		descriptionShort = "$STR_OT_BANKNOTE_1_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_note_1_co.paa"};
	};

	class OT_Banknote_2: OT_BanknoteBase
	{
		scope = 2;
		displayName = "$STR_OT_BANKNOTE_2_NAME";
		descriptionShort = "$STR_OT_BANKNOTE_2_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_note_2_co.paa"};
	};

	class OT_Banknote_5: OT_BanknoteBase
	{
		scope = 2;
		displayName = "$STR_OT_BANKNOTE_5_NAME";
		descriptionShort = "$STR_OT_BANKNOTE_5_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_note_5_co.paa"};
	};

	class OT_Banknote_10: OT_BanknoteBase
	{
		scope = 2;
		displayName = "$STR_OT_BANKNOTE_10_NAME";
		descriptionShort = "$STR_OT_BANKNOTE_10_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_note_10_co.paa"};
	};

	class OT_Banknote_25: OT_BanknoteBase
	{
		scope = 2;
		displayName = "$STR_OT_BANKNOTE_25_NAME";
		descriptionShort = "$STR_OT_BANKNOTE_25_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_note_25_co.paa"};
	};

	class OT_Banknote_50: OT_BanknoteBase
	{
		scope = 2;
		displayName = "$STR_OT_BANKNOTE_50_NAME";
		descriptionShort = "$STR_OT_BANKNOTE_50_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_note_50_co.paa"};
	};

	class OT_Banknote_100: OT_BanknoteBase
	{
		scope = 2;
		displayName = "$STR_OT_BANKNOTE_100_NAME";
		descriptionShort = "$STR_OT_BANKNOTE_100_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_note_100_co.paa"};
	};

	class OT_Banknote_500: OT_BanknoteBase
	{
		scope = 2;
		displayName = "$STR_OT_BANKNOTE_500_NAME";
		descriptionShort = "$STR_OT_BANKNOTE_500_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_note_500_co.paa"};
	};

	class OT_Banknote_1000: OT_BanknoteBase
	{
		scope = 2;
		displayName = "$STR_OT_BANKNOTE_1000_NAME";
		descriptionShort = "$STR_OT_BANKNOTE_1000_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_note_1000_co.paa"};
	};

	class OT_Banknote_2000: OT_BanknoteBase
	{
		scope = 2;
		displayName = "$STR_OT_BANKNOTE_2000_NAME";
		descriptionShort = "$STR_OT_BANKNOTE_2000_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_note_2000_co.paa"};
	};

	class OT_Banknote_5000: OT_BanknoteBase
	{
		scope = 2;
		displayName = "$STR_OT_BANKNOTE_5000_NAME";
		descriptionShort = "$STR_OT_BANKNOTE_5000_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_note_5000_co.paa"};
	};

	class OT_Wallet: Container_Base
	{
		scope = 2;
		displayName = "$STR_OT_WALLET_NAME";
		descriptionShort = "$STR_OT_WALLET_DESC";
		model = "\OpenTrader\models\ot_wallet.p3d";
		weight = 120;
		itemSize[] = {2, 2};
		itemsCargoSize[] = {4, 3};
		allowOwnedCargoManipulation = 1;
		absorbency = 0.2;
		rotationFlags = 17;
		itemBehaviour = 1;
		class DamageSystem
		{
			class GlobalHealth
			{
				class Health
				{
					hitpoints = 120;
					healthLevels[] =
					{
						{1.0, {"OpenTrader\data\ot_wallet.rvmat"}},
						{0.7, {"OpenTrader\data\ot_wallet.rvmat"}},
						{0.5, {"OpenTrader\data\ot_wallet.rvmat"}},
						{0.3, {"OpenTrader\data\ot_wallet.rvmat"}},
						{0.0, {"OpenTrader\data\ot_wallet.rvmat"}}
					};
				};
			};
		};
	};

	class OT_VehicleKeyBase: Inventory_Base
	{
		scope = 0;
		displayName = "$STR_OT_VEHICLE_KEY_NAME";
		descriptionShort = "$STR_OT_VEHICLE_KEY_DESC";
		model = "\OpenTrader\models\ot_vehicle_key.p3d";
		hiddenSelections[] = {"camo"};
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_vehicle_key_co.paa"};
		hiddenSelectionsMaterials[] = {"OpenTrader\data\ot_vehicle_key.rvmat"};
		weight = 40;
		itemSize[] = {1, 1};
		rotationFlags = 17;
		itemBehaviour = 1;
		class DamageSystem
		{
			class GlobalHealth
			{
				class Health
				{
					hitpoints = 100;
					healthLevels[] =
					{
						{1.0, {"OpenTrader\data\ot_vehicle_key.rvmat"}},
						{0.7, {"OpenTrader\data\ot_vehicle_key.rvmat"}},
						{0.5, {"OpenTrader\data\ot_vehicle_key.rvmat"}},
						{0.3, {"OpenTrader\data\ot_vehicle_key.rvmat"}},
						{0.0, {"OpenTrader\data\ot_vehicle_key.rvmat"}}
					};
				};
			};
		};
	};

	class OT_VehicleKey: OT_VehicleKeyBase
	{
		scope = 2;
		displayName = "$STR_OT_VEHICLE_KEY_NAME";
		descriptionShort = "$STR_OT_VEHICLE_KEY_DESC";
	};

	class OT_VehicleKey_Red: OT_VehicleKeyBase
	{
		scope = 2;
		displayName = "$STR_OT_VEHICLE_KEY_RED_NAME";
		descriptionShort = "$STR_OT_VEHICLE_KEY_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_vehicle_key_red_co.paa"};
	};

	class OT_VehicleKey_Blue: OT_VehicleKeyBase
	{
		scope = 2;
		displayName = "$STR_OT_VEHICLE_KEY_BLUE_NAME";
		descriptionShort = "$STR_OT_VEHICLE_KEY_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_vehicle_key_blue_co.paa"};
	};

	class OT_VehicleKey_Green: OT_VehicleKeyBase
	{
		scope = 2;
		displayName = "$STR_OT_VEHICLE_KEY_GREEN_NAME";
		descriptionShort = "$STR_OT_VEHICLE_KEY_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_vehicle_key_green_co.paa"};
	};

	class OT_VehicleKey_Yellow: OT_VehicleKeyBase
	{
		scope = 2;
		displayName = "$STR_OT_VEHICLE_KEY_YELLOW_NAME";
		descriptionShort = "$STR_OT_VEHICLE_KEY_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_vehicle_key_yellow_co.paa"};
	};

	class OT_VehicleKey_White: OT_VehicleKeyBase
	{
		scope = 2;
		displayName = "$STR_OT_VEHICLE_KEY_WHITE_NAME";
		descriptionShort = "$STR_OT_VEHICLE_KEY_DESC";
		hiddenSelectionsTextures[] = {"OpenTrader\data\ot_vehicle_key_white_co.paa"};
	};

	class OT_RoadCone: HouseNoDestruct
	{
		scope = 2;
		displayName = "$STR_OT_ROAD_CONE_NAME";
		descriptionShort = "$STR_OT_ROAD_CONE_DESC";
		model = "\OpenTrader\models\ot_road_cone.p3d";
	};
};
