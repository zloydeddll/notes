modded class MissionServer
{
	override void OnInit()
	{
		super.OnInit();
		// loads settings.json (and writes it with the defaults on the first start)
		Notes_Server.Get();
	}

	override void OnClientDisconnectedEvent(PlayerIdentity identity, PlayerBase player, int logoutTime, bool authFailed)
	{
		if (Notes_Server.Get())
			Notes_Server.Get().OnClientDisconnected(identity);
		super.OnClientDisconnectedEvent(identity, player, logoutTime, authFailed);
	}
};
