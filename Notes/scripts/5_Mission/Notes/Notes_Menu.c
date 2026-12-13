// The note on screen: a sheet of paper in the middle of the screen, dark ink, vanilla-style buttons under it.
// Write mode: title, text (Enter breaks the line), "Сохранить", "Подписать" (signature pad).
// Read mode: title, text, the signature and the signer's name in the corner, "В КПК".
// Built once and only shown again afterwards (KPK found that building windows anew on every open makes
// the engine refuse new text widgets after a few opens). Updates only while it is open.
class Notes_Menu extends UIScriptedMenu
{
	protected static ref Notes_Menu s_Instance;

	protected TextWidget m_Title;
	protected Widget m_TitleBox;
	protected EditBoxWidget m_TitleInput;
	protected TextWidget m_Counter;
	protected Widget m_Box;
	protected EditBoxWidget m_Input;
	protected MultilineTextWidget m_Lines;
	protected CanvasWidget m_SigCanvas;
	protected TextWidget m_SigName;
	protected ButtonWidget m_Save;
	protected ButtonWidget m_Close;
	protected ButtonWidget m_CloseX;
	protected ButtonWidget m_ToKPK;
	protected ButtonWidget m_Sign;
	protected ButtonWidget m_PreviousPage;
	protected ButtonWidget m_NextPage;
	protected Widget m_Pad;
	protected CanvasWidget m_PadCanvas;
	protected ButtonWidget m_PadDone;
	protected ButtonWidget m_PadClear;
	protected ButtonWidget m_PadCancel;
	protected ref Notes_TextBox m_TextBox;
	protected ref Notes_TextBox m_TitleTextBox;

	protected Notes_Base m_Target;
	protected bool m_Write;
	protected int m_MaxChars = 500;
	protected string m_PendingTitle;
	protected string m_PendingText;
	protected string m_PendingSigner;
	protected string m_PendingSign;
	protected float m_SyncTime;
	protected int m_LastCount = -1;
	protected bool m_EnterHeld;
	protected bool m_SigDrawn;      // read mode: the corner signature is drawn (needs the widget size)
	protected ref array<string> m_ReadLines = new array<string>();
	protected int m_ReadPage;
	protected int m_ReadChars;
	protected int m_ReadLinesPerPage;

	// signature pad
	protected bool m_PadOpen;
	protected string m_Strokes;     // Notes_Sign format
	protected bool m_Drawing;
	protected float m_LastX;
	protected float m_LastY;
	protected string m_LastPoint;

	static void Open(Notes_Base target, bool write, string title, string text, int maxChars, string signer = "", string sign = "")
	{
		if (!s_Instance)
			s_Instance = new Notes_Menu();
		s_Instance.m_Target = target;
		s_Instance.m_Write = write;
		s_Instance.m_MaxChars = maxChars;
		s_Instance.m_PendingTitle = title;
		s_Instance.m_PendingText = text;
		s_Instance.m_PendingSigner = signer;
		s_Instance.m_PendingSign = sign;
		if (s_Instance.layoutRoot && s_Instance.IsVisibleMenu())
			s_Instance.FillSheet();
		else
			GetGame().GetUIManager().ShowScriptedMenu(s_Instance, null);
	}

	static void CloseIfOpen()
	{
		if (s_Instance && s_Instance.IsVisibleMenu())
			GetGame().GetUIManager().HideScriptedMenu(s_Instance);
	}

	// leaving the server: the kept window goes away
	static void Shutdown()
	{
		CloseIfOpen();
		if (s_Instance && s_Instance.layoutRoot)
		{
			s_Instance.layoutRoot.Unlink();
			s_Instance.layoutRoot = null;
		}
		s_Instance = null;
	}

	protected bool IsVisibleMenu()
	{
		return GetGame().GetUIManager().GetMenu() == this;
	}

	protected void SetLabel(string button, string text)
	{
		TextWidget label = TextWidget.Cast(layoutRoot.FindAnyWidget(button + "_label"));
		if (label)
			label.SetText(text);
	}

