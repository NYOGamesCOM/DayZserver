class CfgPatches
{
	class MarkSoft_TraderPos_Scripts
	{
		units[] = {};
		weapons[] = {};
		requiredVersion = 0.1;
		requiredAddons[] =
		{
			"DZ_Data",
			"DZ_Scripts"
		};
	};
};

class CfgMods
{
	class MarkSoft_TraderPos
	{
		dir = "MarkSoftTraderPos";
		credits = "MarkSoft";
		extra = 0;
		type = "mod";
		dependencies[] =
		{
			"Mission"
		};
		class defs
		{
			class missionScriptModule
			{
				value = "";
				files[] =
				{
					"MarkSoftTraderPos/Scripts/5_Mission"
				};
			};
		};
	};
};
