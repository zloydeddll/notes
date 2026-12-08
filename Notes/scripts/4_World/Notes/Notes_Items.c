// Common part of the sheet and the pinned note: text, title, signature (server side), saved with the item.
// Clients never get the text in advance; it is sent on request when someone opens the note. The title and
// the signer's name (item name / description in the inventory) are fetched once per change: the server
// bumps a synced counter, a client that shows the item asks for them when the counter differs.
class Notes_Base extends ItemBase
{
	static const int STORE_FORMAT = 2;   // 1 = text only (first versions)

	protected string m_NotesText;
	protected string m_NotesTitle;
	protected string m_NotesSign;     // signature strokes (Notes_Sign format), "" = not signed
	protected string m_NotesSigner;   // name of the player who signed
	protected bool m_NotesHasText;    // synced: "Прочитать" only for written sheets
	protected bool m_NotesSigned;     // synced: a signed note cannot be edited any more
	protected int m_NotesMetaRev;     // synced: changes when the title / signer change

	// client: title and signer as last received
	protected string m_NotesClientTitle;
	protected string m_NotesClientSigner;
	protected int m_NotesClientRev;
	protected int m_NotesAskedRev = -1;

	void Notes_Base()
	{
		RegisterNetSyncVariableBool("m_NotesHasText");
		RegisterNetSyncVariableBool("m_NotesSigned");
		RegisterNetSyncVariableInt("m_NotesMetaRev");
	}

	string Notes_GetText()
	{
		return m_NotesText;
	}

	string Notes_GetTitle()
	{
		return m_NotesTitle;
	}

	string Notes_GetSign()
	{
		return m_NotesSign;
	}

	string Notes_GetSigner()
	{
		return m_NotesSigner;
	}

	bool Notes_HasText()
	{
		return m_NotesHasText;
	}

	bool Notes_IsSigned()
	{
		return m_NotesSigned;
	}

	// server
	void Notes_SetText(string text)
	{
		m_NotesText = text;
		Notes_Sync();
	}

	void Notes_SetTitle(string title)
	{
		if (title == m_NotesTitle)
			return;
		m_NotesTitle = title;
		m_NotesMetaRev++;
		Notes_Sync();
	}

	void Notes_SetSign(string sign, string signer)
	{
		m_NotesSign = sign;
		m_NotesSigner = signer;
		m_NotesMetaRev++;
		Notes_Sync();
	}

	void Notes_CopyFrom(Notes_Base other)
	{
		m_NotesText = other.Notes_GetText();
		m_NotesTitle = other.Notes_GetTitle();
		m_NotesSign = other.Notes_GetSign();
		m_NotesSigner = other.Notes_GetSigner();
		m_NotesMetaRev++;
		Notes_Sync();
	}

	protected void Notes_Sync()
	{
		m_NotesHasText = m_NotesText != "";
		m_NotesSigned = m_NotesSign != "";
		SetSynchDirty();
	}

	// client: the answer to GET_META
	void Notes_SetClientMeta(string title, string signer)
	{
		m_NotesClientTitle = title;
		m_NotesClientSigner = signer;
		m_NotesClientRev = m_NotesAskedRev;
	}

	// client: title / signer for the inventory; asks the server once per change
	protected bool Notes_ClientMeta(out string title, out string signer)
	{
		if (GetGame().IsDedicatedServer())
		{
			title = m_NotesTitle;
			signer = m_NotesSigner;
			return true;
		}
		if (m_NotesMetaRev == 0)
			return false;
		if (m_NotesAskedRev != m_NotesMetaRev)
		{
			m_NotesAskedRev = m_NotesMetaRev;
			Notes_Net.Send(GetGame().GetPlayer(), this, Notes_A.GET_META, "");
		}
		if (m_NotesClientRev != m_NotesMetaRev)
			return false;
		title = m_NotesClientTitle;
		signer = m_NotesClientSigner;
		return true;
	}

	override bool NameOverride(out string output)
	{
		string title;
		string signer;
		if (Notes_ClientMeta(title, signer) && title != "")
		{
			output = title;
			return true;
		}
		return super.NameOverride(output);
	}

	override bool DescriptionOverride(out string output)
	{
		string title;
		string signer;
		if (Notes_ClientMeta(title, signer) && signer != "")
		{
			output = ConfigGetString("descriptionShort") + "\n\nПодписано: " + signer;
			return true;
		}
		return super.DescriptionOverride(output);
	}

	override void OnStoreSave(ParamsWriteContext ctx)
	{
		super.OnStoreSave(ctx);
		ctx.Write(m_NotesText);
		ctx.Write(STORE_FORMAT);
		ctx.Write(m_NotesTitle);
		ctx.Write(m_NotesSign);
		ctx.Write(m_NotesSigner);
	}

	override bool OnStoreLoad(ParamsReadContext ctx, int version)
	{
		if (!super.OnStoreLoad(ctx, version))
			return false;
		if (!ctx.Read(m_NotesText))
			return false;
		int format;
		// notes saved by the first versions end here
		if (ctx.Read(format) && format == STORE_FORMAT)
		{
			if (!ctx.Read(m_NotesTitle) || !ctx.Read(m_NotesSign) || !ctx.Read(m_NotesSigner))
				return false;
		}
		if (m_NotesTitle != "" || m_NotesSigner != "")
			m_NotesMetaRev = 1;
		Notes_Sync();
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
		if (data.param1 == Notes_A.SHOW_META)
		{
			string signer;
			string title = Notes_Str.TakeLine(text, signer);
			target.Notes_SetClientMeta(title, signer);
			return;
		}
		Notes_Client.UI().OnServerText(target, data.param1, text);
	}
};
