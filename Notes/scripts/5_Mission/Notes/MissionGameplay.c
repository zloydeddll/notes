modded class MissionGameplay
{
	override void OnInit()
	{
		super.OnInit();
		// the window lives in this module; 4_World hands the server's text to it
		Notes_Client.SetUI(new Notes_MenuUI());
	}

	override void OnMissionFinish()
	{
		Notes_Menu.Shutdown();
		super.OnMissionFinish();
	}
};