	override Widget Init()
	{
		if (layoutRoot)
			return layoutRoot;
		layoutRoot = GetGame().GetWorkspace().CreateWidgets("Notes/gui/layouts/notes_menu.layout");
		if (!layoutRoot)
		{
			Print("[Notes] !!! notes_menu.layout not found");
			return null;
		}
		m_Title = TextWidget.Cast(layoutRoot.FindAnyWidget("title"));
		m_TitleBox = layoutRoot.FindAnyWidget("title_box");
		m_TitleInput = EditBoxWidget.Cast(layoutRoot.FindAnyWidget("title_input"));
		m_Counter = TextWidget.Cast(layoutRoot.FindAnyWidget("counter"));
		m_Box = layoutRoot.FindAnyWidget("box");
		m_Input = EditBoxWidget.Cast(layoutRoot.FindAnyWidget("input"));
		m_Lines = MultilineTextWidget.Cast(layoutRoot.FindAnyWidget("lines"));
		m_SigCanvas = CanvasWidget.Cast(layoutRoot.FindAnyWidget("sig_canvas"));
		m_SigName = TextWidget.Cast(layoutRoot.FindAnyWidget("sig_name"));
		m_Save = ButtonWidget.Cast(layoutRoot.FindAnyWidget("save"));
		m_Close = ButtonWidget.Cast(layoutRoot.FindAnyWidget("close"));
		m_CloseX = ButtonWidget.Cast(layoutRoot.FindAnyWidget("close_x"));
		m_ToKPK = ButtonWidget.Cast(layoutRoot.FindAnyWidget("kpk"));
		m_Sign = ButtonWidget.Cast(layoutRoot.FindAnyWidget("sign"));
		m_PreviousPage = ButtonWidget.Cast(layoutRoot.FindAnyWidget("previous_page"));
		m_NextPage = ButtonWidget.Cast(layoutRoot.FindAnyWidget("next_page"));
		m_Pad = layoutRoot.FindAnyWidget("pad");
		m_PadCanvas = CanvasWidget.Cast(layoutRoot.FindAnyWidget("pad_canvas"));
		m_PadDone = ButtonWidget.Cast(layoutRoot.FindAnyWidget("pad_done"));
		m_PadClear = ButtonWidget.Cast(layoutRoot.FindAnyWidget("pad_clear"));
		m_PadCancel = ButtonWidget.Cast(layoutRoot.FindAnyWidget("pad_cancel"));

		LoadPaperImage();
		SetLabel("close_x", "X");
		SetLabel("save", "Сохранить");
		SetLabel("kpk", "В КПК");
		SetLabel("sign", "Подписать");
		SetLabel("pad_done", "Подписать");
		SetLabel("pad_clear", "Стереть");
		SetLabel("pad_cancel", "Отмена");
		TextWidget hint = TextWidget.Cast(layoutRoot.FindAnyWidget("pad_hint"));
		if (hint)
			hint.SetText("Проведите линию мышью. После подписи записку нельзя изменить.");

		m_TextBox = new Notes_TextBox(m_Input, m_Lines);
		m_TitleTextBox = new Notes_TextBox(m_TitleInput, MultilineTextWidget.Cast(layoutRoot.FindAnyWidget("title_lines")));
		return layoutRoot;
	}

	// the texture of the vanilla sheet (the lined page seen when inspecting the item). The file name is
	// not documented: the likely ones are tried, the found one is written to the log; without it the
	// plain paper-coloured sheet stays.
	protected void LoadPaperImage()
	{
		ImageWidget img = ImageWidget.Cast(layoutRoot.FindAnyWidget("paper_img"));
		if (!img)
			return;
		array<string> files = {"dz\\gear\\consumables\\data\\loot_paper_co.paa", "dz\\gear\\consumables\\data\\paper_co.paa", "dz\\gear\\consumables\\data\\loot_paper_ca.paa", "dz\\gear\\consumables\\data\\paper_ca.paa"};
		foreach (string file : files)
		{
			if (img.LoadImageFile(0, file))
			{
				img.SetImage(0);
				img.Show(true);
				// the torn edges of the texture show what is behind: no flat sheet under it
				Widget sheet = layoutRoot.FindAnyWidget("sheet");
				if (sheet)
					sheet.SetColor(ARGB(0, 0, 0, 0));
				Print("[Notes] paper texture: " + file);
				return;
			}
		}
		Print("[Notes] paper texture not found, plain sheet");
		img.Show(false);
	}

