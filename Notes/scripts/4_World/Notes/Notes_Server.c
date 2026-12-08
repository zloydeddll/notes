// Server side: answers requests for the text, saves edits, nails sheets to trees and takes them down.
// No timers and no lists of notes: everything happens on a player's action, and notes are saved by
// the game's own persistence together with their text (Notes_Base.OnStoreSave).
class Notes_Server
{
	protected static ref Notes_Server s_Instance;

	ref Notes_Settings m_Settings;
	protected ref map<string, ref Notes_Assembler> m_Assemblers = new map<string, ref Notes_Assembler>();

	// created on first use (on the server only), so it is there even for notes loaded from storage
	static Notes_Server Get()
	{
		if (!s_Instance && GetGame() && GetGame().IsDedicatedServer())
			s_Instance = new Notes_Server();
		return s_Instance;
	}

	void Notes_Server()
	{
		m_Settings = Notes_Settings.Get();
		Print("[Notes] server ready, max letters " + m_Settings.MaxChars + ", lifetime days " + m_Settings.LifetimeDays);
	}

	void OnClientDisconnected(PlayerIdentity identity)
	{
		if (identity)
			m_Assemblers.Remove(identity.GetId());
	}

	// ------------------------------------------------------------------ requests from clients

	void OnChunk(Notes_Base target, PlayerIdentity sender, int action, int index, int total, int totalBytes, string part)
	{
		// a client never needs more than one note at a time: a message bigger than that is junk
		if (totalBytes > m_Settings.MaxChars * 4 + 16)
			return;
		string id = sender.GetId();
		Notes_Assembler assembler = m_Assemblers.Get(id);
		if (!assembler)
		{
			assembler = new Notes_Assembler();
			m_Assemblers.Set(id, assembler);
		}
		string text;
		if (!assembler.Add(action, index, total, totalBytes, part, text))
			return;

		PlayerBase player = PlayerBase.Cast(sender.GetPlayer());
		if (!player || !player.IsAlive() || !target)
			return;

		if (action == Notes_A.GET_READ)
		{
			if (CanReach(player, target))
				Notes_Net.Send(target, Notes_A.SHOW_READ, target.Notes_GetText(), sender);
			return;
		}

		Notes_Paper paper = Notes_Paper.Cast(target);
		if (!paper || player.GetItemInHands() != paper)
			return;

		if (action == Notes_A.GET_WRITE)
		{
			Notes_Net.Send(paper, Notes_A.SHOW_WRITE, m_Settings.MaxChars.ToString() + "\n" + paper.Notes_GetText(), sender);
			return;
		}

		if (action == Notes_A.SAVE)
			paper.Notes_SetText(Clean(text));
	}

	// the sheet is in the player's own hands / inventory, or the note on a tree is within reach
	protected bool CanReach(PlayerBase player, Notes_Base target)
	{
		if (Notes_PinnedNote.Cast(target))
			return vector.Distance(player.GetPosition(), target.GetPosition()) < 4;
		return target.GetHierarchyRootPlayer() == player;
	}

	// trims spaces, cuts to the letter limit
	protected string Clean(string text)
	{
		text = text.Trim();
		if (text.LengthUtf8() > m_Settings.MaxChars)
			text = text.SubstringUtf8(0, m_Settings.MaxChars);
		return text;
	}

	// ------------------------------------------------------------------ nail to a tree

	void Pin(PlayerBase player, Notes_Paper paper, Object tree)
	{
		if (!player || !paper || !tree || !tree.IsTree())
			return;
		if (player.GetItemInHands() != paper || !paper.Notes_HasText())
			return;

		vector eye = player.GetPosition();
		eye[1] = eye[1] + m_Settings.PinHeight;
		vector center = tree.GetPosition();
		center[1] = eye[1];

		// the side of the trunk that faces the player
		vector dir = eye - center;
		dir[1] = 0;
		if (dir.Length() < 0.05)
		{
			dir = player.GetDirection() * -1;
			dir[1] = 0;
		}
		dir.Normalize();
		if (vector.Distance(eye, center) > 4)
			return;

		// find the bark: a ray from the player's chest towards the middle of the trunk
		vector hitPos;
		vector hitDir;
		int hitComp;
		set<Object> hits = new set<Object>();
		vector surface = center + dir * 0.2;
		if (DayZPhysics.RaycastRV(eye, center - dir * 0.1, hitPos, hitDir, hitComp, hits, null, player, false, false, ObjIntersectView, 0.0))
		{
			if (hits.Find(tree) >= 0)
			{
				surface = hitPos;
				vector fromAxis = hitPos - center;
				fromAxis[1] = 0;
				if (fromAxis.Length() > 0.01)
				{
					dir = fromAxis;
					dir.Normalize();
				}
			}
		}
		vector pos = surface + dir * m_Settings.PinSurfaceOffset;

		if (m_Settings.MinSpacing > 0 && NoteNear(pos, m_Settings.MinSpacing))
		{
			Tell(player, "Здесь уже висит записка. Прибейте свою чуть в стороне.");
			return;
		}

		Notes_PinnedNote note = Notes_PinnedNote.Cast(GetGame().CreateObjectEx("Notes_PinnedNote", pos, ECE_SETUP | ECE_KEEPHEIGHT | ECE_NOSURFACEALIGN));
		if (!note)
		{
			Print("[Notes] !!! Notes_PinnedNote could not be created (is the mod in the PBO and the class in config.cpp?)");
			return;
		}
		vector angles = dir.VectorToAngles();
		float yaw = angles[0] + m_Settings.PinYawOffset;
		note.SetPosition(pos);
		note.SetOrientation(Vector(yaw, m_Settings.PinPitch, m_Settings.PinRoll));
		note.Notes_SetText(paper.Notes_GetText());
		if (m_Settings.LifetimeDays > 0)
			note.SetLifetime(m_Settings.LifetimeDays * 86400);
		paper.DeleteSafe();
	}

	protected bool NoteNear(vector pos, float radius)
	{
		array<Object> objects = new array<Object>();
		array<CargoBase> proxies = new array<CargoBase>();
		GetGame().GetObjectsAtPosition3D(pos, radius, objects, proxies);
		foreach (Object o : objects)
		{
			if (Notes_PinnedNote.Cast(o))
				return true;
		}
		return false;
	}

	// ------------------------------------------------------------------ take down

	void TakeDown(PlayerBase player, Notes_PinnedNote note)
	{
		if (!player || !note || note.m_NotesTaken || !m_Settings.AllowTakeDown)
			return;
		if (vector.Distance(player.GetPosition(), note.GetPosition()) > 4)
			return;
		note.m_NotesTaken = true;

		EntityAI created;
		if (!player.GetItemInHands())
			created = player.GetHumanInventory().CreateInHands("Notes_Paper");
		if (!created)
			created = player.GetInventory().CreateInInventory("Notes_Paper");
		if (!created)
			created = EntityAI.Cast(GetGame().CreateObjectEx("Notes_Paper", player.GetPosition(), ECE_PLACE_ON_SURFACE));
		Notes_Paper paper = Notes_Paper.Cast(created);
		if (paper)
			paper.Notes_SetText(note.Notes_GetText());
		note.Delete();
	}

	protected void Tell(PlayerBase player, string text)
	{
		NotificationSystem.SendNotificationToPlayerExtended(player, 4, "Записка", text, "");
	}
};
