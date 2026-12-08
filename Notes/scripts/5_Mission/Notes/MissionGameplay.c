modded class MissionGameplay
{
	override void OnMissionFinish()
	{
		Notes_Menu.Shutdown();
		super.OnMissionFinish();
	}
};