	// puts the pending note into the window for the current mode
	protected void FillSheet()
	{
		if (!layoutRoot)
			return;
		m_LastCount = -1;
		ShowPad(false);
		m_PreviousPage.Show(false);
		m_NextPage.Show(false);
		if (m_SigCanvas)
			m_SigCanvas.Clear();
		if (m_Write)
		{
			m_Title.Show(false);
			m_TitleBox.Show(true);
			SetLabel("close", "Отмена");
			m_Save.Show(true);
			m_Sign.Show(true);
			m_ToKPK.Show(false);
			m_Input.Show(true);
			m_Counter.Show(false);   // Maks: no letter counter
			m_SigName.Show(false);
			m_TitleTextBox.Reset(m_PendingTitle, Notes_Sign.TITLE_CHARS);
			m_TextBox.Reset(m_PendingText, m_MaxChars);
			SetFocus(m_Input);
			m_SyncTime = 1;   // draw right away
			m_SigDrawn = true;
		}
		else
		{
			m_TitleBox.Show(false);
			m_Title.Show(true);
			if (m_PendingTitle != "")
				m_Title.SetText(m_PendingTitle);
			else
				m_Title.SetText("Записка");
			SetLabel("close", "Закрыть");
			m_Save.Show(false);
			m_Sign.Show(false);
			// "В КПК" only with the KPK mod on the server
#ifdef KPK
			m_ToKPK.Show(true);
#else
			m_ToKPK.Show(false);
#endif
			m_Input.Show(false);
			m_Counter.Show(false);
			SetFocus(null);
			m_Lines.SetText("");
			m_ReadPage = 0;
			m_ReadChars = 0;
			m_ReadLinesPerPage = 0;
			m_SigName.Show(m_PendingSigner != "");
			if (m_PendingSigner != "")
				m_SigName.SetText(m_PendingSigner);
			m_SigDrawn = m_PendingSign == "";
		}
	}

	override void OnShow()
	{
		super.OnShow();
		if (layoutRoot)
			layoutRoot.Show(true);
		FillSheet();
		GetGame().GetMission().AddActiveInputExcludes({"menu"});
		GetGame().GetInput().ChangeGameFocus(1);
		GetGame().GetUIManager().ShowUICursor(true);
		if (GetGame().GetMission().GetHud())
			GetGame().GetMission().GetHud().Show(false);
	}

	override void OnHide()
	{
		super.OnHide();
		SetFocus(null);
		if (layoutRoot)
			layoutRoot.Show(false);
		GetGame().GetMission().RemoveActiveInputExcludes({"menu"}, true);
		GetGame().GetInput().ResetGameFocus();
		GetGame().GetUIManager().ShowUICursor(false);
		if (GetGame().GetMission().GetHud())
			GetGame().GetMission().GetHud().Show(true);
		m_Target = null;
	}

	override void Update(float timeslice)
	{
		super.Update(timeslice);

		// the "menu" input exclude can swallow UAUIBack, so the Escape key itself is read too
		if (GetUApi().GetInputByID(UAUIBack).LocalPress() || KeyState(KeyCode.KC_ESCAPE))
		{
			ClearKey(KeyCode.KC_ESCAPE);
			if (m_PadOpen)
				ShowPad(false);
			else
				CloseIfOpen();
			return;
		}

		// the sheet left the hands / the note was taken down while open
		if (!m_Target)
		{
			CloseIfOpen();
			return;
		}

		if (!m_SigDrawn)
			m_SigDrawn = DrawStrokes(m_SigCanvas, m_PendingSign, ARGB(255, 25, 25, 60), 2);

		if (!m_Write)
		{
			UpdateReadPages();
			return;
		}

		if (m_PadOpen)
		{
			UpdatePad();
			return;
		}

		// Enter: a new line in the text; in the title it moves on to the text
		bool enter = KeyState(KeyCode.KC_RETURN) || KeyState(KeyCode.KC_NUMPADENTER);
		if (enter && !m_EnterHeld)
		{
			Widget focus = GetFocus();
			if (focus == m_Input)
				m_TextBox.InsertNewline();
			else if (focus == m_TitleInput)
				SetFocus(m_Input);
			// the engine's box may drop the focus on Enter: keep it
			if (focus == m_Input)
				SetFocus(m_Input);
			m_SyncTime = 1;
		}
		m_EnterHeld = enter;

		// the fields are redrawn ~30 times a second, not every frame
		m_SyncTime += timeslice;
		if (m_SyncTime < 0.033)
			return;
		m_SyncTime = 0;
		Widget focused = GetFocus();
		m_TextBox.SetMaxLines(BoxLines(m_Box));
		m_TextBox.Sync(BoxChars(m_Box), focused == m_Input);
		m_TitleTextBox.Sync(BoxChars(m_TitleBox), focused == m_TitleInput);
	}

