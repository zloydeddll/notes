// Client side: the text the server sent. The window itself lives in 5_Mission (Notes_Menu): 4_World
// cannot see it, so MissionGameplay installs a Notes_ClientUI subclass (Notes_MenuUI) through SetUI.
class Notes_Client
{
	static ref Notes_Assembler s_Assembler = new Notes_Assembler();
	protected static ref Notes_ClientUI s_UI;

	static void SetUI(Notes_ClientUI ui)
	{
		s_UI = ui;
	}

	static Notes_ClientUI UI()
	{
		if (!s_UI)
			s_UI = new Notes_ClientUI();
		return s_UI;
	}
};

class Notes_ClientUI
{
	// overridden in 5_Mission (Notes_MenuUI): opens the read / write window
	void OnServerText(Notes_Base target, int action, string text)
	{
	}
};
