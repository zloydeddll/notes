// Transport (same scheme as in KPK): DayZ fails to read long strings in one RPC ("String CORRUPTED"),
// so a message is cut into chunks and glued back on arrival. Chunks are cut by bytes right after an
// ASCII separator, so a cut never lands inside a multi-byte (Russian) letter.
// Wire format: Param7<int action, int index, int total, int totalBytes, string part, int netLow, int netHigh>.
// It is sent on the player's own object (like KPK: the server does not take client RPCs on items);
// the note it is about (sheet or pinned note) goes as its network id.
class Notes_Net
{
	static const int CHUNK_BYTES = 400;

	// first position >= from right after an ASCII separator, -1 = none
	static int SafeCut(string s, int from)
	{
		int best = -1;
		array<string> seps = {" ", ",", ".", "!", "?", ":", ";", "-", "\n"};
		foreach (string sep : seps)
		{
			int at = s.IndexOfFrom(from, sep);
			if (at >= 0 && (best < 0 || at < best))
				best = at;
		}
		if (best < 0)
			return -1;
		return best + 1;
	}

	// carrier: the player object the RPC travels on (the client's own player / the recipient's player)
	static void Send(Object carrier, Object target, int action, string payload, PlayerIdentity recipient = null)
	{
		if (!carrier || !target)
			return;
		int low;
		int high;
		target.GetNetworkID(low, high);
		int len = payload.Length();
		array<string> parts = new array<string>();
		int start = 0;
		while (start < len)
		{
			int cut = start + CHUNK_BYTES;
			if (cut >= len)
			{
				cut = len;
			}
			else
			{
				cut = SafeCut(payload, cut);
				if (cut < 0 || cut > len)
					cut = len;
			}
			parts.Insert(payload.Substring(start, cut - start));
			start = cut;
		}
		if (parts.Count() == 0)
			parts.Insert("");

		int total = parts.Count();
		for (int i = 0; i < total; i++)
			GetGame().RPCSingleParam(carrier, NOTES_RPC, new Param7<int, int, int, int, string, int, int>(action, i, total, len, parts[i], low, high), true, recipient);
	}
};

// Collects the chunks of one message. Chunks of one message arrive in order on the guaranteed channel.
class Notes_Assembler
{
	protected int m_Action = -1;
	protected int m_Total;
	protected ref array<string> m_Parts = new array<string>();

	// true when the message is complete; the text is in result
	bool Add(int action, int index, int total, int totalBytes, string part, out string result)
	{
		if (total <= 1)
		{
			m_Parts.Clear();
			result = part;
			return result.Length() == totalBytes;
		}
		if (index == 0 || action != m_Action || total != m_Total)
		{
			m_Action = action;
			m_Total = total;
			m_Parts.Clear();
		}
		if (index != m_Parts.Count())
		{
			// a chunk went missing: drop the message
			m_Parts.Clear();
			return false;
		}
		m_Parts.Insert(part);
		if (m_Parts.Count() < total)
			return false;

		result = "";
		foreach (string p : m_Parts)
			result += p;
		m_Parts.Clear();
		return result.Length() == totalBytes;
	}
};