	// lines that fit the writing box: its height over the line height. Maks's 1080p screenshot shows the
	// 17 px text a line every 17 px (the measured text size reported more and stopped at 2/3 of the sheet)
	protected int BoxLines(Widget box)
	{
		if (!box)
			return 0;
		float bw, bh;
		box.GetScreenSize(bw, bh);
		if (bh <= 4)
			return 0;
		int sw, sh;
		GetScreenSize(sw, sh);
		if (sh <= 0)
			sh = 1080;
		float lineH = 17.2 * sh / 1080.0;
		int lines = bh / lineH;
		if (lines < 1)
			lines = 1;
		return lines;
	}

	// read mode: the text broken into lines that fit the sheet; long words are cut too (the text widget
	// itself breaks lines only at spaces and let "123123..." run off the sheet)
	protected void UpdateReadPages()
	{
		int chars = BoxChars(m_Box);
		int linesPerPage = BoxLines(m_Box);
		if (chars <= 0 || linesPerPage <= 0)
			return;
		if (chars == m_ReadChars && linesPerPage == m_ReadLinesPerPage)
			return;
		if (chars != m_ReadChars)
		{
			array<int> starts = new array<int>();
			m_ReadLines.Clear();
			Notes_TextBox.WrapInto(m_PendingText, chars, m_ReadLines, starts);
		}
		m_ReadChars = chars;
		m_ReadLinesPerPage = linesPerPage;
		ShowReadPage(m_ReadPage);
	}

	protected void ShowReadPage(int page)
	{
		if (m_ReadLinesPerPage <= 0)
			return;
		int lastPage = Math.Max(0, m_ReadLines.Count() - 1) / m_ReadLinesPerPage;
		m_ReadPage = Math.Clamp(page, 0, lastPage);
		int start = m_ReadPage * m_ReadLinesPerPage;
		int end = Math.Min(start + m_ReadLinesPerPage, m_ReadLines.Count());
		string shown = "";
		for (int i = start; i < end; i++)
		{
			if (i > start)
				shown += "\n";
			shown += m_ReadLines[i];
		}
		m_Lines.SetText(shown);
		m_PreviousPage.Show(m_ReadPage > 0);
		m_NextPage.Show(m_ReadPage < lastPage);
		m_Counter.Show(lastPage > 0);
		m_Counter.SetText(string.Format("%1 / %2", m_ReadPage + 1, lastPage + 1));
	}

	// letters of the 17 px text that fit in one line of a box (~10 px a letter at 1080 lines, a bit more
	// than measured on a screenshot so a line never runs over)
	protected int BoxChars(Widget box)
	{
		if (!box)
			return 0;
		float bw, bh;
		box.GetScreenSize(bw, bh);
		if (bw <= 4)
			return 0;
		int sw, sh;
		GetScreenSize(sw, sh);
		if (sh <= 0)
			sh = 1080;
		float charW = 10.0 * sh / 1080.0;
		int chars = bw * 0.95 / charW;
		if (chars < 4)
			chars = 4;
		return chars;
	}

	// ------------------------------------------------------------------ signature

	protected void ShowPad(bool show)
	{
		m_PadOpen = show;
		m_Drawing = false;
		if (m_Pad)
			m_Pad.Show(show);
		if (show)
		{
			m_Strokes = "";
			if (m_PadCanvas)
				m_PadCanvas.Clear();
			SetFocus(null);
		}
	}

	// mouse held over the pad: the line follows it; points are kept on a 64x64 grid (Notes_Sign)
	protected void UpdatePad()
	{
		if (!m_PadCanvas)
			return;
		float px, py, pw, ph;
		m_PadCanvas.GetScreenPos(px, py);
		m_PadCanvas.GetScreenSize(pw, ph);
		if (pw < 4 || ph < 4)
			return;
		int mx, my;
		GetMousePos(mx, my);
		float x = (mx - px) / pw;
		float y = (my - py) / ph;
		bool inside = x >= 0 && x <= 1 && y >= 0 && y <= 1;
		bool pressed = (GetMouseState(MouseState.LEFT) & 0x80000000) != 0;

		if (!pressed || !inside)
		{
			m_Drawing = false;
			return;
		}
		if (m_Strokes.Length() > Notes_Sign.MAX_BYTES - 8)
			return;
		string point = Notes_Sign.Point(x, y);
		if (!m_Drawing)
		{
			m_Drawing = true;
			if (m_Strokes != "")
				m_Strokes += "|";
			m_Strokes += point;
			m_LastPoint = point;
			m_LastX = x;
			m_LastY = y;
			return;
		}
		if (point == m_LastPoint)
			return;
		m_Strokes += point;
		m_PadCanvas.DrawLine(m_LastX * pw, m_LastY * ph, x * pw, y * ph, 3, ARGB(255, 20, 20, 30));
		m_LastPoint = point;
		m_LastX = x;
		m_LastY = y;
	}

