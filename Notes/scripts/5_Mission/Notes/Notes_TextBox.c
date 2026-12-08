// Text field for Russian text (same approach as KPK_TextBox in the KPK mod): the engine's edit box stays
// invisible and takes the keys, a multi-line text over it shows what was typed, wrapped, with our own
// cursor. This works around the engine edit box: Backspace removing half of a Russian letter, the text
// running out of the box, the cursor drifting.
class Notes_TextBox
{
	protected EditBoxWidget m_Input;
	protected MultilineTextWidget m_Lines;
	protected int m_MaxChars = 500;
	protected int m_MaxLines;        // lines that fit the sheet; 0 = no limit

	protected int m_Caret = -1;
	protected string m_LastText = "#";
	protected string m_Shown = "#";
	protected int m_ShownCaret = -2;
	protected bool m_ShownFocus;
	protected int m_ShownChars;
	protected bool m_WasFocused;
	protected int m_HeldKey;
	protected int m_HeldSince;
	protected int m_LastRepeat;

	void Notes_TextBox(EditBoxWidget input, MultilineTextWidget lines)
	{
		m_Input = input;
		m_Lines = lines;
		if (m_Input)
			m_Input.SetColor(ARGB(0, 0, 0, 0));
	}

	void Reset(string text, int maxChars)
	{
		m_MaxChars = maxChars;
		m_Caret = text.LengthUtf8();
		m_LastText = "#";
		m_Shown = "#";
		m_ShownCaret = -2;
		m_WasFocused = false;
		if (m_Input)
			m_Input.SetText(text);
	}

	// how many lines fit the sheet; typing that would add a line below it is refused
	void SetMaxLines(int lines)
	{
		m_MaxLines = lines;
	}

	protected bool TooTall(string text, int chars)
	{
		if (m_MaxLines <= 0 || chars <= 2)
			return false;
		array<string> lines = new array<string>();
		array<int> starts = new array<int>();
		WrapInto(text, chars, lines, starts);
		return lines.Count() > m_MaxLines;
	}

	// real height of one line of the shown text in screen pixels (0 = not known yet)
	float LineHeight()
	{
		if (!m_Lines || m_Shown == "#" || m_Shown == "")
			return 0;
		array<string> parts = new array<string>();
		m_Shown.Split("\n", parts);
		int count = parts.Count();
		if (count < 2)
			return 0;
		int sx, sy;
		m_Lines.GetTextSize(sx, sy);
		return sy / count;
	}

	// Enter: a line break at the cursor (the engine's one-line box cannot do it itself)
	void InsertNewline()
	{
		if (!m_Input)
			return;
		string text = GetText();
		int len = text.LengthUtf8();
		if (len >= m_MaxChars)
			return;
		int c = Math.Clamp(m_Caret, 0, len);
		text = text.SubstringUtf8(0, c) + "\n" + text.SubstringUtf8(c, len - c);
		if (TooTall(text, m_ShownChars))
			return;   // the sheet is full
		m_Input.SetText(text);
		m_LastText = text;
		m_Caret = c + 1;
		m_ShownCaret = -2;
	}

	string GetText()
	{
		if (!m_Input)
			return "";
		return DropTornTail(m_Input.GetText());
	}

	int Length()
	{
		return GetText().LengthUtf8();
	}

	// called a few times a second while the window is open; chars = letters that fit in one line
	void Sync(int chars, bool focused)
	{
		if (!m_Input || !m_Lines)
			return;
		string text = m_Input.GetText();
		string cleaned = DropTornTail(text);
		if (cleaned.LengthUtf8() > m_MaxChars)
			cleaned = cleaned.SubstringUtf8(0, m_MaxChars);
		if (cleaned != text)
		{
			m_Input.SetText(cleaned);
			text = cleaned;
		}
		int len = text.LengthUtf8();
		if (focused && !m_WasFocused)
		{
			m_Caret = len;
			m_Input.SetText(text);
		}
		m_WasFocused = focused;
		int caretBefore = m_Caret;
		if (focused)
		{
			if (m_LastText != "#" && text != m_LastText)
			{
				string edited = PlaceEdit(m_LastText, text);
				if (edited != text)
				{
					m_Input.SetText(edited);
					text = edited;
				}
			}
			else
			{
				int stepped = StepKeys(len);
				if (stepped == 5 && m_Caret < len)
				{
					text = text.SubstringUtf8(0, m_Caret) + text.SubstringUtf8(m_Caret + 1, len - m_Caret - 1);
					m_Input.SetText(text);
				}
			}
			// a letter that would go below the sheet is taken back (deleting is always allowed)
			if (m_LastText != "#" && text.LengthUtf8() > m_LastText.LengthUtf8() && TooTall(text, chars))
			{
				text = m_LastText;
				m_Input.SetText(text);
				m_Caret = caretBefore;
			}
			len = text.LengthUtf8();
			m_Caret = Math.Clamp(m_Caret, 0, len);
		}
		// nothing changed since the last frame: skip the wrapping (it walks the whole text)
		bool same = text == m_LastText && m_Caret == m_ShownCaret && focused == m_ShownFocus && chars == m_ShownChars;
		m_LastText = text;
		if (same)
			return;
		m_ShownCaret = m_Caret;
		m_ShownFocus = focused;
		m_ShownChars = chars;

		string shown = text;
		if (chars > 2)
		{
			array<string> lines = new array<string>();
			array<int> starts = new array<int>();
			WrapInto(text, chars, lines, starts);
			if (focused)
			{
				int caretLine = 0;
				for (int cl = 0; cl < starts.Count(); cl++)
				{
					if (starts[cl] <= m_Caret)
						caretLine = cl;
				}
				string line = lines[caretLine];
				int col = Math.Clamp(m_Caret - starts[caretLine], 0, line.LengthUtf8());
				lines.Set(caretLine, line.SubstringUtf8(0, col) + "|" + line.SubstringUtf8(col, line.LengthUtf8() - col));
			}
			shown = "";
			for (int li = 0; li < lines.Count(); li++)
			{
				if (li > 0)
					shown += "\n";
				shown += lines[li];
			}
		}
		else if (focused)
		{
			shown += "|";
		}
		if (shown == m_Shown)
			return;
		m_Shown = shown;
		m_Lines.SetText(shown);
	}

