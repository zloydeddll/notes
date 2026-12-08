class CfgPatches
{
	class Notes
	{
		units[] = {"Notes_Paper", "Notes_PinnedNote"};
		weapons[] = {};
		requiredVersion = 0.1;
		requiredAddons[] = {"DZ_Data", "DZ_Scripts", "DZ_Gear_Consumables"};
	};
};

class CfgMods
{
	class Notes
	{
		dir = "Notes";
		name = "Notes";
		credits = "";
		author = "ZloyDed.dll";
		authorID = "0";
		version = "0.1.0";
		extra = 0;
		type = "mod";
		hideName = 1;
		hidePicture = 1;
		picture = "";
		action = "";
		dependencies[] = {"Game", "World", "Mission"};

		class defs
		{
			class gameScriptModule
			{
				value = "";
				files[] = {"Notes/scripts/3_Game"};
			};
			class worldScriptModule
			{
				value = "";
				files[] = {"Notes/scripts/4_World"};
			};
			class missionScriptModule
			{
				value = "";
				files[] = {"Notes/scripts/5_Mission"};
			};
		};
	};
};

class CfgVehicles
{
	// vanilla sheet of paper: its model, its look in the inventory, it still burns as kindling
	class Paper;

	// A sheet you can write on (in hands) and pin where you look.
	class Notes_Paper: Paper
	{
		scope = 2;
		displayName = "Листок для записки";
		descriptionShort = "Чистый лист бумаги. Возьмите в руки, чтобы написать записку, и прикрепите её к стене или дереву, чтобы другие сталкеры её прочли.";
		// one sheet, never a stack (the text belongs to this very sheet)
		canBeSplit = 0;
		varQuantityInit = 0;
		varQuantityMin = 0;
		varQuantityMax = 0;
		varQuantityDestroyOnMin = 0;
	};

	// A pinned note (wall, tree, ground...): a world object that cannot be picked up the usual way.
	// Read it or take it down with the actions; it lives as long as types.xml (or settings.json) allows.
	class Notes_PinnedNote: Paper
	{
		scope = 2;
		displayName = "Записка";
		descriptionShort = "Прикреплённая записка.";
		weight = 5;
		// one sheet, never a stack (the text belongs to this very sheet)
		canBeSplit = 0;
		varQuantityInit = 0;
		varQuantityMin = 0;
		varQuantityMax = 0;
		varQuantityDestroyOnMin = 0;
	};
};