	// strokes into a canvas, scaled to its size (keeping the pad's proportions); false while the
	// canvas has no size yet (first frame of the window)
	protected bool DrawStrokes(CanvasWidget canvas, string strokes, int color, float width)
	{
		if (!canvas)
			return true;
		float cw, ch;
		canvas.GetScreenSize(cw, ch);
		if (cw < 4 || ch < 4)
			return false;
		canvas.Clear();
		// the pad is wider than tall: fit it into the canvas, aligned right
		float padW = 1.0;
		float padH = 0.45;
		float scale = Math.Min(cw / padW, ch / padH);
		float offX = cw - padW * scale;
		array<ref array<float>> lines = new array<ref array<float>>();
		Notes_Sign.Decode(strokes, lines);
		foreach (array<float> pts : lines)
		{
			for (int i = 2; i + 1 < pts.Count(); i += 2)
				canvas.DrawLine(offX + pts[i - 2] * padW * scale, pts[i - 1] * padH * scale, offX + pts[i] * padW * scale, pts[i + 1] * padH * scale, width, color);
		}
		return true;
	}

	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (w == m_Close || w == m_CloseX)
		{
			CloseIfOpen();
			return true;
		}
		if (w == m_ToKPK && !m_Write)
		{
			if (m_Target)
				Notes_Net.Send(GetGame().GetPlayer(), m_Target, Notes_A.TO_KPK, "");
			m_ToKPK.Show(false);   // one press is enough; the server answers with a notification
			return true;
		}
		if (!m_Write)
		{
			if (w == m_PreviousPage || w == m_NextPage)
			{
				if (w == m_PreviousPage)
					ShowReadPage(m_ReadPage - 1);
				else
					ShowReadPage(m_ReadPage + 1);
				return true;
			}
			return super.OnClick(w, x, y, button);
		}

		if (w == m_Save)
		{
			if (m_Target)
				Notes_Net.Send(GetGame().GetPlayer(), m_Target, Notes_A.SAVE, TitleLine() + "\n" + m_TextBox.GetText());
			CloseIfOpen();
			return true;
		}
		if (w == m_Sign)
		{
			ShowPad(true);
			return true;
		}
		if (w == m_PadClear)
		{
			m_Strokes = "";
			m_PadCanvas.Clear();
			return true;
		}
		if (w == m_PadCancel)
		{
			ShowPad(false);
			return true;
		}
		if (w == m_PadDone)
		{
			if (!Notes_Sign.IsValid(m_Strokes))
				return true;   // at least one visible segment is required
			if (m_Target)
				Notes_Net.Send(GetGame().GetPlayer(), m_Target, Notes_A.SIGN, TitleLine() + "\n" + m_Strokes + "\n" + m_TextBox.GetText());
			CloseIfOpen();
			return true;
		}
		return super.OnClick(w, x, y, button);
	}

	// the title as one line
	protected string TitleLine()
	{
		string title = m_TitleTextBox.GetText();
		title.Replace("\n", " ");
		return title;
	}
};

// The text from the server opens the window. A subclass, not a "modded class": a modded class must sit
// in the same script module as the original (Notes_ClientUI is in 4_World), MissionGameplay installs it.
class Notes_MenuUI extends Notes_ClientUI
{
	override void OnServerText(Notes_Base target, int action, string text)
	{
		Print("[Notes] client: answer " + action + " from the server, opening the window");
		string rest;
		if (action == Notes_A.SHOW_READ)
		{
			string title = Notes_Str.TakeLine(text, rest);
			string afterSigner;
			string signer = Notes_Str.TakeLine(rest, afterSigner);
			string body;
			string sign = Notes_Str.TakeLine(afterSigner, body);
			Notes_Menu.Open(target, false, title, body, 0, signer, sign);
			return;
		}
		if (action == Notes_A.SHOW_WRITE)
		{
			string afterMax;
			int maxChars = Notes_Str.TakeLine(text, afterMax).ToInt();
			string text2;
			string wTitle = Notes_Str.TakeLine(afterMax, text2);
			Notes_Menu.Open(target, true, wTitle, text2, maxChars);
		}
	}
};