	// the engine (its cursor is always at the end) added / removed letters at the end: move them to ours
	protected string PlaceEdit(string before, string after)
	{
		int lenB = before.LengthUtf8();
		int lenA = after.LengthUtf8();
		int c = Math.Clamp(m_Caret, 0, lenB);
		if (lenA > lenB && after.IndexOf(before) == 0)
		{
			string added = after.Substring(before.Length(), after.Length() - before.Length());
			m_Caret = c + lenA - lenB;
			return before.SubstringUtf8(0, c) + added + before.SubstringUtf8(c, lenB - c);
		}
		if (lenA < lenB && before.IndexOf(after) == 0)
		{
			int removed = lenB - lenA;
			if (removed > c)
				removed = c;
			m_Caret = c - removed;
			return before.SubstringUtf8(0, c - removed) + before.SubstringUtf8(c, lenB - c);
		}
		m_Caret = CaretAfterEdit(before, after);
		return after;
	}

	// arrows / Home / End / Delete with key repeat; returns the key stepped (0 none, 5 Delete)
	protected int StepKeys(int len)
	{
		int key = 0;
		if (KeyState(KeyCode.KC_LEFT))
			key = 1;
		else if (KeyState(KeyCode.KC_RIGHT))
			key = 2;
		else if (KeyState(KeyCode.KC_HOME))
			key = 3;
		else if (KeyState(KeyCode.KC_END))
			key = 4;
		else if (KeyState(KeyCode.KC_DELETE))
			key = 5;
		int now = GetGame().GetTime();
		bool step = false;
		if (key != m_HeldKey)
		{
			m_HeldKey = key;
			m_HeldSince = now;
			m_LastRepeat = now;
			step = key != 0;
		}
		else if (key != 0 && now - m_HeldSince > 450 && now - m_LastRepeat > 40)
		{
			m_LastRepeat = now;
			step = true;
		}
		if (!step)
			return 0;
		if (key == 1)
			m_Caret--;
		else if (key == 2)
			m_Caret++;
		else if (key == 3)
			m_Caret = 0;
		else if (key == 4)
			m_Caret = len;
		return key;
	}

	static int CaretAfterEdit(string before, string after)
	{
		int lenB = before.LengthUtf8();
		int lenA = after.LengthUtf8();
		int pre = 0;
		while (pre < lenB && pre < lenA && before.SubstringUtf8(pre, 1) == after.SubstringUtf8(pre, 1))
			pre++;
		int suf = 0;
		while (suf < lenB - pre && suf < lenA - pre && before.SubstringUtf8(lenB - 1 - suf, 1) == after.SubstringUtf8(lenA - 1 - suf, 1))
			suf++;
		return lenA - suf;
	}

	// the last letter cut in half (a lone lead byte of a multi-byte UTF-8 letter) is dropped
	static string DropTornTail(string text)
	{
		int len = text.Length();
		if (len == 0)
			return text;
		int last = text.Substring(len - 1, 1).ToAscii();
		if (last < 0)
			last += 256;
		if (last >= 192)
			return text.Substring(0, len - 1);
		if (last >= 128)
		{
			int i = len - 1;
			int tail = 0;
			while (i >= 0 && tail < 4)
			{
				int c = text.Substring(i, 1).ToAscii();
				if (c < 0)
					c += 256;
				if (c < 128 || c >= 192)
					break;
				tail++;
				i--;
			}
			if (i < 0)
				return "";
			int lead = text.Substring(i, 1).ToAscii();
			if (lead < 0)
				lead += 256;
			int need = 0;
			if (lead >= 240)
				need = 3;
			else if (lead >= 224)
				need = 2;
			else if (lead >= 192)
				need = 1;
			if (tail < need)
				return text.Substring(0, i);
		}
		return text;
	}

	// lines of at most "chars" letters, broken at the last space; a longer word is cut
	static void WrapInto(string text, int chars, array<string> lines, array<int> starts)
	{
		int len = text.LengthUtf8();
		int paraStart = 0;
		while (true)
		{
			int paraEnd = paraStart;
			while (paraEnd < len && text.SubstringUtf8(paraEnd, 1) != "\n")
				paraEnd++;
			int lineStart = paraStart;
			while (paraEnd - lineStart > chars)
			{
				int cut = -1;
				for (int k = chars; k > chars / 2; k--)
				{
					if (text.SubstringUtf8(lineStart + k, 1) == " ")
					{
						cut = k;
						break;
					}
				}
				if (cut < 0)
				{
					lines.Insert(text.SubstringUtf8(lineStart, chars));
					starts.Insert(lineStart);
					lineStart += chars;
				}
				else
				{
					lines.Insert(text.SubstringUtf8(lineStart, cut));
					starts.Insert(lineStart);
					lineStart += cut + 1;
				}
			}
			lines.Insert(text.SubstringUtf8(lineStart, paraEnd - lineStart));
			starts.Insert(lineStart);
			if (paraEnd >= len)
				break;
			paraStart = paraEnd + 1;
		}
	}
};
