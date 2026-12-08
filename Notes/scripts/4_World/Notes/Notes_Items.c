// Common part of the sheet and the pinned note: the text (server side only), saved with the item.
// Clients never get the text in advance; it is sent on request when someone opens the note.
class Notes_Base extends ItemBase
{
	protected string m_NotesText;
	protected bool m_NotesHasText;   // synced: lets the client show "Прочитать" only for written sheets

	void Notes_Base()
	{
		RegisterNetSyncVariableBool("m_NotesHasText");
	}

	string Notes_GetText()
	{
		return m_NotesText;
	}

	void Notes_SetText(string text)
	{
		m_NotesText = text;
		bool has = text != "";
		if (has != m_NotesHasText)
		{
			m_NotesHasText = has;
			SetSynchDirty();
		}
	}

	bool Notes_HasText()
	{
		return m_NotesHasText;
	}

	override void OnStoreSave(ParamsWriteContext ctx)
	{
		super.OnStoreSave(ctx);
		ctx.Write(m_NotesText);
	}

	override bool OnStoreLoad(ParamsReadContext ctx, int version)
	{
		if (!super.OnStoreLoad(ctx, version))
			return false;
		string text;
		if (!ctx.Read(text))
			return false;
		Notes_SetText(text);
		return true;
	}
};

// A sheet of paper: write on it in hands, pin it where you look.
class Notes_Paper extends Notes_Base
{
	override void SetActions()
	{
		super.SetActions();
		AddAction(ActionNotesWrite);
		AddAction(ActionNotesReadPaper);
		AddAction(ActionNotesPin);
	}
};

// A pinned note (wall, tree, ground...). Hangs in the air where it was put (no physics), cannot be taken the usual
// way and does not show in the "nearby" inventory; read it or take it down with the actions.
class Notes_PinnedNote extends Notes_Base
{
	bool m_NotesTaken;     // server: already taken down by someone (two players at once)
	bool m_NotesCanTake;   // synced copy of AllowTakeDown, so the client offers the action only when allowed

	void Notes_PinnedNote()
	{
		RegisterNetSyncVariableBool("m_NotesCanTake");
	}

	override void EEInit()
	{
		super.EEInit();
		if (GetGame().IsDedicatedServer() && Notes_Server.Get())
		{
			m_NotesCanTake = Notes_Server.Get().m_Settings.AllowTakeDown;
			SetSynchDirty();
		}
	}

	override bool IsTakeable()
	{
		return false;
	}

	override bool CanPutInCargo(EntityAI parent)
	{
		return false;
	}

	override bool CanPutIntoHands(EntityAI parent)
	{
		return false;
	}

	override bool IsInventoryVisible()
	{
		return false;
	}

	override void SetActions()
	{
		super.SetActions();
		RemoveAction(ActionTakeItem);
		RemoveAction(ActionTakeItemToHands);
		AddAction(ActionNotesReadPinned);
		AddAction(ActionNotesTakeDown);
	}
};

// Every message of the mod arrives on the player's own object (see Notes_Net).
modded class PlayerBase
{
	override void OnRPC(PlayerIdentity sender, int rpc_type, ParamsReadContext ctx)
	{
		super.OnRPC(sender, rpc_type, ctx);
		if (rpc_type != NOTES_RPC)
			return;

		Param7<int, int, int, int, string, int, int> data = new Param7<int, int, int, int, string, int, int>(0, 0, 0, 0, "", 0, 0);
		if (!ctx.Read(data))
			return;
		Notes_Base target = Notes_Base.Cast(GetGame().GetObjectByNetworkId(data.param6, data.param7));

		if (GetGame().IsDedicatedServer())
		{
			// a client may only talk through its own player object
			if (!sender || !GetIdentity() || sender.GetId() != GetIdentity().GetId())
				return;
			if (Notes_Server.Get())
				Notes_Server.Get().OnChunk(this, target, sender, data.param1, data.param2, data.param3, data.param4, data.param5);
			return;
		}

		string text;
		if (!Notes_Client.s_Assembler.Add(data.param1, data.param2, data.param3, data.param4, data.param5, text))
			return;
		if (!target)
		{
			Print("[Notes] the note the server answered about is not on this client");
			return;
		}
		Notes_Client.UI().OnServerText(target, data.param1, text);
	}
};
