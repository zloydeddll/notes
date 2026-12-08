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

	void OnChunk(PlayerBase player, Notes_Base target, PlayerIdentity sender, int action, int index, int total, int totalBytes, string part)
	{
		// a client never needs more than one note at a time: a message bigger than that is junk
		if (totalBytes > m_Settings.MaxChars * 4 + Notes_Sign.MAX_BYTES + 256)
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

		if (!player || !player.IsAlive())
			return;
		Print("[Notes] server: request " + action + " from " + sender.GetName());
		if (!target)
		{
			Print("[Notes] request " + action + " for a note that does not exist on the server");
			return;
		}

		if (action == Notes_A.GET_META)
		{
			Notes_Net.Send(player, target, Notes_A.SHOW_META, target.Notes_GetTitle() + "\n" + target.Notes_GetSigner(), sender);
			return;
		}

		if (action == Notes_A.GET_READ)
		{
			if (CanReachNote(player, target))
				Notes_Net.Send(player, target, Notes_A.SHOW_READ, target.Notes_GetTitle() + "\n" + target.Notes_GetSigner() + "\n" + target.Notes_GetSign() + "\n" + target.Notes_GetText(), sender);
			return;
		}

		if (action == Notes_A.TO_KPK)
		{
			if (CanReachNote(player, target))
				CopyToKPK(player, target.Notes_GetTitle(), target.Notes_GetText());
			return;
		}

		Notes_Paper paper = Notes_Paper.Cast(target);
		if (!paper || player.GetItemInHands() != paper)
		{
			Print("[Notes] request " + action + " refused: the sheet is not in the player's hands");
			return;
		}

		if (action == Notes_A.PIN)
		{
			PinNote(player, paper, text);
			return;
		}

		// everything below edits the sheet: a signed one stays as it is
		if (paper.Notes_IsSigned())
		{
			TellPlayer(player, "Записка подписана, её уже не изменить.");
			return;
		}

		if (action == Notes_A.GET_WRITE)
		{
			Notes_Net.Send(player, paper, Notes_A.SHOW_WRITE, m_Settings.MaxChars.ToString() + "\n" + paper.Notes_GetTitle() + "\n" + paper.Notes_GetText(), sender);
			return;
		}

		string rest;
		string title = CleanTitle(Notes_Str.TakeLine(text, rest));

		if (action == Notes_A.SAVE)
		{
			paper.Notes_SetTitle(title);
			paper.Notes_SetText(CleanText(rest));
			return;
		}

		if (action == Notes_A.SIGN)
		{
			string body;
			string strokes = Notes_Str.TakeLine(rest, body);
			if (!Notes_Sign.IsValid(strokes) || !sender)
			{
				TellPlayer(player, "Подпись не получилась, попробуйте ещё раз.");
				return;
			}
			paper.Notes_SetTitle(title);
			paper.Notes_SetText(CleanText(body));
			paper.Notes_SetSign(strokes, sender.GetName());
			TellPlayer(player, "Записка подписана.");
		}
	}

	// the sheet is in the player's own hands / inventory, or the note on a tree is within reach
	protected bool CanReachNote(PlayerBase player, Notes_Base target)
	{
		if (Notes_PinnedNote.Cast(target))
			return vector.Distance(player.GetPosition(), target.GetPosition()) < 4;
		return target.GetHierarchyRootPlayer() == player;
	}

	// one line, at most TITLE_CHARS letters
	protected string CleanTitle(string title)
	{
		title.Replace("\r", " ");
		title = title.Trim();
		if (title.LengthUtf8() > Notes_Sign.TITLE_CHARS)
			title = title.SubstringUtf8(0, Notes_Sign.TITLE_CHARS);
		return title;
	}

	// trims spaces, cuts to the letter limit
	protected string CleanText(string text)
	{
		text = text.Trim();
		if (text.LengthUtf8() > m_Settings.MaxChars)
			text = text.SubstringUtf8(0, m_Settings.MaxChars);
		return text;
	}

	// ------------------------------------------------------------------ pin where the player looks

	// spot = what the client saw ("x y z nx ny nz"). The server casts its own ray from the head to it:
	// too far, through a wall, or onto a car / a player / a loose item is refused.
	void PinNote(PlayerBase player, Notes_Paper paper, string spot)
	{
		if (!player || !paper || player.GetItemInHands() != paper || !paper.Notes_HasText())
			return;
		vector aim;
		vector normal;
		if (!Notes_Aim.UnpackSpot(spot, aim, normal))
			return;

		vector head = Notes_Aim.NotesHeadPos(player);
		float dist = vector.Distance(head, aim);
		if (dist > Notes_Aim.REACH + 0.3 || dist < 0.05)
			return;

		// the server's own ray, a little past the spot the client named
		vector dir = aim - head;
		dir.Normalize();
		vector hitPos;
		vector hitNormal;
		Object hitObject;
		if (!Notes_Aim.SurfaceRay(player, head, aim + dir * 0.3, hitPos, hitNormal, hitObject))
		{
			TellPlayer(player, "Здесь не к чему прикрепить записку.");
			return;
		}
		// something stands between the head and the spot (a wall seen from the 3rd person camera)
		if (vector.Distance(hitPos, aim) > 0.25)
		{
			TellPlayer(player, "Не дотянуться: мешает препятствие.");
			return;
		}
		if (!Notes_Aim.CanHoldNote(hitObject))
		{
			TellPlayer(player, "Сюда записку не прикрепить.");
			return;
		}

		// lie flat on the surface: its normal from the server's own rays (the client's is only a hint)
		normal = Notes_Aim.SurfaceNormal(player, head, hitPos);
		vector pos = hitPos + normal * m_Settings.PinSurfaceOffset;

		if (m_Settings.MinSpacing > 0 && NoteNear(pos, m_Settings.MinSpacing))
		{
			TellPlayer(player, "Здесь уже висит записка. Прикрепите свою чуть в стороне.");
			return;
		}

		Notes_PinnedNote note = Notes_PinnedNote.Cast(GetGame().CreateObjectEx("Notes_PinnedNote", pos, ECE_SETUP | ECE_KEEPHEIGHT | ECE_NOSURFACEALIGN));
		if (!note)
		{
			Print("[Notes] !!! Notes_PinnedNote could not be created (is the mod in the PBO and the class in config.cpp?)");
			return;
		}
		PlaceFlat(note, hitPos, normal, player);
		note.Notes_CopyFrom(paper);
		if (m_Settings.LifetimeDays > 0)
			note.SetLifetime(m_Settings.LifetimeDays * 86400);
		paper.DeleteSafe();
	}

	// Lays the sheet flat on the surface, upright, without tilt. Which axis of the vanilla model is the
	// thin one is not guessed: it is read from the model's box. The thin axis goes along the surface
	// normal, the longest one goes "up the wall" (on the ground / a ceiling: away from the player), the
	// third one completes the frame with the same handedness as the object's own transform.
	protected void PlaceFlat(Notes_PinnedNote note, vector surface, vector normal, PlayerBase player)
	{
		vector box[2];
		note.ClippingInfo(box);
		vector size = box[1] - box[0];
		vector center = (box[0] + box[1]) * 0.5;

		int thin = 0;
		for (int a = 1; a < 3; a++)
		{
			if (size[a] < size[thin])
				thin = a;
		}
		int longAxis = (thin + 1) % 3;
		int third = (thin + 2) % 3;
		if (size[third] > size[longAxis])
		{
			int swap = longAxis;
			longAxis = third;
			third = swap;
		}

		// "up" along the surface: world up projected onto it; on flat ground, away from the player
		vector up = vector.Up - normal * vector.Dot(vector.Up, normal);
		if (up.Length() < 0.2)
		{
			up = surface - player.GetPosition();
			up = up - normal * vector.Dot(up, normal);
		}
		up.Normalize();

		vector current[4];
		note.GetTransform(current);
		float hand = vector.Dot(current[0] * current[1], current[2]);

		vector mat[4];
		mat[thin] = normal;
		mat[longAxis] = up;
		mat[third] = normal * up;
		if (vector.Dot(mat[0] * mat[1], mat[2]) * hand < 0)
			mat[third] = mat[third] * -1;

		// the middle of the model sits on the surface, lifted by half its thickness
		vector middle = surface + normal * (size[thin] * 0.5 + m_Settings.PinSurfaceOffset);
		mat[3] = middle - (mat[0] * center[0] + mat[1] * center[1] + mat[2] * center[2]);
		note.SetTransform(mat);
		// the network copies position / orientation: set them again from the result so clients get it
		vector placedAt = note.GetPosition();
		vector turned = note.GetOrientation();
		note.SetPosition(placedAt);
		note.SetOrientation(turned);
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
			paper.Notes_CopyFrom(note);
		note.Delete();
	}

	// ------------------------------------------------------------------ KPK

	// the note goes into the "Заметки" tab of the player's KPK account. Needs a full KPK (not the brick)
	// somewhere on the player and a registered account, like the tab itself.
	protected void CopyToKPK(PlayerBase player, string title, string text)
	{
#ifdef KPK
		KPK_Server kpk = KPK_Server.Get();
		if (!kpk || !player.GetIdentity() || text == "")
			return;
		if (!HasFullKPK(player))
		{
			TellPlayer(player, "Нужен КПК с заметками (не «Вестник»).");
			return;
		}
		string steamId = player.GetIdentity().GetPlainId();
		KPK_Account acc = kpk.GetAccount(steamId);
		if (!acc)
		{
			TellPlayer(player, "Сначала зарегистрируйтесь в КПК.");
			return;
		}
		string body = KPK_Util.Clean(text, kpk.m_Settings.NoteMaxLength, false);
		foreach (KPK_Note old : acc.Notes)
		{
			if (old.Text == body)
			{
				TellPlayer(player, "Эта записка уже есть в КПК.");
				return;
			}
		}
		if (acc.Notes.Count() >= kpk.m_Settings.MaxNotes)
		{
			TellPlayer(player, "Память КПК заполнена: удалите старые заметки.");
			return;
		}
		KPK_Note note = new KPK_Note();
		note.Id = acc.TakeId();
		if (title != "")
			note.Title = title;
		else
			note.Title = NoteTitle(body);
		note.Text = body;
		note.Date = KPK_Util.Now();
		acc.Notes.Insert(note);
		kpk.MarkDirty(steamId);
		TellPlayer(player, "Записка перенесена в КПК, вкладка «Заметки».");
#endif
	}

#ifdef KPK
	protected bool HasFullKPK(PlayerBase player)
	{
		array<EntityAI> items = new array<EntityAI>();
		player.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, items);
		foreach (EntityAI item : items)
		{
			if (KPK_Device.IsKPK(item) && KPK_Const.FullAccess(KPK_Device.ModelOf(item)))
				return true;
		}
		return false;
	}
#endif

	// "Записка: " + the first words
	protected string NoteTitle(string text)
	{
		string first = text;
		int nl = first.IndexOf("\n");
		if (nl > 0)
			first = first.Substring(0, nl);
		if (first.LengthUtf8() > 40)
			first = first.SubstringUtf8(0, 40) + "…";
		return "Записка: " + first;
	}

	protected void TellPlayer(PlayerBase player, string text)
	{
		NotificationSystem.SendNotificationToPlayerExtended(player, 4, "Записка", text, "");
	}
};
